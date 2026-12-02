#include "pch.h"
#include "app/ui/customer/SageCustomerLoader.h"
#include "app/core/customer/SageCustomerAccess.h"
#include "app/core/customer/SageCustomerSettings.h"
#include "SageDefine.h"

namespace {

volatile LONG g_nRunningCustomerWorkers = 0;

struct SageCustomerLoadTask
{
    HWND hNotifyWnd;
};

struct SageCustomerNamesTask
{
    HWND hNotifyWnd;
    std::vector<SageCompanyNameDto> arrCompanies;
};

struct SageCustomerRulesTask
{
    HWND hNotifyWnd;
    std::vector<SageCustomerRuleDto> arrCustomers;
};

template <typename TResult>
void PostCustomerResult(HWND hWnd, UINT nMessage, TResult* pResult) {
    if (!::IsWindow(hWnd) || !::PostMessage(hWnd, nMessage, 0, reinterpret_cast<LPARAM>(pResult)))
        delete pResult;
}

BOOL StartCustomerWorker(AFX_THREADPROC pfnWorker, LPVOID pTask) {
    ::InterlockedIncrement(&g_nRunningCustomerWorkers);
    if (AfxBeginThread(pfnWorker, pTask, THREAD_PRIORITY_NORMAL, 0, 0, NULL) != NULL)
        return TRUE;
    ::InterlockedDecrement(&g_nRunningCustomerWorkers);
    return FALSE;
}

UINT RunCustomerLoadWorker(LPVOID pParam) {
    SageCustomerLoadTask* pTask = static_cast<SageCustomerLoadTask*>(pParam);
    SageCustomerLoadResult* pResult = new SageCustomerLoadResult();
    ISageCustomerStore* pStore = SageCustomerAccess::FindStore();
    if (pStore == NULL)
        pResult->strError = SAGE_UI_CUSTOMER_STORE_MISSING;
    else
        pResult->bSuccess = pStore->LoadCompanyNames(pResult->arrCompanies, pResult->strError)
            && pStore->LoadCustomerRules(pResult->arrCustomers, pResult->strError);
    SageCustomerSettings::SortCompanies(pResult->arrCompanies);
    SageCustomerSettings::SortCustomers(pResult->arrCustomers);
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    ::InterlockedDecrement(&g_nRunningCustomerWorkers);
    PostCustomerResult(hNotifyWnd, WM_SAGE_CUSTOMER_LOADED, pResult);
    return 0;
}

UINT RunCustomerNamesWorker(LPVOID pParam) {
    SageCustomerNamesTask* pTask = static_cast<SageCustomerNamesTask*>(pParam);
    SageCustomerSaveResult* pResult = new SageCustomerSaveResult();
    ISageCustomerStore* pStore = SageCustomerAccess::FindStore();
    if (pStore == NULL) {
        pResult->strError = SAGE_UI_CUSTOMER_STORE_MISSING;
    }
    else {
        pResult->bSuccess = pStore->SaveCompanyNames(pTask->arrCompanies, pResult->strError);
        pResult->nSavedCount = static_cast<int>(pTask->arrCompanies.size());
    }
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    ::InterlockedDecrement(&g_nRunningCustomerWorkers);
    PostCustomerResult(hNotifyWnd, WM_SAGE_CUSTOMER_NAMES_SAVED, pResult);
    return 0;
}

UINT RunCustomerRulesWorker(LPVOID pParam) {
    SageCustomerRulesTask* pTask = static_cast<SageCustomerRulesTask*>(pParam);
    SageCustomerSaveResult* pResult = new SageCustomerSaveResult();
    ISageCustomerStore* pStore = SageCustomerAccess::FindStore();
    if (pStore == NULL) {
        pResult->strError = SAGE_UI_CUSTOMER_STORE_MISSING;
    }
    else {
        pResult->bSuccess = pStore->SaveCustomerRules(pTask->arrCustomers, pResult->strError);
        pResult->nSavedCount = static_cast<int>(pTask->arrCustomers.size());
    }
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    ::InterlockedDecrement(&g_nRunningCustomerWorkers);
    PostCustomerResult(hNotifyWnd, WM_SAGE_CUSTOMER_RULES_SAVED, pResult);
    return 0;
}

}

BOOL SageCustomerLoader::SubmitLoad(HWND hNotifyWnd) {
    SageCustomerLoadTask* pTask = new SageCustomerLoadTask();
    pTask->hNotifyWnd = hNotifyWnd;
    if (StartCustomerWorker(RunCustomerLoadWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SageCustomerLoader::SubmitSaveNames(HWND hNotifyWnd, const std::vector<SageCompanyNameDto>& arrCompanies) {
    SageCustomerNamesTask* pTask = new SageCustomerNamesTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->arrCompanies = arrCompanies;
    if (StartCustomerWorker(RunCustomerNamesWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SageCustomerLoader::SubmitSaveRules(HWND hNotifyWnd, const std::vector<SageCustomerRuleDto>& arrCustomers) {
    SageCustomerRulesTask* pTask = new SageCustomerRulesTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->arrCustomers = arrCustomers;
    if (StartCustomerWorker(RunCustomerRulesWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SageCustomerLoader::IsBusy() const {
    return (::InterlockedCompareExchange(&g_nRunningCustomerWorkers, 0, 0) > 0) ? TRUE : FALSE;
}

void SageCustomerLoader::WaitForIdle() {
    ULONGLONG nStart = ::GetTickCount64();
    while (IsBusy()) {
        if (::GetTickCount64() - nStart > SAGE_LEDGER_WORKER_WAIT_MS)
            return;
        ::Sleep(SAGE_LEDGER_WORKER_POLL_MS);
    }
}
