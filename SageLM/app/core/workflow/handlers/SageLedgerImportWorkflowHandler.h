#pragma once

#include "app/core/workflow/ISageWorkflowHandler.h"
#include "app/core/import/ISageWorkbookReader.h"
#include "app/core/import/ISageLedgerImportStore.h"

class SageLedgerImportWorkflowHandler : public ISageWorkflowHandler
{
public:
    SageLedgerImportWorkflowHandler();

private:
    SageLedgerImportWorkflowHandler(const SageLedgerImportWorkflowHandler& rhs);
    SageLedgerImportWorkflowHandler& operator=(const SageLedgerImportWorkflowHandler& rhs);

public:
    void Connect(ISageWorkbookReader* pReader, ISageLedgerImportStore* pStore);

public:
    virtual int GetWorkflowType() const;

    virtual LPCWSTR GetHeaderTitle() const;
    virtual LPCWSTR GetInputSectionLabel() const;
    virtual LPCWSTR GetActionButtonLabel() const;

    virtual int GetTabCount() const;
    virtual const SageWorkflowTab& GetTab(int nVisualTabIndex) const;

    virtual int GetResultColumnCount(int nTaskType) const;
    virtual const SageWorkflowColumn& GetResultColumn(int nTaskType, int nColumnIndex) const;
    virtual SageWorkflowResultStyle GetResultStyle(int nTaskType) const;
    virtual BOOL UsesCustomResultTable(int nTaskType) const;
    virtual BOOL BuildResultSummary(
        int nTaskType,
        const std::vector<SageResultRow>& arrVisibleRows,
        const CString& strResponseJson,
        std::vector<SageResultSummaryItem>& outItems) const;
    virtual BOOL BuildResultTotals(
        int nTaskType,
        const std::vector<SageResultRow>& arrVisibleRows,
        std::vector<SageResultTotalCell>& outCells) const;

    virtual int GetFilterCriteriaCount() const;
    virtual const SageWorkflowFilterCriteria& GetFilterCriteria(int nIndex) const;

    virtual LPCWSTR GetInputDialogTitle() const;
    virtual BOOL UsesInputTable() const;
    virtual BOOL RequiresOutputFolder() const;
    virtual BOOL ChangesStoredData() const;
    virtual LPCWSTR FindGenerateCompletedMessage() const;

    virtual BOOL ValidateSelectedRows(int nSelectedCount, BOOL bHasSelectedRowNums, CString& strError) const;
    virtual BOOL BuildRunConfirmation(int nTaskType, CString& strMessage) const;

    virtual LPCWSTR GetRequestId(int nTaskType) const;
    virtual CString RunTask(int nTaskType, const CString& strPayloadJson) const;
    virtual BOOL BuildResultRows(
        int nTaskType,
        const CString& strResponseJson,
        std::vector<SageResultRow>& outRows) const;

private:
    ISageWorkbookReader* m_pReader;
    ISageLedgerImportStore* m_pStore;
};
