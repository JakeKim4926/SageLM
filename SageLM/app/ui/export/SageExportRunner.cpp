#include "pch.h"
#include "app/ui/export/SageExportRunner.h"
#include "app/core/export/SageExportAccess.h"
#include "SageDefine.h"

namespace {

volatile LONG g_nRunningExportWorkers = 0;

struct SageExportTask
{
    HWND hNotifyWnd;
    UINT nDoneMessage;
    SageExportTable table;
    CString strOutputPath;
};

UINT RunExportWorker(LPVOID pParam) {
    SageExportTask* pTask = static_cast<SageExportTask*>(pParam);
    SageExportRunResult* pResult = new SageExportRunResult();
    ULONGLONG nStart = ::GetTickCount64();
    ISageTableWriter* pWriter = SageExportAccess::FindWriter();
    if (pWriter == NULL)
        pResult->strError = SAGE_UI_EXPORT_WRITER_MISSING;
    else
        pResult->bSuccess = pWriter->WriteTable(pTask->table, pTask->strOutputPath, pResult->strError);
    if (pResult->bSuccess)
        pResult->nRowCount = static_cast<int>(pTask->table.arrRows.size());
    pResult->dwElapsedMs = static_cast<DWORD>(::GetTickCount64() - nStart);
    HWND hNotifyWnd = pTask->hNotifyWnd;
    UINT nDoneMessage = pTask->nDoneMessage;
    delete pTask;
    if (!::IsWindow(hNotifyWnd) || !::PostMessage(hNotifyWnd, nDoneMessage, 0, reinterpret_cast<LPARAM>(pResult)))
        delete pResult;
    ::InterlockedDecrement(&g_nRunningExportWorkers);
    return 0;
}

}

BOOL SageExportRunner::SubmitWrite(HWND hNotifyWnd, UINT nDoneMessage, const SageExportTable& table,
                                   const CString& strOutputPath) {
    SageExportTask* pTask = new SageExportTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->nDoneMessage = nDoneMessage;
    pTask->table = table;
    pTask->strOutputPath = strOutputPath;
    ::InterlockedIncrement(&g_nRunningExportWorkers);
    if (AfxBeginThread(RunExportWorker, pTask, THREAD_PRIORITY_NORMAL, 0, 0, NULL) != NULL)
        return TRUE;
    ::InterlockedDecrement(&g_nRunningExportWorkers);
    delete pTask;
    return FALSE;
}

BOOL SageExportRunner::IsBusy() const {
    return (::InterlockedCompareExchange(&g_nRunningExportWorkers, 0, 0) > 0) ? TRUE : FALSE;
}

void SageExportRunner::WaitForIdle() {
    ULONGLONG nStart = ::GetTickCount64();
    while (IsBusy()) {
        if (::GetTickCount64() - nStart > SAGE_LEDGER_WORKER_WAIT_MS)
            return;
        ::Sleep(SAGE_LEDGER_WORKER_POLL_MS);
    }
}
