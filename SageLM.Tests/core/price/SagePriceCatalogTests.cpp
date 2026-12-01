#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/price/SagePriceCatalog.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

SagePriceItemDto MakeItem(__int64 nId, LPCWSTR pszName, BOOL bHasSale, SageMoney nSale, SagePriceStock nStock) {
    SagePriceItemDto item;
    item.nId = nId;
    item.strItemName = pszName;
    item.bHasSalePrice = bHasSale;
    item.nSalePrice = nSale;
    item.nStock = nStock;
    return item;
}

std::vector<SagePriceItemDto> BuildItems() {
    std::vector<SagePriceItemDto> arrItems;
    arrItems.push_back(MakeItem(1, L"Gibco, 25200072, Trypsin", TRUE, 2400000, SAGE_PRICE_STOCK_YES));
    arrItems.push_back(MakeItem(2, L"Corning, 430641U, Flask", TRUE, 18600000, SAGE_PRICE_STOCK_NO));
    arrItems.push_back(MakeItem(3, L"gibco, 15140122, Pen-Strep", FALSE, 0, SAGE_PRICE_STOCK_UNKNOWN));
    arrItems.push_back(MakeItem(4, L"Qiagen, 74104, RNeasy", TRUE, 64000000, SAGE_PRICE_STOCK_UNKNOWN));
    return arrItems;
}

std::vector<__int64> ToIds(const std::vector<SagePriceItemDto>& arrItems, const std::vector<int>& arrRows) {
    std::vector<__int64> arrIds;
    for (int nRow : arrRows)
        arrIds.push_back(arrItems[nRow].nId);
    return arrIds;
}

}

TEST_CLASS(SagePriceCatalogTests) {
public:
    TEST_METHOD(BuildView_R_PR_2_KeywordMatchesEveryTermIgnoringCase) {
        std::vector<SagePriceItemDto> arrItems = BuildItems();
        std::vector<CString> arrNames;
        SagePriceCatalog::BuildSearchNames(arrItems, arrNames);
        SagePriceFilter filter;
        filter.strKeyword = L"GIBCO";
        std::vector<int> arrRows;
        SagePriceCatalog::BuildView(arrItems, arrNames, filter, SagePriceSort(), arrRows);
        std::vector<__int64> arrIds = ToIds(arrItems, arrRows);
        Assert::AreEqual(static_cast<size_t>(2), arrIds.size());
        Assert::AreEqual(static_cast<__int64>(3), arrIds[0]);
        Assert::AreEqual(static_cast<__int64>(1), arrIds[1]);
        filter.strKeyword = L"gibco pen";
        SagePriceCatalog::BuildView(arrItems, arrNames, filter, SagePriceSort(), arrRows);
        Assert::AreEqual(static_cast<size_t>(1), arrRows.size());
    }

    TEST_METHOD(BuildView_R_PR_2_StockFilterIncludesUnknown) {
        std::vector<SagePriceItemDto> arrItems = BuildItems();
        std::vector<CString> arrNames;
        SagePriceCatalog::BuildSearchNames(arrItems, arrNames);
        SagePriceFilter filter;
        filter.nStock = SAGE_PRICE_STOCK_FILTER_UNKNOWN;
        std::vector<int> arrRows;
        SagePriceCatalog::BuildView(arrItems, arrNames, filter, SagePriceSort(), arrRows);
        std::vector<__int64> arrIds = ToIds(arrItems, arrRows);
        Assert::AreEqual(static_cast<size_t>(2), arrIds.size());
        Assert::AreEqual(static_cast<__int64>(3), arrIds[0]);
        Assert::AreEqual(static_cast<__int64>(4), arrIds[1]);
        filter.nStock = SAGE_PRICE_STOCK_FILTER_NO;
        SagePriceCatalog::BuildView(arrItems, arrNames, filter, SagePriceSort(), arrRows);
        Assert::AreEqual(static_cast<size_t>(1), arrRows.size());
        Assert::AreEqual(static_cast<__int64>(2), arrItems[arrRows[0]].nId);
    }

    TEST_METHOD(BuildView_R_PR_2_SortSalePriceKeepsEmptyLast) {
        std::vector<SagePriceItemDto> arrItems = BuildItems();
        std::vector<CString> arrNames;
        SagePriceCatalog::BuildSearchNames(arrItems, arrNames);
        SagePriceSort sort;
        sort.nColumn = SAGE_PRICE_SORT_SALE;
        sort.bAscending = FALSE;
        std::vector<int> arrRows;
        SagePriceCatalog::BuildView(arrItems, arrNames, SagePriceFilter(), sort, arrRows);
        std::vector<__int64> arrIds = ToIds(arrItems, arrRows);
        Assert::AreEqual(static_cast<__int64>(4), arrIds[0]);
        Assert::AreEqual(static_cast<__int64>(2), arrIds[1]);
        Assert::AreEqual(static_cast<__int64>(1), arrIds[2]);
        Assert::AreEqual(static_cast<__int64>(3), arrIds[3]);
        sort.bAscending = TRUE;
        SagePriceCatalog::BuildView(arrItems, arrNames, SagePriceFilter(), sort, arrRows);
        arrIds = ToIds(arrItems, arrRows);
        Assert::AreEqual(static_cast<__int64>(1), arrIds[0]);
        Assert::AreEqual(static_cast<__int64>(3), arrIds[3]);
    }

    TEST_METHOD(BuildView_SortNameIgnoresCase) {
        std::vector<SagePriceItemDto> arrItems = BuildItems();
        std::vector<CString> arrNames;
        SagePriceCatalog::BuildSearchNames(arrItems, arrNames);
        std::vector<int> arrRows;
        SagePriceCatalog::BuildView(arrItems, arrNames, SagePriceFilter(), SagePriceSort(), arrRows);
        std::vector<__int64> arrIds = ToIds(arrItems, arrRows);
        Assert::AreEqual(static_cast<__int64>(2), arrIds[0]);
        Assert::AreEqual(static_cast<__int64>(3), arrIds[1]);
        Assert::AreEqual(static_cast<__int64>(1), arrIds[2]);
        Assert::AreEqual(static_cast<__int64>(4), arrIds[3]);
    }

    TEST_METHOD(FindRowById_ReturnsViewRowOrMinusOne) {
        std::vector<SagePriceItemDto> arrItems = BuildItems();
        std::vector<int> arrRows;
        arrRows.push_back(3);
        arrRows.push_back(1);
        Assert::AreEqual(1, SagePriceCatalog::FindRowById(arrItems, arrRows, 2));
        Assert::AreEqual(SAGE_PRICE_NO_ROW, SagePriceCatalog::FindRowById(arrItems, arrRows, 1));
    }
};

}
