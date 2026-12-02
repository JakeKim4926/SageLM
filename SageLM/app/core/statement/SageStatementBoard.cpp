#include "pch.h"
#include "app/core/statement/SageStatementBoard.h"
#include "app/core/statement/SageStatementAmount.h"
#include "app/core/statement/SageStatementRuleChecker.h"
#include "app/common/SageIsoDate.h"

SageStatementBoard::SageStatementBoard()
    : m_bSplitRuleEnabled(FALSE)
    , m_bDirty(FALSE) {
}

void SageStatementBoard::Start(const std::vector<SageStatementItemDto>& arrTargets, BOOL bSplitRuleEnabled,
                               const CString& strDefaultDate) {
    m_arrTargets = arrTargets;
    m_bSplitRuleEnabled = bSplitRuleEnabled;
    m_strDefaultDate = strDefaultDate;
    m_arrIncluded.clear();
    for (const SageStatementItemDto& item : m_arrTargets)
        m_arrIncluded.push_back(IsOverUnitPriceLimit(item) ? FALSE : TRUE);
    BuildSheets();
    m_bDirty = FALSE;
}

void SageStatementBoard::Clear() {
    m_arrTargets.clear();
    m_arrIncluded.clear();
    m_arrSheets.clear();
    m_strDefaultDate.Empty();
    m_bSplitRuleEnabled = FALSE;
    m_bDirty = FALSE;
}

void SageStatementBoard::SetIncluded(int nTargetIndex, BOOL bIncluded) {
    if (nTargetIndex < 0 || nTargetIndex >= static_cast<int>(m_arrTargets.size()))
        return;
    if ((m_arrIncluded[nTargetIndex] ? TRUE : FALSE) == (bIncluded ? TRUE : FALSE))
        return;
    m_arrIncluded[nTargetIndex] = bIncluded ? TRUE : FALSE;
    const SageStatementItemDto& target = m_arrTargets[nTargetIndex];
    if (!bIncluded) {
        RemoveTargetLines(target.m_nOrderItemId);
    } else {
        if (m_arrSheets.empty()) {
            SageStatementBoardSheetDto sheet;
            sheet.m_strDate = m_strDefaultDate;
            m_arrSheets.push_back(sheet);
        }
        AddLineToSheet(static_cast<int>(m_arrSheets.size()) - 1, target);
    }
    m_bDirty = TRUE;
}

void SageStatementBoard::SetSheetDate(int nSheetIndex, const CString& strDate) {
    if (nSheetIndex < 0 || nSheetIndex >= static_cast<int>(m_arrSheets.size()))
        return;
    if (m_arrSheets[nSheetIndex].m_strDate == strDate)
        return;
    m_arrSheets[nSheetIndex].m_strDate = strDate;
    m_bDirty = TRUE;
}

void SageStatementBoard::SetAllIncluded(BOOL bIncluded) {
    for (int i = 0; i < static_cast<int>(m_arrTargets.size()); ++i)
        SetIncluded(i, bIncluded);
}

void SageStatementBoard::AddSheet() {
    SageStatementBoardSheetDto sheet;
    sheet.m_strDate = m_strDefaultDate;
    m_arrSheets.push_back(sheet);
    m_bDirty = TRUE;
}

BOOL SageStatementBoard::RemoveEmptySheet(int nSheetIndex) {
    if (nSheetIndex < 0 || nSheetIndex >= static_cast<int>(m_arrSheets.size()) || !m_arrSheets[nSheetIndex].m_arrLines.empty())
        return FALSE;
    m_arrSheets.erase(m_arrSheets.begin() + nSheetIndex);
    m_bDirty = TRUE;
    return TRUE;
}

BOOL SageStatementBoard::MoveLine(int nFromSheet, int nLineIndex, int nToSheet) {
    if (!IsValidLine(nFromSheet, nLineIndex))
        return FALSE;
    return SplitLine(nFromSheet, nLineIndex, m_arrSheets[nFromSheet].m_arrLines[nLineIndex].m_nQuantity, nToSheet);
}

