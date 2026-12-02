#include "pch.h"
#include "app/core/export/SagePriceExport.h"
#include "app/core/export/SageExportCells.h"
#include "app/core/export/SageExportDefine.h"

namespace {

CString FormatStock(SagePriceStock nStock) {
    if (nStock == SAGE_PRICE_STOCK_YES)
        return SAGE_UI_PRICE_STOCK_YES;
    if (nStock == SAGE_PRICE_STOCK_NO)
        return SAGE_UI_PRICE_STOCK_NO;
    return CString();
}

}

namespace SagePriceExport {

void BuildTable(const std::vector<SagePriceItemDto>& arrItems, const std::vector<int>& arrRows, SageExportTable& table) {
    table = SageExportTable();
    table.strSheetName = SAGE_UI_PRICE_EXPORT_SHEET_NAME;
    table.arrHeaders.push_back(SAGE_UI_PRICE_FIELD_NAME);
    table.arrHeaders.push_back(SAGE_UI_PRICE_FIELD_SALE);
    table.arrHeaders.push_back(SAGE_UI_PRICE_FIELD_COST);
    table.arrHeaders.push_back(SAGE_UI_PRICE_FIELD_STOCK);
    table.arrHeaders.push_back(SAGE_UI_PRICE_FIELD_LEAD_TIME);
    table.arrHeaders.push_back(SAGE_UI_PRICE_FIELD_EXPECTED_DATE);
    table.arrRows.reserve(arrRows.size());
    for (int nRow : arrRows) {
        if (nRow < 0 || nRow >= static_cast<int>(arrItems.size()))
            continue;
        const SagePriceItemDto& item = arrItems[nRow];
        std::vector<SageExportCell> arrCells;
        arrCells.push_back(SageExportCells::MakeText(item.strItemName));
        arrCells.push_back(SageExportCells::MakeOptionalMoney(item.bHasSalePrice, item.nSalePrice));
        arrCells.push_back(SageExportCells::MakeOptionalMoney(item.bHasCostPrice, item.nCostPrice));
        arrCells.push_back(SageExportCells::MakeText(FormatStock(item.nStock)));
        arrCells.push_back(SageExportCells::MakeText(item.strLeadTime));
        arrCells.push_back(SageExportCells::MakeDate(item.strExpectedDate));
        table.arrRows.push_back(arrCells);
    }
}

}
