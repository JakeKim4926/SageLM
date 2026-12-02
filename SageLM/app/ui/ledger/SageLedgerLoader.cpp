#include "pch.h"
#include "app/ui/ledger/SageLedgerLoader.h"
#include "app/core/ledger/SageLedgerAccess.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "app/core/ledger/SageLedgerStatusUpdate.h"
#include "app/core/order/SageOrderAccess.h"
#include "app/core/order/SageOrderNumberAssigner.h"
#include "app/core/export/SageExportAccess.h"
#include "app/core/export/SageLedgerExport.h"
#include "app/core/import/SageImportDefine.h"
#include "app/ui/drawing/SageUiResources.h"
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

struct SageLedgerRowTask
{
    HWND hNotifyWnd;
    __int64 nId;
    SageLedgerRecord record;
};

BOOL IsStoredRecord(const SageLedgerRecord& record) {
    return (record.nStatus == SAGE_ORDER_STATUS_QUOTE || record.nStatus == SAGE_ORDER_STATUS_CONFIRMED) ? TRUE : FALSE;
}

template <typename TResult>
void PostLedgerResult(HWND hWnd, UINT nMessage, TResult* pResult) {
    if (!::IsWindow(hWnd) || !::PostMessage(hWnd, nMessage, 0, reinterpret_cast<LPARAM>(pResult)))
        delete pResult;
}

UINT RunLedgerRowLoadWorker(LPVOID pParam) {
    SageLedgerRowTask* pTask = static_cast<SageLedgerRowTask*>(pParam);
    SageLedgerRowLoadResult* pResult = new SageLedgerRowLoadResult();
    pResult->nRequestedId = pTask->nId;
    ISageLedgerStore* pStore = SageLedgerAccess::FindStore();
    if (pStore == NULL) {
        pResult->strError = SAGE_UI_LEDGER_STORE_MISSING;
    }
    else {
        pResult->bSuccess = pStore->LoadEditOptions(pResult->options, pResult->strError);
        if (pResult->bSuccess && pTask->nId != 0) {
            std::vector<__int64> arrIds(1, pTask->nId);
            std::vector<SageLedgerRecord> arrRecords;
            pResult->bSuccess = pStore->LoadRecords(arrIds, arrRecords, pResult->strError);
            if (pResult->bSuccess && !arrRecords.empty() && IsStoredRecord(arrRecords[0])) {
                pResult->record = arrRecords[0];
                pResult->bFound = TRUE;
            }
        }
    }
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    PostLedgerResult(hNotifyWnd, WM_SAGE_LEDGER_ROW_LOADED, pResult);
    ::InterlockedDecrement(&g_nRunningWorkers);
    return 0;
}

UINT RunLedgerRowSaveWorker(LPVOID pParam) {
    SageLedgerRowTask* pTask = static_cast<SageLedgerRowTask*>(pParam);
    SageLedgerRowSaveResult* pResult = new SageLedgerRowSaveResult();
    ISageLedgerStore* pStore = SageLedgerAccess::FindStore();
    if (pStore == NULL)
        pResult->strError = SAGE_UI_LEDGER_STORE_MISSING;
    else
        pResult->bSuccess = pStore->SaveRecord(pTask->record, pResult->nSavedId, pResult->strError);
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    PostLedgerResult(hNotifyWnd, WM_SAGE_LEDGER_ROW_SAVED, pResult);
    ::InterlockedDecrement(&g_nRunningWorkers);
    return 0;
}

struct SageLedgerExportTask
{
    HWND hNotifyWnd;
    std::vector<__int64> arrIds;
    CString strOutputPath;
};

UINT RunLedgerExportWorker(LPVOID pParam) {
    SageLedgerExportTask* pTask = static_cast<SageLedgerExportTask*>(pParam);
    SageLedgerExportResult* pResult = new SageLedgerExportResult();
    ULONGLONG nStart = ::GetTickCount64();
    ISageLedgerStore* pStore = SageLedgerAccess::FindStore();
    ISageTableWriter* pWriter = SageExportAccess::FindWriter();
    if (pStore == NULL)
        pResult->strError = SAGE_UI_LEDGER_STORE_MISSING;
    else if (pWriter == NULL)
        pResult->strError = SAGE_UI_LEDGER_EXPORT_WRITER_MISSING;
    else
        pResult->bSuccess = SageLedgerExport::Export(*pStore, *pWriter, pTask->arrIds, pTask->strOutputPath,
                                                     pResult->nExportedRows, pResult->strError);
    pResult->dwElapsedMs = static_cast<DWORD>(::GetTickCount64() - nStart);
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    PostLedgerResult(hNotifyWnd, WM_SAGE_LEDGER_EXPORT_DONE, pResult);
    ::InterlockedDecrement(&g_nRunningWorkers);
    return 0;
}

struct SageLedgerUpdateTask
{
    HWND hNotifyWnd;
    SageLedgerUpdateKind nKind;
    std::vector<__int64> arrIds;
};

