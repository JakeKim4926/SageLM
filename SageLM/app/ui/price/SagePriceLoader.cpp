#include "pch.h"
#include "app/ui/price/SagePriceLoader.h"
#include "app/core/price/SagePriceAccess.h"
#include "SageDefine.h"

namespace {

volatile LONG g_nRunningPriceWorkers = 0;

struct SagePriceLoadTask
{
    HWND hNotifyWnd;
};

template <typename TResult>
void PostPriceResult(HWND hWnd, UINT nMessage, TResult* pResult) {
    if (!::IsWindow(hWnd) || !::PostMessage(hWnd, nMessage, 0, reinterpret_cast<LPARAM>(pResult)))
        delete pResult;
}

BOOL StartPriceWorker(AFX_THREADPROC pfnWorker, LPVOID pTask) {
    ::InterlockedIncrement(&g_nRunningPriceWorkers);
    if (AfxBeginThread(pfnWorker, pTask, THREAD_PRIORITY_NORMAL, 0, 0, NULL) != NULL)
        return TRUE;
    ::InterlockedDecrement(&g_nRunningPriceWorkers);
    return FALSE;
}

UINT RunPriceLoadWorker(LPVOID pParam) {
    SagePriceLoadTask* pTask = static_cast<SagePriceLoadTask*>(pParam);
    SagePriceLoadResult* pResult = new SagePriceLoadResult();
    ISagePriceStore* pStore = SagePriceAccess::FindStore();
    if (pStore == NULL)
        pResult->strError = SAGE_UI_PRICE_STORE_MISSING;
    else
        pResult->bSuccess = pStore->LoadPriceItems(pResult->arrItems, pResult->strError);
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    ::InterlockedDecrement(&g_nRunningPriceWorkers);
    PostPriceResult(hNotifyWnd, WM_SAGE_PRICE_LOADED, pResult);
    return 0;
}

}

BOOL SagePriceLoader::SubmitLoad(HWND hNotifyWnd) {
    SagePriceLoadTask* pTask = new SagePriceLoadTask();
    pTask->hNotifyWnd = hNotifyWnd;
    if (StartPriceWorker(RunPriceLoadWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SagePriceLoader::IsBusy() const {
    return (::InterlockedCompareExchange(&g_nRunningPriceWorkers, 0, 0) > 0) ? TRUE : FALSE;
}

void SagePriceLoader::WaitForIdle() {
    ULONGLONG nStart = ::GetTickCount64();
    while (IsBusy()) {
        if (::GetTickCount64() - nStart > SAGE_LEDGER_WORKER_WAIT_MS)
            return;
        ::Sleep(SAGE_LEDGER_WORKER_POLL_MS);
    }
}
