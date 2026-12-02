#include "pch.h"
#include "app/ui/prepayment/SagePrepaymentLoader.h"
#include "app/ui/prepayment/SagePrepaymentViewDefine.h"
#include "app/core/prepayment/SagePrepaymentAccess.h"
#include "app/core/prepayment/SagePrepaymentLedger.h"

namespace {

volatile LONG g_nRunningPrepaymentWorkers = 0;

struct SagePrepaymentBalancesTask
{
    HWND hNotifyWnd;
};

struct SagePrepaymentDetailTask
{
    HWND hNotifyWnd;
    CString strCompany;
    CString strProfessor;
};

template <typename TResult>
void PostPrepaymentResult(HWND hWnd, UINT nMessage, TResult* pResult) {
    if (!::IsWindow(hWnd) || !::PostMessage(hWnd, nMessage, 0, reinterpret_cast<LPARAM>(pResult)))
        delete pResult;
}

BOOL StartPrepaymentWorker(AFX_THREADPROC pfnWorker, LPVOID pTask) {
    ::InterlockedIncrement(&g_nRunningPrepaymentWorkers);
    if (AfxBeginThread(pfnWorker, pTask, THREAD_PRIORITY_NORMAL, 0, 0, NULL) != NULL)
        return TRUE;
    ::InterlockedDecrement(&g_nRunningPrepaymentWorkers);
    return FALSE;
}

UINT RunPrepaymentBalancesWorker(LPVOID pParam) {
    SagePrepaymentBalancesTask* pTask = static_cast<SagePrepaymentBalancesTask*>(pParam);
    SagePrepaymentBalancesResult* pResult = new SagePrepaymentBalancesResult();
    ISagePrepaymentStore* pStore = SagePrepaymentAccess::FindStore();
    if (pStore == NULL)
        pResult->strError = SAGE_UI_PREPAYMENT_STORE_MISSING;
    else
        pResult->bSuccess = pStore->LoadBalances(pResult->arrBalances, pResult->strError);
    SagePrepaymentLedger::SortBalances(pResult->arrBalances);
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    ::InterlockedDecrement(&g_nRunningPrepaymentWorkers);
    PostPrepaymentResult(hNotifyWnd, WM_SAGE_PREPAYMENT_BALANCES_LOADED, pResult);
    return 0;
}

UINT RunPrepaymentDetailWorker(LPVOID pParam) {
    SagePrepaymentDetailTask* pTask = static_cast<SagePrepaymentDetailTask*>(pParam);
    SagePrepaymentDetailResult* pResult = new SagePrepaymentDetailResult();
    pResult->strCompany = pTask->strCompany;
    pResult->strProfessor = pTask->strProfessor;
    ISagePrepaymentStore* pStore = SagePrepaymentAccess::FindStore();
    if (pStore == NULL)
        pResult->strError = SAGE_UI_PREPAYMENT_STORE_MISSING;
    else
        pResult->bSuccess = pStore->LoadDetail(pTask->strCompany, pTask->strProfessor, pResult->detail, pResult->strError);
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    ::InterlockedDecrement(&g_nRunningPrepaymentWorkers);
    PostPrepaymentResult(hNotifyWnd, WM_SAGE_PREPAYMENT_DETAIL_LOADED, pResult);
    return 0;
}

}

BOOL SagePrepaymentLoader::SubmitLoadBalances(HWND hNotifyWnd) {
    SagePrepaymentBalancesTask* pTask = new SagePrepaymentBalancesTask();
    pTask->hNotifyWnd = hNotifyWnd;
    if (StartPrepaymentWorker(RunPrepaymentBalancesWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SagePrepaymentLoader::SubmitLoadDetail(HWND hNotifyWnd, const CString& strCompany, const CString& strProfessor) {
    SagePrepaymentDetailTask* pTask = new SagePrepaymentDetailTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->strCompany = strCompany;
    pTask->strProfessor = strProfessor;
    if (StartPrepaymentWorker(RunPrepaymentDetailWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SagePrepaymentLoader::IsBusy() const {
    return (::InterlockedCompareExchange(&g_nRunningPrepaymentWorkers, 0, 0) > 0) ? TRUE : FALSE;
}

void SagePrepaymentLoader::WaitForIdle() {
    ULONGLONG nStart = ::GetTickCount64();
    while (IsBusy()) {
        if (::GetTickCount64() - nStart > SAGE_LEDGER_WORKER_WAIT_MS)
            return;
        ::Sleep(SAGE_LEDGER_WORKER_POLL_MS);
    }
}