UINT RunLedgerUpdateWorker(LPVOID pParam) {
    SageLedgerUpdateTask* pTask = static_cast<SageLedgerUpdateTask*>(pParam);
    SageLedgerUpdateResult* pResult = new SageLedgerUpdateResult();
    pResult->nKind = pTask->nKind;
    pResult->arrIds = pTask->arrIds;
    ISageLedgerStore* pStore = SageLedgerAccess::FindStore();
    ISageOrderStore* pOrderStore = SageOrderAccess::FindStore();
    if (pStore == NULL || pOrderStore == NULL)
        pResult->strError = SAGE_UI_LEDGER_STORE_MISSING;
    else if (pTask->nKind == SAGE_LEDGER_UPDATE_CONFIRM)
        pResult->bSuccess = SageOrderNumberAssigner::Confirm(*pOrderStore, pTask->arrIds, pResult->confirmOutcome, pResult->strError);
    else
        pResult->bSuccess = SageLedgerStatusUpdate::Apply(*pStore, pTask->nKind, pTask->arrIds, pResult->strError);
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    if (!::IsWindow(hNotifyWnd) || !::PostMessage(hNotifyWnd, WM_SAGE_LEDGER_UPDATE_DONE, 0, reinterpret_cast<LPARAM>(pResult)))
        delete pResult;
    ::InterlockedDecrement(&g_nRunningWorkers);
    return 0;
}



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

void WarmListGlyphs(const std::vector<SageLedgerRecord>& arrRecords) {
    HDC hdc = ::CreateCompatibleDC(NULL);
    if (hdc == NULL)
        return;
    HBITMAP hBitmap = ::CreateCompatibleBitmap(hdc, SAGE_LEDGER_WARM_SURFACE_WIDTH, SAGE_LEDGER_WARM_SURFACE_HEIGHT);
    HGDIOBJ hOldBitmap = ::SelectObject(hdc, hBitmap);
    HGDIOBJ hOldFont = ::SelectObject(hdc, SageUiResources::GetFont(SAGE_FONT_LIST)->GetSafeHandle());
    RECT rect = { 0, 0, SAGE_LEDGER_WARM_SURFACE_WIDTH, SAGE_LEDGER_WARM_SURFACE_HEIGHT };
    size_t nCount = (arrRecords.size() < static_cast<size_t>(SAGE_LEDGER_WARM_ROW_COUNT))
        ? arrRecords.size() : static_cast<size_t>(SAGE_LEDGER_WARM_ROW_COUNT);
    for (size_t i = 0; i < nCount; ++i) {
        for (int nColumn = 0; nColumn < SAGE_LEDGER_VIEW_COL_COUNT; ++nColumn) {
            CString strText = SageLedgerFormatter::FormatField(arrRecords[i], nColumn);
            if (!strText.IsEmpty())
                ::DrawTextW(hdc, strText, strText.GetLength(), &rect, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        }
    }
    ::SelectObject(hdc, hOldFont);
    ::SelectObject(hdc, hOldBitmap);
    ::DeleteObject(hBitmap);
    ::DeleteDC(hdc);
}

BOOL LoadFirstPage(ISageLedgerStore* pStore, SageLedgerQueryResult* pResult) {
    size_t nCount = (pResult->arrIds.size() < static_cast<size_t>(SAGE_LEDGER_PAGE_SIZE))
        ? pResult->arrIds.size() : static_cast<size_t>(SAGE_LEDGER_PAGE_SIZE);
    std::vector<__int64> arrFirstIds(pResult->arrIds.begin(), pResult->arrIds.begin() + nCount);
    if (!pStore->LoadRecords(arrFirstIds, pResult->arrFirstPage, pResult->strError))
        return FALSE;
    WarmListGlyphs(pResult->arrFirstPage);
    return TRUE;
}

UINT RunLedgerQueryWorker(LPVOID pParam) {
    SageLedgerQueryTask* pTask = static_cast<SageLedgerQueryTask*>(pParam);
    SageLedgerQueryResult* pResult = new SageLedgerQueryResult();
    pResult->nGeneration = pTask->nGeneration;
    ULONGLONG nStart = ::GetTickCount64();

    ISageLedgerStore* pStore = SageLedgerAccess::FindStore();
    if (pStore == NULL)
        pResult->strError = SAGE_UI_LEDGER_STORE_MISSING;
    else if (pStore->QueryIds(pTask->filter, pTask->sort, pResult->arrIds, pResult->strError)
             && pStore->QuerySummary(pTask->filter, pResult->summary, pResult->strError))
        pResult->bSuccess = LoadFirstPage(pStore, pResult);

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

BOOL SageLedgerLoader::SubmitUpdate(HWND hNotifyWnd, SageLedgerUpdateKind nKind, const std::vector<__int64>& arrIds) {
    SageLedgerUpdateTask* pTask = new SageLedgerUpdateTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->nKind = nKind;
    pTask->arrIds = arrIds;
    if (StartWorker(RunLedgerUpdateWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SageLedgerLoader::SubmitRowLoad(HWND hNotifyWnd, __int64 nId) {
    SageLedgerRowTask* pTask = new SageLedgerRowTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->nId = nId;
    if (StartWorker(RunLedgerRowLoadWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SageLedgerLoader::SubmitRowSave(HWND hNotifyWnd, const SageLedgerRecord& record) {
    SageLedgerRowTask* pTask = new SageLedgerRowTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->nId = record.nId;
    pTask->record = record;
    if (StartWorker(RunLedgerRowSaveWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SageLedgerLoader::SubmitExport(HWND hNotifyWnd, const std::vector<__int64>& arrIds, const CString& strOutputPath) {
    SageLedgerExportTask* pTask = new SageLedgerExportTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->arrIds = arrIds;
    pTask->strOutputPath = strOutputPath;
    if (StartWorker(RunLedgerExportWorker, pTask))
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
