#include "pch.h"
#include <algorithm>
#include "app/core/statement/SageStatementAmount.h"
#include "app/core/statement/SageStatementRuleChecker.h"
#include "app/core/statement/SageStatementSplitter.h"
#include "app/core/statement/SageStatementSupplySearch.h"

BOOL SageStatementSplitter::Split(
    const SageStatementSplitRequestDto& request,
    SageStatementSplitResultDto& outResult,
    CString& strError) const {
    outResult = SageStatementSplitResultDto();
    if (!ValidateItems(request.m_arrItems, strError))
        return FALSE;

    if (!request.m_bSplitEnabled) {
        SplitByLineLimit(request.m_arrItems, outResult.m_arrSheets);
        return TRUE;
    }

    if (static_cast<int>(request.m_arrItems.size()) > SAGE_STATEMENT_SPLIT_MAX_INPUT_LINES) {
        strError = SAGE_UI_STATEMENT_TOO_MANY_LINES;
        return FALSE;
    }

    std::vector<SageStatementItemDto> arrTargets;
    for (const SageStatementItemDto& item : request.m_arrItems) {
        if (item.m_nUnitPrice > SAGE_STATEMENT_UNIT_PRICE_LIMIT)
            outResult.m_arrExcludedItems.push_back(item);
        else
            arrTargets.push_back(item);
    }

    SageMoney nTargetTotal = CalcStatementTotal(CalcItemsSupply(arrTargets));
    BOOL bNeedsConfirmation = nTargetTotal >= SAGE_STATEMENT_TOTAL_LIMIT
        && nTargetTotal <= SAGE_STATEMENT_CONFIRM_MAX_TOTAL;
    if (bNeedsConfirmation && !request.m_bSplitConfirmed) {
        outResult.m_nStatus = SAGE_STATEMENT_SPLIT_NEEDS_CONFIRMATION;
        return TRUE;
    }

    if (!SplitByAmount(arrTargets, outResult.m_arrSheets, strError))
        return FALSE;

    SageStatementRuleChecker checker;
    checker.CheckSheets(outResult.m_arrSheets, outResult.m_check);
    return TRUE;
}

BOOL SageStatementSplitter::ValidateItems(
    const std::vector<SageStatementItemDto>& arrItems,
    CString& strError) const {
    for (const SageStatementItemDto& item : arrItems) {
        if (item.m_nQuantity <= 0) {
            strError = SAGE_UI_STATEMENT_INVALID_QUANTITY;
            return FALSE;
        }
        if (item.m_nUnitPrice <= 0) {
            strError = SAGE_UI_STATEMENT_INVALID_UNIT_PRICE;
            return FALSE;
        }
    }
    return TRUE;
}

void SageStatementSplitter::SplitByLineLimit(
    const std::vector<SageStatementItemDto>& arrItems,
    std::vector<SageStatementSheetDto>& outSheets) const {
    size_t nLinesPerSheet = static_cast<size_t>(SAGE_STATEMENT_MAX_LINES_PER_SHEET);
    for (size_t nFirst = 0; nFirst < arrItems.size(); nFirst += nLinesPerSheet) {
        size_t nEnd = (std::min)(nFirst + nLinesPerSheet, arrItems.size());
        SageStatementSheetDto sheet;
        sheet.m_arrLines.assign(arrItems.begin() + nFirst, arrItems.begin() + nEnd);
        outSheets.push_back(sheet);
    }
}

BOOL SageStatementSplitter::SplitByAmount(
    std::vector<SageStatementItemDto> arrRemaining,
    std::vector<SageStatementSheetDto>& outSheets,
    CString& strError) const {
    std::vector<SageMoney> arrUsedTotals;
    while (!arrRemaining.empty()) {
        if (CalcStatementTotal(CalcItemsSupply(arrRemaining)) < SAGE_STATEMENT_TOTAL_LIMIT) {
            SageStatementSheetDto lastSheet;
            lastSheet.m_arrLines = arrRemaining;
            outSheets.push_back(lastSheet);
            return TRUE;
        }

        SageStatementSheetDto sheet;
        if (!TakeNextSheet(arrRemaining, arrUsedTotals, sheet, strError))
            return FALSE;
        arrUsedTotals.push_back(CalcSheetTotal(sheet));
        outSheets.push_back(sheet);
    }
    return TRUE;
}

