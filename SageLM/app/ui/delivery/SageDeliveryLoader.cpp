#include "pch.h"
#include "app/ui/delivery/SageDeliveryLoader.h"
#include "app/core/delivery/SageDeliveryAccess.h"
#include "app/core/delivery/SageDeliveryService.h"
#include "SageDefine.h"

namespace {

volatile LONG g_nRunningDeliveryWorkers = 0;

struct SageDeliveryPrepareTask
{
    HWND hNotifyWnd;
    std::vector<__int64> arrOrderItemIds;
    CString strToday;
};

struct SageDeliveryIssueTask
{
    HWND hNotifyWnd;
    SageDeliveryIssueRequestDto request;
};

template <typename TResult>
void PostDeliveryResult(HWND hWnd, UINT nMessage, TResult* pResult) {
    if (!::IsWindow(hWnd) || !::PostMessage(hWnd, nMessage, 0, reinterpret_cast<LPARAM>(pResult)))
        delete pResult;
}

BOOL StartDeliveryWorker(AFX_THREADPROC pfnWorker, LPVOID pTask) {
    ::InterlockedIncrement(&g_nRunningDeliveryWorkers);
    if (AfxBeginThread(pfnWorker, pTask, THREAD_PRIORITY_NORMAL, 0, 0, NULL) != NULL)
        return TRUE;
    ::InterlockedDecrement(&g_nRunningDeliveryWorkers);
    return FALSE;
}

UINT RunDeliveryPrepareWorker(LPVOID pParam) {
    SageDeliveryPrepareTask* pTask = static_cast<SageDeliveryPrepareTask*>(pParam);
    SageDeliveryPrepareResult* pResult = new SageDeliveryPrepareResult();
    ISageDeliveryStore* pStore = SageDeliveryAccess::FindStore();
    if (pStore == NULL)
        pResult->strError = SAGE_UI_DELIVERY_STORE_MISSING;
    else
        pResult->bSuccess = SageDeliveryService::Prepare(*pStore, pTask->arrOrderItemIds, pTask->strToday,
                                                         pResult->prepared, pResult->strError);
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    PostDeliveryResult(hNotifyWnd, WM_SAGE_DELIVERY_PREPARED, pResult);
    ::InterlockedDecrement(&g_nRunningDeliveryWorkers);
    return 0;
}

UINT RunDeliveryIssueWorker(LPVOID pParam) {
    SageDeliveryIssueTask* pTask = static_cast<SageDeliveryIssueTask*>(pParam);
    SageDeliveryIssueResult* pResult = new SageDeliveryIssueResult();
    pResult->strFolder = pTask->request.m_strFolder;
    ISageDeliveryStore* pStore = SageDeliveryAccess::FindStore();
    ISageDeliveryWriter* pWriter = SageDeliveryAccess::FindWriter();
    if (pStore == NULL || pWriter == NULL) {
        pResult->strError = SAGE_UI_DELIVERY_STORE_MISSING;
    }
    else {
        SageDeliveryService::Issue(*pStore, *pWriter, pTask->request, pResult->result);
        pResult->bSuccess = TRUE;
    }
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    PostDeliveryResult(hNotifyWnd, WM_SAGE_DELIVERY_ISSUED, pResult);
    ::InterlockedDecrement(&g_nRunningDeliveryWorkers);
    return 0;
}

}

BOOL SageDeliveryLoader::SubmitPrepare(HWND hNotifyWnd, const std::vector<__int64>& arrOrderItemIds,
                                       const CString& strToday) {
    SageDeliveryPrepareTask* pTask = new SageDeliveryPrepareTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->arrOrderItemIds = arrOrderItemIds;
    pTask->strToday = strToday;
    if (StartDeliveryWorker(RunDeliveryPrepareWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SageDeliveryLoader::SubmitIssue(HWND hNotifyWnd, const SageDeliveryIssueRequestDto& request) {
    SageDeliveryIssueTask* pTask = new SageDeliveryIssueTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->request = request;
    if (StartDeliveryWorker(RunDeliveryIssueWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SageDeliveryLoader::IsBusy() const {
    return (::InterlockedCompareExchange(&g_nRunningDeliveryWorkers, 0, 0) > 0) ? TRUE : FALSE;
}

void SageDeliveryLoader::WaitForIdle() {
    ULONGLONG nStart = ::GetTickCount64();
    while (IsBusy()) {
        if (::GetTickCount64() - nStart > SAGE_LEDGER_WORKER_WAIT_MS)
            return;
        ::Sleep(SAGE_LEDGER_WORKER_POLL_MS);
    }
}