BOOL SageStatementBoard::SplitLine(int nFromSheet, int nLineIndex, int nQuantity, int nToSheet) {
    if (!IsValidLine(nFromSheet, nLineIndex) || nToSheet == nFromSheet || nToSheet < 0 ||
        nToSheet > static_cast<int>(m_arrSheets.size()))
        return FALSE;
    SageStatementItemDto& source = m_arrSheets[nFromSheet].m_arrLines[nLineIndex];
    if (nQuantity < 1 || nQuantity > source.m_nQuantity)
        return FALSE;
    SageStatementItemDto moved = source;
    moved.m_nQuantity = nQuantity;
    if (nQuantity == source.m_nQuantity)
        m_arrSheets[nFromSheet].m_arrLines.erase(m_arrSheets[nFromSheet].m_arrLines.begin() + nLineIndex);
    else
        source.m_nQuantity -= nQuantity;
    if (nToSheet == static_cast<int>(m_arrSheets.size())) {
        SageStatementBoardSheetDto sheet;
        sheet.m_strDate = m_strDefaultDate;
        m_arrSheets.push_back(sheet);
    }
    AddLineToSheet(nToSheet, moved);
    m_bDirty = TRUE;
    return TRUE;
}

BOOL SageStatementBoard::PreviewSplit(int nFromSheet, int nLineIndex, int nQuantity, int nToSheet,
                                      SageStatementBoardCheckDto& outCheck) const {
    SageStatementBoard preview = *this;
    if (!preview.SplitLine(nFromSheet, nLineIndex, nQuantity, nToSheet))
        return FALSE;
    preview.BuildCheck(outCheck);
    return TRUE;
}

BOOL SageStatementBoard::NeedsSplitQuestion() const {
    if (!m_bSplitRuleEnabled)
        return FALSE;
    SageMoney nSupply = 0;
    for (size_t i = 0; i < m_arrTargets.size(); ++i) {
        if (m_arrIncluded[i])
            nSupply += CalcLineSupply(m_arrTargets[i]);
    }
    return (CalcStatementTotal(nSupply) > SAGE_STATEMENT_ONE_SHEET_MAX_TOTAL) ? TRUE : FALSE;
}

BOOL SageStatementBoard::IsSplitRuleEnabled() const {
    return m_bSplitRuleEnabled;
}

BOOL SageStatementBoard::IsDirty() const {
    return m_bDirty;
}

BOOL SageStatementBoard::IsIncluded(int nTargetIndex) const {
    if (nTargetIndex < 0 || nTargetIndex >= static_cast<int>(m_arrIncluded.size()))
        return FALSE;
    return m_arrIncluded[nTargetIndex];
}

BOOL SageStatementBoard::AreAllIncluded() const {
    for (BOOL bIncluded : m_arrIncluded) {
        if (!bIncluded)
            return FALSE;
    }
    return m_arrIncluded.empty() ? FALSE : TRUE;
}

int SageStatementBoard::GetTargetQuantity(__int64 nOrderItemId) const {
    for (const SageStatementItemDto& target : m_arrTargets) {
        if (target.m_nOrderItemId == nOrderItemId)
            return target.m_nQuantity;
    }
    return 0;
}

int SageStatementBoard::GetIncludedCount() const {
    int nCount = 0;
    for (BOOL bIncluded : m_arrIncluded) {
        if (bIncluded)
            ++nCount;
    }
    return nCount;
}

int SageStatementBoard::GetLeftOutOverLimitCount() const {
    int nCount = 0;
    for (size_t i = 0; i < m_arrTargets.size(); ++i) {
        if (!m_arrIncluded[i] && IsOverUnitPriceLimit(m_arrTargets[i]))
            ++nCount;
    }
    return nCount;
}

const std::vector<SageStatementItemDto>& SageStatementBoard::GetTargets() const {
    return m_arrTargets;
}

const std::vector<SageStatementBoardSheetDto>& SageStatementBoard::GetSheets() const {
    return m_arrSheets;
}

