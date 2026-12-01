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

struct SagePriceSaveTask
{
    HWND hNotifyWnd;
    SagePriceItemDto item;
};

struct SagePriceDeleteTask
{
    HWND hNotifyWnd;
    std::vector<__int64> arrIds;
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

UINT RunPriceSaveWorker(LPVOID pParam) {
    SagePriceSaveTask* pTask = static_cast<SagePriceSaveTask*>(pParam);
    SagePriceSaveResult* pResult = new SagePriceSaveResult();
    ISagePriceStore* pStore = SagePriceAccess::FindStore();
    if (pStore == NULL)
        pResult->strError = SAGE_UI_PRICE_STORE_MISSING;
    else
        pResult->bSuccess = pStore->SavePriceItem(pTask->item, pResult->nSavedId, pResult->strError);
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    ::InterlockedDecrement(&g_nRunningPriceWorkers);
    PostPriceResult(hNotifyWnd, WM_SAGE_PRICE_SAVED, pResult);
    return 0;
}

UINT RunPriceDeleteWorker(LPVOID pParam) {
    SagePriceDeleteTask* pTask = static_cast<SagePriceDeleteTask*>(pParam);
    SagePriceDeleteResult* pResult = new SagePriceDeleteResult();
    ISagePriceStore* pStore = SagePriceAccess::FindStore();
    if (pStore == NULL) {
        pResult->strError = SAGE_UI_PRICE_STORE_MISSING;
    }
    else {
        pResult->bSuccess = pStore->DeletePriceItems(pTask->arrIds, pResult->strError);
        pResult->nDeletedCount = pResult->bSuccess ? static_cast<int>(pTask->arrIds.size()) : 0;
    }
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    ::InterlockedDecrement(&g_nRunningPriceWorkers);
    PostPriceResult(hNotifyWnd, WM_SAGE_PRICE_DELETED, pResult);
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

BOOL SagePriceLoader::SubmitSave(HWND hNotifyWnd, const SagePriceItemDto& item) {
    SagePriceSaveTask* pTask = new SagePriceSaveTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->item = item;
    if (StartPriceWorker(RunPriceSaveWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SagePriceLoader::SubmitDelete(HWND hNotifyWnd, const std::vector<__int64>& arrIds) {
    SagePriceDeleteTask* pTask = new SagePriceDeleteTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->arrIds = arrIds;
    if (StartPriceWorker(RunPriceDeleteWorker, pTask))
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
