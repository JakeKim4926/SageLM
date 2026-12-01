#include "pch.h"
#include "app/ui/order/SageOrderLoader.h"
#include "app/core/order/SageOrderAccess.h"
#include "app/core/order/SageOrderNumber.h"
#include "app/core/ledger/SageLedgerAccess.h"
#include "SageDefine.h"

namespace {

volatile LONG g_nRunningOrderWorkers = 0;

struct SageOrderPrepareTask
{
    HWND hNotifyWnd;
    CString strDateCode;
    BOOL bWithOptions;
};

struct SageOrderSaveTask
{
    HWND hNotifyWnd;
    std::vector<SageLedgerRecord> arrRecords;
};

template <typename TResult>
void PostOrderResult(HWND hWnd, UINT nMessage, TResult* pResult) {
    if (!::IsWindow(hWnd) || !::PostMessage(hWnd, nMessage, 0, reinterpret_cast<LPARAM>(pResult)))
        delete pResult;
}

BOOL StartOrderWorker(AFX_THREADPROC pfnWorker, LPVOID pTask) {
    ::InterlockedIncrement(&g_nRunningOrderWorkers);
    if (AfxBeginThread(pfnWorker, pTask, THREAD_PRIORITY_NORMAL, 0, 0, NULL) != NULL)
        return TRUE;
    ::InterlockedDecrement(&g_nRunningOrderWorkers);
    return FALSE;
}

UINT RunOrderPrepareWorker(LPVOID pParam) {
    SageOrderPrepareTask* pTask = static_cast<SageOrderPrepareTask*>(pParam);
    SageOrderPrepareResult* pResult = new SageOrderPrepareResult();
    pResult->strDateCode = pTask->strDateCode;
    pResult->bWithOptions = pTask->bWithOptions;
    ISageOrderStore* pOrderStore = SageOrderAccess::FindStore();
    ISageLedgerStore* pLedgerStore = SageLedgerAccess::FindStore();
    if (pOrderStore == NULL || pLedgerStore == NULL) {
        pResult->strError = SAGE_UI_ORDER_STORE_MISSING;
    }
    else {
        pResult->bSuccess = pOrderStore->LoadOrderNumbers(SageOrderNumber::BuildNumberHead(pTask->strDateCode),
                                                          pResult->arrOrderNos, pResult->strError);
        if (pResult->bSuccess && pTask->bWithOptions)
            pResult->bSuccess = pLedgerStore->LoadEditOptions(pResult->options, pResult->strError);
        if (pResult->bSuccess && pTask->bWithOptions)
            pResult->bSuccess = pOrderStore->LoadPriceItems(pResult->arrPriceItems, pResult->strError);
    }
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    PostOrderResult(hNotifyWnd, WM_SAGE_ORDER_PREPARED, pResult);
    ::InterlockedDecrement(&g_nRunningOrderWorkers);
    return 0;
}

UINT RunOrderSaveWorker(LPVOID pParam) {
    SageOrderSaveTask* pTask = static_cast<SageOrderSaveTask*>(pParam);
    SageOrderSaveResult* pResult = new SageOrderSaveResult();
    ISageOrderStore* pStore = SageOrderAccess::FindStore();
    if (pStore == NULL) {
        pResult->strError = SAGE_UI_ORDER_STORE_MISSING;
    }
    else {
        std::vector<CString> arrOrderNos;
        for (const SageLedgerRecord& record : pTask->arrRecords)
            arrOrderNos.push_back(record.arrFields[SAGE_LEDGER_VIEW_COL_ORDER_NO].strText);
        if (pStore->FindExistingOrderNumbers(arrOrderNos, pResult->arrExistingNos, pResult->strError)
            && pResult->arrExistingNos.empty()
            && pStore->SaveOrderRecords(pTask->arrRecords, pResult->strError)) {
            pResult->bSuccess = TRUE;
            pResult->nSavedCount = static_cast<int>(pTask->arrRecords.size());
        }
    }
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    PostOrderResult(hNotifyWnd, WM_SAGE_ORDER_SAVED, pResult);
    ::InterlockedDecrement(&g_nRunningOrderWorkers);
    return 0;
}

}

BOOL SageOrderLoader::SubmitPrepare(HWND hNotifyWnd, const CString& strDateCode, BOOL bWithOptions) {
    SageOrderPrepareTask* pTask = new SageOrderPrepareTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->strDateCode = strDateCode;
    pTask->bWithOptions = bWithOptions;
    if (StartOrderWorker(RunOrderPrepareWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SageOrderLoader::SubmitSave(HWND hNotifyWnd, const std::vector<SageLedgerRecord>& arrRecords) {
    SageOrderSaveTask* pTask = new SageOrderSaveTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->arrRecords = arrRecords;
    if (StartOrderWorker(RunOrderSaveWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SageOrderLoader::IsBusy() const {
    return (::InterlockedCompareExchange(&g_nRunningOrderWorkers, 0, 0) > 0) ? TRUE : FALSE;
}

void SageOrderLoader::WaitForIdle() {
    ULONGLONG nStart = ::GetTickCount64();
    while (IsBusy()) {
        if (::GetTickCount64() - nStart > SAGE_LEDGER_WORKER_WAIT_MS)
            return;
        ::Sleep(SAGE_LEDGER_WORKER_POLL_MS);
    }
}