void SageStatementBoard::BuildCheck(SageStatementBoardCheckDto& outCheck) const {
    outCheck = SageStatementBoardCheckDto();
    outCheck.m_bRulesApplied = m_bSplitRuleEnabled;
    CheckSheetStates(outCheck);
    CheckRules(outCheck);
    BOOL bViolated = (outCheck.m_nOverLimitSheets > 0 || outCheck.m_nSameTotalSheets > 0 ||
                      outCheck.m_nUnitPriceSheets > 0 || outCheck.m_nLinesOverSheets > 0) ? TRUE : FALSE;
    outCheck.m_bCanSave = (!m_arrSheets.empty() && !bViolated && outCheck.m_nEmptySheets == 0 &&
                           outCheck.m_nInvalidDates == 0) ? TRUE : FALSE;
}

void SageStatementBoard::BuildDocuments(std::vector<SageStatementDocumentDto>& arrDocuments) const {
    arrDocuments.clear();
    for (const SageStatementBoardSheetDto& sheet : m_arrSheets) {
        SageStatementDocumentDto document;
        document.m_strDate = sheet.m_strDate;
        document.m_arrLines = sheet.m_arrLines;
        arrDocuments.push_back(document);
    }
}

SageMoney SageStatementBoard::CalcLineTotal(const SageStatementItemDto& item) {
    return CalcStatementTotal(CalcLineSupply(item));
}

void SageStatementBoard::BuildSheets() {
    m_arrSheets.clear();
    SageStatementBoardSheetDto sheet;
    sheet.m_strDate = m_strDefaultDate;
    for (size_t i = 0; i < m_arrTargets.size(); ++i) {
        if (!m_arrIncluded[i])
            continue;
        if (!m_bSplitRuleEnabled && static_cast<int>(sheet.m_arrLines.size()) == SAGE_STATEMENT_MAX_LINES_PER_SHEET) {
            m_arrSheets.push_back(sheet);
            sheet.m_arrLines.clear();
        }
        sheet.m_arrLines.push_back(m_arrTargets[i]);
    }
    m_arrSheets.push_back(sheet);
}

void SageStatementBoard::RemoveTargetLines(__int64 nOrderItemId) {
    for (SageStatementBoardSheetDto& sheet : m_arrSheets) {
        std::vector<SageStatementItemDto> arrKept;
        for (const SageStatementItemDto& line : sheet.m_arrLines) {
            if (line.m_nOrderItemId != nOrderItemId)
                arrKept.push_back(line);
        }
        sheet.m_arrLines = arrKept;
    }
}

BOOL SageStatementBoard::IsValidLine(int nSheetIndex, int nLineIndex) const {
    return (nSheetIndex >= 0 && nSheetIndex < static_cast<int>(m_arrSheets.size()) && nLineIndex >= 0 &&
            nLineIndex < static_cast<int>(m_arrSheets[nSheetIndex].m_arrLines.size())) ? TRUE : FALSE;
}

void SageStatementBoard::AddLineToSheet(int nSheetIndex, const SageStatementItemDto& line) {
    std::vector<SageStatementItemDto>& arrLines = m_arrSheets[nSheetIndex].m_arrLines;
    for (SageStatementItemDto& existing : arrLines) {
        if (existing.m_nOrderItemId == line.m_nOrderItemId) {
            existing.m_nQuantity += line.m_nQuantity;
            return;
        }
    }
    arrLines.push_back(line);
}

void SageStatementBoard::CheckSheetStates(SageStatementBoardCheckDto& outCheck) const {
    for (const SageStatementBoardSheetDto& sheet : m_arrSheets) {
        SageStatementSheetStateDto state;
        state.m_nSupply = CalcItemsSupply(sheet.m_arrLines);
        state.m_nTax = CalcStatementTax(state.m_nSupply);
        state.m_nTotal = state.m_nSupply + state.m_nTax;
        state.m_bDateValid = SageIsoDate::IsValid(sheet.m_strDate);
        if (sheet.m_arrLines.empty()) {
            state.m_nBadge = SAGE_STATEMENT_BADGE_EMPTY;
            ++outCheck.m_nEmptySheets;
        }
        if (!state.m_bDateValid)
            ++outCheck.m_nInvalidDates;
        outCheck.m_nTotal += state.m_nTotal;
        outCheck.m_arrSheets.push_back(state);
    }
}

