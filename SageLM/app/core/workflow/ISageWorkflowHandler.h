#pragma once

#include "app/core/workflow/SageWorkflowTab.h"
#include "app/core/workflow/SageWorkflowResultTable.h"
#include "app/core/workflow/SageWorkflowResultPresenter.h"

class ISageWorkflowHandler
{
public:
    virtual ~ISageWorkflowHandler() {}

    virtual int GetWorkflowType() const = 0;

    virtual LPCWSTR GetHeaderTitle() const = 0;
    virtual LPCWSTR GetInputSectionLabel() const = 0;
    virtual LPCWSTR GetActionButtonLabel() const = 0;

    virtual int GetTabCount() const = 0;
    virtual const SageWorkflowTab& GetTab(int nVisualTabIndex) const = 0;

    virtual int GetResultColumnCount(int nTaskType) const = 0;
    virtual const SageWorkflowColumn& GetResultColumn(int nTaskType, int nColumnIndex) const = 0;
    virtual SageWorkflowResultStyle GetResultStyle(int nTaskType) const = 0;
    virtual BOOL UsesCustomResultTable(int nTaskType) const = 0;
    virtual BOOL BuildResultSummary(
        int nTaskType,
        const std::vector<SageResultRow>& arrVisibleRows,
        const CString& strResponseJson,
        std::vector<SageResultSummaryItem>& outItems) const = 0;
    virtual BOOL BuildResultTotals(
        int nTaskType,
        const std::vector<SageResultRow>& arrVisibleRows,
        std::vector<SageResultTotalCell>& outCells) const = 0;

    virtual int GetFilterCriteriaCount() const = 0;
    virtual const SageWorkflowFilterCriteria& GetFilterCriteria(int nIndex) const = 0;

    virtual LPCWSTR GetInputDialogTitle() const = 0;
    virtual BOOL UsesInputTable() const = 0;
    virtual BOOL RequiresOutputFolder() const = 0;
    virtual BOOL ChangesStoredData() const = 0;
    virtual LPCWSTR FindGenerateCompletedMessage() const = 0;

    virtual BOOL ValidateSelectedRows(int nSelectedCount, BOOL bHasSelectedRowNums, CString& strError) const = 0;
    virtual BOOL BuildRunConfirmation(int nTaskType, CString& strMessage) const = 0;

    virtual LPCWSTR GetRequestId(int nTaskType) const = 0;
    virtual CString RunTask(int nTaskType, const CString& strPayloadJson) const = 0;
    virtual BOOL BuildResultRows(
        int nTaskType,
        const CString& strResponseJson,
        std::vector<SageResultRow>& outRows) const = 0;
};
