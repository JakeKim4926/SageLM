#include "pch.h"
#include "app/ui/ledger/SageLedgerLoader.h"
#include "app/core/ledger/SageLedgerAccess.h"
#include "SageDefine.h"

namespace {

volatile LONG g_nRunningWorkers = 0;

struct SageLedgerQueryTask
{
    HWND hNotifyWnd;
    int nGeneration;
    SageLedgerFilter filter;
    SageLedgerSort sort;
};

struct SageLedgerPageTask
{
    HWND hNotifyWnd;
    int nGeneration;
    int nPage;
    std::vector<__int64> arrIds;
};

struct SageLedgerOptionsTask
{
    HWND hNotifyWnd;
    CString strCompany;
};



void PostQueryResult(HWND hWnd, SageLedgerQueryResult* pResult) {
    if (!::IsWindow(hWnd) || !::PostMessage(hWnd, WM_SAGE_LEDGER_QUERY_DONE, 0, reinterpret_cast<LPARAM>(pResult)))
        delete pResult;
}

void PostPageResult(HWND hWnd, SageLedgerPageResult* pResult) {
    if (!::IsWindow(hWnd) || !::PostMessage(hWnd, WM_SAGE_LEDGER_PAGE_DONE, 0, reinterpret_cast<LPARAM>(pResult)))
        delete pResult;
}

void PostOptionsResult(HWND hWnd, SageLedgerOptionsResult* pResult) {
    if (!::IsWindow(hWnd) || !::PostMessage(hWnd, WM_SAGE_LEDGER_OPTIONS_DONE, 0, reinterpret_cast<LPARAM>(pResult)))
        delete pResult;
}

UINT RunLedgerQueryWorker(LPVOID pParam) {
    SageLedgerQueryTask* pTask = static_cast<SageLedgerQueryTask*>(pParam);
    SageLedgerQueryResult* pResult = new SageLedgerQueryResult();
    pResult->nGeneration = pTask->nGeneration;
    ULONGLONG nStart = ::GetTickCount64();

    ISageLedgerStore* pStore = SageLedgerAccess::FindStore();
    if (pStore == NULL)
        pResult->strError = SAGE_UI_LEDGER_STORE_MISSING;
    else if (pStore->QueryIds(pTask->filter, pTask->sort, pResult->arrIds, pResult->strError))
        pResult->bSuccess = pStore->QuerySummary(pTask->filter, pResult->summary, pResult->strError);

    pResult->dwElapsedMs = static_cast<DWORD>(::GetTickCount64() - nStart);
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    PostQueryResult(hNotifyWnd, pResult);
    ::InterlockedDecrement(&g_nRunningWorkers);
    return 0;
}

UINT RunLedgerPageWorker(LPVOID pParam) {
    SageLedgerPageTask* pTask = static_cast<SageLedgerPageTask*>(pParam);
    SageLedgerPageResult* pResult = new SageLedgerPageResult();
    pResult->nGeneration = pTask->nGeneration;
    pResult->nPage = pTask->nPage;

    ISageLedgerStore* pStore = SageLedgerAccess::FindStore();
    if (pStore == NULL)
        pResult->strError = SAGE_UI_LEDGER_STORE_MISSING;
    else
        pResult->bSuccess = pStore->LoadRecords(pTask->arrIds, pResult->arrRecords, pResult->strError);

    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    PostPageResult(hNotifyWnd, pResult);
    ::InterlockedDecrement(&g_nRunningWorkers);
    return 0;
}

UINT RunLedgerOptionsWorker(LPVOID pParam) {
    SageLedgerOptionsTask* pTask = static_cast<SageLedgerOptionsTask*>(pParam);
    SageLedgerOptionsResult* pResult = new SageLedgerOptionsResult();
    pResult->strCompany = pTask->strCompany;

    ISageLedgerStore* pStore = SageLedgerAccess::FindStore();
    if (pStore == NULL)
        pResult->strError = SAGE_UI_LEDGER_STORE_MISSING;
    else
        pResult->bSuccess = pStore->LoadCustomerOptions(pTask->strCompany, pResult->options, pResult->strError);

    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    PostOptionsResult(hNotifyWnd, pResult);
    ::InterlockedDecrement(&g_nRunningWorkers);
    return 0;
}

BOOL StartWorker(AFX_THREADPROC pfnWorker, LPVOID pTask) {
    ::InterlockedIncrement(&g_nRunningWorkers);
    if (AfxBeginThread(pfnWorker, pTask, THREAD_PRIORITY_NORMAL, 0, 0, NULL) != NULL)
        return TRUE;
    ::InterlockedDecrement(&g_nRunningWorkers);
    return FALSE;
}

}

BOOL SageLedgerLoader::SubmitQuery(HWND hNotifyWnd, int nGeneration, const SageLedgerFilter& filter, const SageLedgerSort& sort) {
    SageLedgerQueryTask* pTask = new SageLedgerQueryTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->nGeneration = nGeneration;
    pTask->filter = filter;
    pTask->sort = sort;
    if (StartWorker(RunLedgerQueryWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SageLedgerLoader::SubmitPage(HWND hNotifyWnd, int nGeneration, int nPage, const std::vector<__int64>& arrIds) {
    SageLedgerPageTask* pTask = new SageLedgerPageTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->nGeneration = nGeneration;
    pTask->nPage = nPage;
    pTask->arrIds = arrIds;
    if (StartWorker(RunLedgerPageWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SageLedgerLoader::SubmitOptions(HWND hNotifyWnd, const CString& strCompany) {
    SageLedgerOptionsTask* pTask = new SageLedgerOptionsTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->strCompany = strCompany;
    if (StartWorker(RunLedgerOptionsWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

void SageLedgerLoader::WaitForIdle() {
    ULONGLONG nStart = ::GetTickCount64();
    while (::InterlockedCompareExchange(&g_nRunningWorkers, 0, 0) > 0) {
        if (::GetTickCount64() - nStart > SAGE_LEDGER_WORKER_WAIT_MS)
            return;
        ::Sleep(SAGE_LEDGER_WORKER_POLL_MS);
    }
}
