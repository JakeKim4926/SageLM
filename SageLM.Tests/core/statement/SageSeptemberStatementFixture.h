#pragma once

#include "app/core/statement/SageStatementDto.h"

namespace SageLMTests {

struct SageFixtureLine
{
    int nQuantity;
    LONGLONG nUnitPriceWon;
};

constexpr int SEPTEMBER_SHEET_COUNT = 6;
constexpr LONGLONG SEPTEMBER_SUPPLY_WON[SEPTEMBER_SHEET_COUNT] = {
    2683000, 2681000, 2669000, 2717000, 2701000, 2697000 };
constexpr LONGLONG SEPTEMBER_TOTAL_WON[SEPTEMBER_SHEET_COUNT] = {
    2951300, 2949100, 2935900, 2988700, 2971100, 2966700 };
constexpr int SEPTEMBER_OUTSIDE_TARGET_SHEET = 3;

inline SageStatementItemDto MakeStatementItem(const CString& strOrderNo, int nQuantity, SageMoney nUnitPrice) {
    SageStatementItemDto item;
    item.m_strOrderNo = strOrderNo;
    item.m_strItemName = strOrderNo;
    item.m_strUnit = L"EA";
    item.m_nQuantity = nQuantity;
    item.m_nUnitPrice = nUnitPrice;
    return item;
}

inline std::vector<SageStatementSheetDto> BuildSeptemberSheets() {
    static const std::vector<std::vector<SageFixtureLine>> arrSheetLines = {
        { { 3, 160000 }, { 2, 177000 }, { 1, 590000 }, { 2, 197000 }, { 2, 350000 }, { 1, 165000 } },
        { { 2, 234000 }, { 2, 400000 }, { 1, 639000 }, { 1, 639000 }, { 3, 45000 } },
        { { 1, 360000 }, { 1, 578000 }, { 5, 119000 }, { 2, 376000 }, { 3, 128000 } },
        { { 1, 800000 }, { 1, 250000 }, { 1, 900000 }, { 2, 140000 }, { 1, 487000 } },
        { { 5, 240000 }, { 1, 480000 }, { 2, 230000 }, { 1, 185000 }, { 2, 136000 }, { 1, 104000 } },
        { { 5, 240000 }, { 1, 900000 }, { 1, 224000 }, { 1, 203000 }, { 1, 170000 } },
    };

    std::vector<SageStatementSheetDto> arrSheets;
    for (size_t nSheet = 0; nSheet < arrSheetLines.size(); ++nSheet) {
        SageStatementSheetDto sheet;
        for (size_t nLine = 0; nLine < arrSheetLines[nSheet].size(); ++nLine) {
            CString strOrderNo;
            strOrderNo.Format(L"LM2609%02d-%02d", static_cast<int>(nSheet), static_cast<int>(nLine + 1));
            const SageFixtureLine& line = arrSheetLines[nSheet][nLine];
            sheet.m_arrLines.push_back(MakeStatementItem(strOrderNo, line.nQuantity, WonToMoney(line.nUnitPriceWon)));
        }
        arrSheets.push_back(sheet);
    }
    return arrSheets;
}

inline std::vector<SageStatementItemDto> BuildSeptemberItems() {
    std::vector<SageStatementItemDto> arrItems;
    for (const SageStatementSheetDto& sheet : BuildSeptemberSheets())
        arrItems.insert(arrItems.end(), sheet.m_arrLines.begin(), sheet.m_arrLines.end());
    return arrItems;
}

}