BOOL SageStatementSplitter::TakeNextSheet(
    std::vector<SageStatementItemDto>& arrRemaining,
    const std::vector<SageMoney>& arrUsedTotals,
    SageStatementSheetDto& outSheet,
    CString& strError) const {
    SageStatementSupplySearch search;
    if (!search.Build(arrRemaining, CalcMaxSheetSupply(), strError))
        return FALSE;

    SageMoney nRemainingSupply = CalcItemsSupply(arrRemaining);
    LONGLONG nStep = 0;
    if (!FindSheetStep(search, nRemainingSupply, arrUsedTotals, TRUE, nStep)
        && !FindSheetStep(search, nRemainingSupply, arrUsedTotals, FALSE, nStep)) {
        strError = SAGE_UI_STATEMENT_NO_SPLIT_FOUND;
        return FALSE;
    }

    std::vector<int> arrTaken;
    search.TakeQuantities(nStep, arrTaken);

    std::vector<SageStatementItemDto> arrLeft;
    for (size_t nLine = 0; nLine < arrRemaining.size(); ++nLine) {
        SageStatementItemDto item = arrRemaining[nLine];
        if (arrTaken[nLine] > 0) {
            SageStatementItemDto line = item;
            line.m_nQuantity = arrTaken[nLine];
            outSheet.m_arrLines.push_back(line);
        }
        item.m_nQuantity -= arrTaken[nLine];
        if (item.m_nQuantity > 0)
            arrLeft.push_back(item);
    }
    arrRemaining.swap(arrLeft);
    return TRUE;
}

BOOL SageStatementSplitter::FindSheetStep(
    const SageStatementSupplySearch& search,
    SageMoney nRemainingSupply,
    const std::vector<SageMoney>& arrUsedTotals,
    BOOL bTargetRangeOnly,
    LONGLONG& outStep) const {
    for (LONGLONG nStep = search.GetMaxStep(); nStep > 0; --nStep) {
        if (!search.IsReachable(nStep))
            continue;
        SageMoney nSupply = nStep * search.GetStepSupply();
        if (IsAcceptableSheetSupply(nSupply, nRemainingSupply, arrUsedTotals, bTargetRangeOnly)) {
            outStep = nStep;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL SageStatementSplitter::IsAcceptableSheetSupply(
    SageMoney nSupply,
    SageMoney nRemainingSupply,
    const std::vector<SageMoney>& arrUsedTotals,
    BOOL bTargetRangeOnly) const {
    SageMoney nTotal = CalcStatementTotal(nSupply);
    if (nTotal >= SAGE_STATEMENT_TOTAL_LIMIT)
        return FALSE;
    if (bTargetRangeOnly && (nTotal < SAGE_STATEMENT_TARGET_MIN_TOTAL || nTotal > SAGE_STATEMENT_TARGET_MAX_TOTAL))
        return FALSE;
    if (std::find(arrUsedTotals.begin(), arrUsedTotals.end(), nTotal) != arrUsedTotals.end())
        return FALSE;

    SageMoney nRestTotal = CalcStatementTotal(nRemainingSupply - nSupply);
    if (nRestTotal >= SAGE_STATEMENT_TOTAL_LIMIT)
        return TRUE;
    if (nRestTotal == nTotal)
        return FALSE;
    return std::find(arrUsedTotals.begin(), arrUsedTotals.end(), nRestTotal) == arrUsedTotals.end();
}

SageMoney SageStatementSplitter::CalcMaxSheetSupply() const {
    SageMoney nSupply = SAGE_STATEMENT_TOTAL_LIMIT * SAGE_PERCENT_BASE
        / (SAGE_PERCENT_BASE + SAGE_STATEMENT_TAX_PERCENT);
    while (CalcStatementTotal(nSupply) >= SAGE_STATEMENT_TOTAL_LIMIT)
        --nSupply;
    while (CalcStatementTotal(nSupply + 1) < SAGE_STATEMENT_TOTAL_LIMIT)
        ++nSupply;
    return nSupply;
}
