#pragma once

#include "app/core/statement/SageStatementDefine.h"

struct SageStatementItemDto
{
    SageStatementItemDto() {
        m_nOrderItemId = 0;
        m_nQuantity = 0;
        m_nUnitPrice = 0;
    }

    __int64 m_nOrderItemId;
    CString m_strOrderNo;
    CString m_strItemName;
    CString m_strUnit;
    int m_nQuantity;
    SageMoney m_nUnitPrice;
};

struct SageStatementSheetDto
{
    std::vector<SageStatementItemDto> m_arrLines;
};

struct SageStatementIssueDto
{
    SageStatementIssueDto() {
        m_nKind = SAGE_STATEMENT_TOTAL_OVER_LIMIT;
        m_nSheetIndex = SAGE_STATEMENT_NO_INDEX;
        m_nOtherSheetIndex = SAGE_STATEMENT_NO_INDEX;
        m_nLineIndex = SAGE_STATEMENT_NO_INDEX;
    }

    SageStatementIssueKind m_nKind;
    int m_nSheetIndex;
    int m_nOtherSheetIndex;
    int m_nLineIndex;
};

struct SageStatementCheckResultDto
{
    std::vector<SageStatementIssueDto> m_arrViolations;
    std::vector<SageStatementIssueDto> m_arrNotices;
};

struct SageStatementSplitRequestDto
{
    SageStatementSplitRequestDto() {
        m_bSplitEnabled = FALSE;
        m_bSplitConfirmed = FALSE;
    }

    std::vector<SageStatementItemDto> m_arrItems;
    BOOL m_bSplitEnabled;
    BOOL m_bSplitConfirmed;
};

struct SageStatementSplitResultDto
{
    SageStatementSplitResultDto() {
        m_nStatus = SAGE_STATEMENT_SPLIT_DONE;
    }

    SageStatementSplitStatus m_nStatus;
    std::vector<SageStatementSheetDto> m_arrSheets;
    std::vector<SageStatementItemDto> m_arrExcludedItems;
    SageStatementCheckResultDto m_check;
};
