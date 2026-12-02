#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/export/SagePriceExport.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

const int TEST_PRICE_COLUMN_COUNT = 6;

SagePriceItemDto MakeItem(LPCWSTR pszName) {
    SagePriceItemDto item;
    item.strItemName = pszName;
    return item;
}

int KindOf(const SageExportCell& cell) {
    return static_cast<int>(cell.nKind);
}

}

TEST_CLASS(SagePriceExportTests) {
public:
    TEST_METHOD(BuildTable_R_EX_1_WritesGivenRowsInOrder) {
        std::vector<SagePriceItemDto> arrItems;
        arrItems.push_back(MakeItem(L"Alpha"));
        arrItems.push_back(MakeItem(L"Beta"));
        arrItems.push_back(MakeItem(L"Gamma"));
        std::vector<int> arrRows;
        arrRows.push_back(2);
        arrRows.push_back(0);

        SageExportTable table;
        SagePriceExport::BuildTable(arrItems, arrRows, table);
        Assert::AreEqual(static_cast<size_t>(TEST_PRICE_COLUMN_COUNT), table.arrHeaders.size());
        Assert::AreEqual(L"품목명", table.arrHeaders.front().GetString());
        Assert::AreEqual(L"재고 예상 날짜", table.arrHeaders.back().GetString());
        Assert::AreEqual(static_cast<size_t>(2), table.arrRows.size());
        Assert::AreEqual(L"Gamma", table.arrRows[0][0].strText.GetString());
        Assert::AreEqual(L"Alpha", table.arrRows[1][0].strText.GetString());
    }

    TEST_METHOD(BuildTable_R_EX_1_ValuesKeepTheirKind) {
        SagePriceItemDto item = MakeItem(L"Sample");
        item.bHasSalePrice = TRUE;
        item.nSalePrice = 40000 * SAGE_MONEY_UNITS_PER_WON;
        item.nStock = SAGE_PRICE_STOCK_YES;
        item.strLeadTime = L"2주";
        item.strExpectedDate = L"2026-12-10";
        std::vector<SagePriceItemDto> arrItems(1, item);

        SageExportTable table;
        SagePriceExport::BuildTable(arrItems, std::vector<int>(1, 0), table);
        const std::vector<SageExportCell>& arrCells = table.arrRows.front();
        Assert::AreEqual(static_cast<size_t>(TEST_PRICE_COLUMN_COUNT), arrCells.size());
        Assert::AreEqual(static_cast<int>(SAGE_EXPORT_CELL_NUMBER), KindOf(arrCells[1]));
        Assert::AreEqual(40000.0, arrCells[1].dNumber);
        Assert::AreEqual(static_cast<int>(SAGE_EXPORT_CELL_EMPTY), KindOf(arrCells[2]));
        Assert::AreEqual(L"있음", arrCells[3].strText.GetString());
        Assert::AreEqual(L"2주", arrCells[4].strText.GetString());
        Assert::AreEqual(static_cast<int>(SAGE_EXPORT_CELL_DATE), KindOf(arrCells[5]));
    }

    TEST_METHOD(BuildTable_UnknownStockIsEmpty) {
        std::vector<SagePriceItemDto> arrItems(1, MakeItem(L"Sample"));
        SageExportTable table;
        SagePriceExport::BuildTable(arrItems, std::vector<int>(1, 0), table);
        Assert::AreEqual(static_cast<int>(SAGE_EXPORT_CELL_EMPTY), KindOf(table.arrRows.front()[3]));
    }
};

}
