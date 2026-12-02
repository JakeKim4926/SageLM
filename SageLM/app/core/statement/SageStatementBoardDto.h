#pragma once

#include "app/core/statement/SageStatementDto.h"

enum SageStatementSheetBadge {
    SAGE_STATEMENT_BADGE_NONE,
    SAGE_STATEMENT_BADGE_TARGET,
    SAGE_STATEMENT_BADGE_OUTSIDE,
    SAGE_STATEMENT_BADGE_REMAINDER,
    SAGE_STATEMENT_BADGE_EMPTY
};

struct SageStatementBoardSheetDto
{
    CString m_strDate;
    std::vector<SageStatementItemDto> m_arrLines;
};

struct SageStatementSheetStateDto
{
    SageStatementSheetStateDto() {
        m_nSupply = 0;
        m_nTax = 0;
        m_nTotal = 0;
        m_nBadge = SAGE_STATEMENT_BADGE_NONE;
        m_bOverLimit = FALSE;
        m_nSameTotalSheet = SAGE_STATEMENT_NO_INDEX;
        m_bUnitPriceOver = FALSE;
        m_bLinesOver = FALSE;
        m_bDateValid = TRUE;
    }

    SageMoney m_nSupply;
    SageMoney m_nTax;
    SageMoney m_nTotal;
    SageStatementSheetBadge m_nBadge;
    BOOL m_bOverLimit;
    int m_nSameTotalSheet;
    BOOL m_bUnitPriceOver;
    BOOL m_bLinesOver;
    BOOL m_bDateValid;
};

struct SageStatementBoardCheckDto
{
    SageStatementBoardCheckDto() {
        m_bRulesApplied = FALSE;
        m_nOverLimitSheets = 0;
        m_nSameTotalSheets = 0;
        m_nUnitPriceSheets = 0;
        m_nLinesOverSheets = 0;
        m_nOutsideTargetSheets = 0;
        m_nEmptySheets = 0;
        m_nInvalidDates = 0;
        m_nTotal = 0;
        m_bCanSave = FALSE;
    }

    std::vector<SageStatementSheetStateDto> m_arrSheets;
    BOOL m_bRulesApplied;
    int m_nOverLimitSheets;
    int m_nSameTotalSheets;
    int m_nUnitPriceSheets;
    int m_nLinesOverSheets;
    int m_nOutsideTargetSheets;
    int m_nEmptySheets;
    int m_nInvalidDates;
    SageMoney m_nTotal;
    BOOL m_bCanSave;
};
