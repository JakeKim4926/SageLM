#pragma once

#include "pch.h"
#include "app/core/ledger/SageLedgerTypes.h"
#include "app/core/order/SageOrderDto.h"

struct SageLedgerQueryResult
{
    SageLedgerQueryResult() {
        nGeneration = 0;
        bSuccess = FALSE;
        dwElapsedMs = 0;
    }

    int nGeneration;
    BOOL bSuccess;
    CString strError;
    std::vector<__int64> arrIds;
    std::vector<SageLedgerRecord> arrFirstPage;
    SageLedgerSummary summary;
    DWORD dwElapsedMs;
};

struct SageLedgerPageResult
{
    SageLedgerPageResult() {
        nGeneration = 0;
        nPage = 0;
        bSuccess = FALSE;
    }

    int nGeneration;
    int nPage;
    BOOL bSuccess;
    CString strError;
    std::vector<SageLedgerRecord> arrRecords;
};

struct SageLedgerOptionsResult
{
    SageLedgerOptionsResult() {
        bSuccess = FALSE;
    }

    BOOL bSuccess;
    CString strCompany;
    CString strError;
    SageLedgerCustomerOptions options;
};

struct SageLedgerUpdateResult
{
    SageLedgerUpdateResult() {
        bSuccess = FALSE;
        nKind = SAGE_LEDGER_UPDATE_RECEIVE;
    }

    BOOL bSuccess;
    CString strError;
    SageLedgerUpdateKind nKind;
    std::vector<__int64> arrIds;
    SageOrderConfirmOutcomeDto confirmOutcome;
};

struct SageLedgerRowLoadResult
{
    SageLedgerRowLoadResult() {
        bSuccess = FALSE;
        bFound = FALSE;
        nRequestedId = 0;
    }

    BOOL bSuccess;
    BOOL bFound;
    __int64 nRequestedId;
    CString strError;
    SageLedgerRecord record;
    SageLedgerEditOptions options;
};

struct SageLedgerRowSaveResult
{
    SageLedgerRowSaveResult() {
        bSuccess = FALSE;
        nSavedId = 0;
    }

    BOOL bSuccess;
    CString strError;
    __int64 nSavedId;
};

struct SageLedgerExportResult
{
    SageLedgerExportResult() {
        bSuccess = FALSE;
        nExportedRows = 0;
        dwElapsedMs = 0;
    }

    BOOL bSuccess;
    CString strError;
    int nExportedRows;
    DWORD dwElapsedMs;
};

class SageLedgerLoader
{
public:
    BOOL SubmitQuery(HWND hNotifyWnd, int nGeneration, const SageLedgerFilter& filter, const SageLedgerSort& sort);
    BOOL SubmitPage(HWND hNotifyWnd, int nGeneration, int nPage, const std::vector<__int64>& arrIds);
    BOOL SubmitOptions(HWND hNotifyWnd, const CString& strCompany);
    BOOL SubmitUpdate(HWND hNotifyWnd, SageLedgerUpdateKind nKind, const std::vector<__int64>& arrIds);
    BOOL SubmitRowLoad(HWND hNotifyWnd, __int64 nId);
    BOOL SubmitRowSave(HWND hNotifyWnd, const SageLedgerRecord& record);
    BOOL SubmitExport(HWND hNotifyWnd, const std::vector<__int64>& arrIds, const CString& strOutputPath);
    void WaitForIdle();
};