void SageStatementBoard::CheckRules(SageStatementBoardCheckDto& outCheck) const {
    std::vector<SageStatementSheetDto> arrSheets;
    for (const SageStatementBoardSheetDto& sheet : m_arrSheets) {
        SageStatementSheetDto checked;
        checked.m_arrLines = sheet.m_arrLines;
        arrSheets.push_back(checked);
    }
    SageStatementCheckResultDto result;
    SageStatementRuleChecker checker;
    checker.CheckSheets(arrSheets, result);
    for (const SageStatementIssueDto& issue : result.m_arrViolations) {
        SageStatementSheetStateDto& state = outCheck.m_arrSheets[issue.m_nSheetIndex];
        if (issue.m_nKind == SAGE_STATEMENT_LINE_COUNT_OVER) {
            state.m_bLinesOver = TRUE;
            continue;
        }
        if (!m_bSplitRuleEnabled)
            continue;
        if (issue.m_nKind == SAGE_STATEMENT_TOTAL_OVER_LIMIT) {
            state.m_bOverLimit = TRUE;
        } else if (issue.m_nKind == SAGE_STATEMENT_UNIT_PRICE_OVER_LIMIT) {
            state.m_bUnitPriceOver = TRUE;
        } else if (issue.m_nKind == SAGE_STATEMENT_DUPLICATE_TOTAL &&
                   !arrSheets[issue.m_nSheetIndex].m_arrLines.empty() &&
                   !arrSheets[issue.m_nOtherSheetIndex].m_arrLines.empty()) {
            state.m_nSameTotalSheet = issue.m_nOtherSheetIndex;
            outCheck.m_arrSheets[issue.m_nOtherSheetIndex].m_nSameTotalSheet = issue.m_nSheetIndex;
        }
    }

    int nLastSheet = static_cast<int>(outCheck.m_arrSheets.size()) - 1;
    for (int nSheet = 0; nSheet <= nLastSheet; ++nSheet) {
        SageStatementSheetStateDto& state = outCheck.m_arrSheets[nSheet];
        if (state.m_bLinesOver)
            ++outCheck.m_nLinesOverSheets;
        if (state.m_bOverLimit)
            ++outCheck.m_nOverLimitSheets;
        if (state.m_bUnitPriceOver)
            ++outCheck.m_nUnitPriceSheets;
        if (state.m_nSameTotalSheet != SAGE_STATEMENT_NO_INDEX)
            ++outCheck.m_nSameTotalSheets;
        if (!m_bSplitRuleEnabled || state.m_nBadge == SAGE_STATEMENT_BADGE_EMPTY)
            continue;
        if (state.m_nTotal >= SAGE_STATEMENT_TARGET_MIN_TOTAL && state.m_nTotal <= SAGE_STATEMENT_TARGET_MAX_TOTAL) {
            state.m_nBadge = SAGE_STATEMENT_BADGE_TARGET;
        } else if (nSheet == nLastSheet) {
            state.m_nBadge = SAGE_STATEMENT_BADGE_REMAINDER;
        } else {
            state.m_nBadge = SAGE_STATEMENT_BADGE_OUTSIDE;
            if (!state.m_bOverLimit)
                ++outCheck.m_nOutsideTargetSheets;
        }
    }
}

BOOL SageStatementBoard::IsOverUnitPriceLimit(const SageStatementItemDto& item) const {
    return (m_bSplitRuleEnabled && item.m_nUnitPrice > SAGE_STATEMENT_UNIT_PRICE_LIMIT) ? TRUE : FALSE;
}
