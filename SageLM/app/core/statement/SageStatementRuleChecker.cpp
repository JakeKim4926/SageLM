#include "pch.h"
#include "app/core/statement/SageStatementAmount.h"
#include "app/core/statement/SageStatementRuleChecker.h"

void SageStatementRuleChecker::CheckSheets(
    const std::vector<SageStatementSheetDto>& arrSheets,
    SageStatementCheckResultDto& outResult) const {
    outResult.m_arrViolations.clear();
    outResult.m_arrNotices.clear();

    std::vector<SageMoney> arrTotals;
    for (int nSheet = 0; nSheet < static_cast<int>(arrSheets.size()); ++nSheet) {
        SageMoney nTotal = CalcSheetTotal(arrSheets[nSheet]);
        arrTotals.push_back(nTotal);
        CheckSheetTotal(nSheet, nTotal, outResult);
        CheckSheetLines(nSheet, arrSheets[nSheet], outResult);
    }
    CheckDuplicateTotals(arrTotals, outResult);
}

void SageStatementRuleChecker::CheckSheetTotal(
    int nSheetIndex,
    SageMoney nTotal,
    SageStatementCheckResultDto& outResult) const {
    if (nTotal >= SAGE_STATEMENT_TOTAL_LIMIT)
        AddIssue(outResult.m_arrViolations, SAGE_STATEMENT_TOTAL_OVER_LIMIT, nSheetIndex, SAGE_STATEMENT_NO_INDEX, SAGE_STATEMENT_NO_INDEX);
    else if (nTotal < SAGE_STATEMENT_TARGET_MIN_TOTAL || nTotal > SAGE_STATEMENT_TARGET_MAX_TOTAL)
        AddIssue(outResult.m_arrNotices, SAGE_STATEMENT_TOTAL_OUTSIDE_TARGET, nSheetIndex, SAGE_STATEMENT_NO_INDEX, SAGE_STATEMENT_NO_INDEX);
}

void SageStatementRuleChecker::CheckSheetLines(
    int nSheetIndex,
    const SageStatementSheetDto& sheet,
    SageStatementCheckResultDto& outResult) const {
    if (static_cast<int>(sheet.m_arrLines.size()) > SAGE_STATEMENT_MAX_LINES_PER_SHEET)
        AddIssue(outResult.m_arrViolations, SAGE_STATEMENT_LINE_COUNT_OVER, nSheetIndex, SAGE_STATEMENT_NO_INDEX, SAGE_STATEMENT_NO_INDEX);

    for (int nLine = 0; nLine < static_cast<int>(sheet.m_arrLines.size()); ++nLine) {
        if (sheet.m_arrLines[nLine].m_nUnitPrice > SAGE_STATEMENT_UNIT_PRICE_LIMIT)
            AddIssue(outResult.m_arrViolations, SAGE_STATEMENT_UNIT_PRICE_OVER_LIMIT, nSheetIndex, SAGE_STATEMENT_NO_INDEX, nLine);
    }
}

void SageStatementRuleChecker::CheckDuplicateTotals(
    const std::vector<SageMoney>& arrTotals,
    SageStatementCheckResultDto& outResult) const {
    for (int nSheet = 0; nSheet < static_cast<int>(arrTotals.size()); ++nSheet) {
        for (int nOther = nSheet + 1; nOther < static_cast<int>(arrTotals.size()); ++nOther) {
            if (arrTotals[nSheet] == arrTotals[nOther])
                AddIssue(outResult.m_arrViolations, SAGE_STATEMENT_DUPLICATE_TOTAL, nSheet, nOther, SAGE_STATEMENT_NO_INDEX);
        }
    }
}

void SageStatementRuleChecker::AddIssue(
    std::vector<SageStatementIssueDto>& arrIssues,
    SageStatementIssueKind nKind,
    int nSheetIndex,
    int nOtherSheetIndex,
    int nLineIndex) const {
    SageStatementIssueDto issue;
    issue.m_nKind = nKind;
    issue.m_nSheetIndex = nSheetIndex;
    issue.m_nOtherSheetIndex = nOtherSheetIndex;
    issue.m_nLineIndex = nLineIndex;
    arrIssues.push_back(issue);
}
