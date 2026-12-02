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

struct SagePrepaymentCandidatesTask
{
    HWND hNotifyWnd;
};

struct SagePrepaymentSaveTask
{
    SagePrepaymentSaveTask() {
        hNotifyWnd = NULL;
        nAction = SAGE_PREPAYMENT_SAVE_DEPOSIT;
        nDeleteId = 0;
    }

    HWND hNotifyWnd;
    SagePrepaymentSaveAction nAction;
    SagePrepaymentDepositSaveDto deposit;
    SagePrepaymentSettleSaveDto settle;
    __int64 nDeleteId;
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

UINT RunPrepaymentCandidatesWorker(LPVOID pParam) {
    SagePrepaymentCandidatesTask* pTask = static_cast<SagePrepaymentCandidatesTask*>(pParam);
    SagePrepaymentCandidatesResult* pResult = new SagePrepaymentCandidatesResult();
    ISagePrepaymentStore* pStore = SagePrepaymentAccess::FindStore();
    if (pStore == NULL)
        pResult->strError = SAGE_UI_PREPAYMENT_STORE_MISSING;
    else
        pResult->bSuccess = pStore->LoadOrderCandidates(pResult->arrCandidates, pResult->strError);
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    ::InterlockedDecrement(&g_nRunningPrepaymentWorkers);
    PostPrepaymentResult(hNotifyWnd, WM_SAGE_PREPAYMENT_CANDIDATES_LOADED, pResult);
    return 0;
}

void RunPrepaymentSave(ISagePrepaymentStore* pStore, const SagePrepaymentSaveTask& task, SagePrepaymentSaveResult& result) {
    if (task.nAction == SAGE_PREPAYMENT_SAVE_DEPOSIT) {
        result.strCompany = task.deposit.strCompany;
        result.strProfessor = task.deposit.strProfessor;
        result.bSuccess = pStore->SaveDeposit(task.deposit, result.nSavedId, result.strError);
    }
    else if (task.nAction == SAGE_PREPAYMENT_SAVE_SETTLE) {
        result.strCompany = task.settle.strCompany;
        result.strProfessor = task.settle.strProfessor;
        result.bSuccess = pStore->SaveSettle(task.settle, result.nSavedId, result.strError);
    }
    else {
        result.bSuccess = pStore->DeleteEntry(task.nDeleteId, result.strError);
    }
}

UINT RunPrepaymentSaveWorker(LPVOID pParam) {
    SagePrepaymentSaveTask* pTask = static_cast<SagePrepaymentSaveTask*>(pParam);
    SagePrepaymentSaveResult* pResult = new SagePrepaymentSaveResult();
    pResult->nAction = pTask->nAction;
    ISagePrepaymentStore* pStore = SagePrepaymentAccess::FindStore();
    if (pStore == NULL)
        pResult->strError = SAGE_UI_PREPAYMENT_STORE_MISSING;
    else
        RunPrepaymentSave(pStore, *pTask, *pResult);
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    ::InterlockedDecrement(&g_nRunningPrepaymentWorkers);
    PostPrepaymentResult(hNotifyWnd, WM_SAGE_PREPAYMENT_SAVED, pResult);
    return 0;
}

BOOL SubmitPrepaymentSaveTask(SagePrepaymentSaveTask* pTask) {
    if (StartPrepaymentWorker(RunPrepaymentSaveWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

}

BOOL SagePrepaymentLoader::SubmitLoadCandidates(HWND hNotifyWnd) {
    SagePrepaymentCandidatesTask* pTask = new SagePrepaymentCandidatesTask();
    pTask->hNotifyWnd = hNotifyWnd;
    if (StartPrepaymentWorker(RunPrepaymentCandidatesWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SagePrepaymentLoader::SubmitSaveDeposit(HWND hNotifyWnd, const SagePrepaymentDepositSaveDto& deposit) {
    SagePrepaymentSaveTask* pTask = new SagePrepaymentSaveTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->nAction = SAGE_PREPAYMENT_SAVE_DEPOSIT;
    pTask->deposit = deposit;
    return SubmitPrepaymentSaveTask(pTask);
}

BOOL SagePrepaymentLoader::SubmitSaveSettle(HWND hNotifyWnd, const SagePrepaymentSettleSaveDto& settle) {
    SagePrepaymentSaveTask* pTask = new SagePrepaymentSaveTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->nAction = SAGE_PREPAYMENT_SAVE_SETTLE;
    pTask->settle = settle;
    return SubmitPrepaymentSaveTask(pTask);
}

BOOL SagePrepaymentLoader::SubmitDelete(HWND hNotifyWnd, __int64 nId) {
    SagePrepaymentSaveTask* pTask = new SagePrepaymentSaveTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->nAction = SAGE_PREPAYMENT_SAVE_DELETE;
    pTask->nDeleteId = nId;
    return SubmitPrepaymentSaveTask(pTask);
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
