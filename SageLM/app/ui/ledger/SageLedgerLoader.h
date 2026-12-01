#pragma once

#include "pch.h"
#include "app/core/ledger/SageLedgerTypes.h"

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

class SageLedgerLoader
{
public:
    BOOL SubmitQuery(HWND hNotifyWnd, int nGeneration, const SageLedgerFilter& filter, const SageLedgerSort& sort);
    BOOL SubmitPage(HWND hNotifyWnd, int nGeneration, int nPage, const std::vector<__int64>& arrIds);
    BOOL SubmitOptions(HWND hNotifyWnd, const CString& strCompany);
    void WaitForIdle();
};
