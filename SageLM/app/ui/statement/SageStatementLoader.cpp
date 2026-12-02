#include "pch.h"
#include "app/ui/statement/SageStatementLoader.h"
#include "app/ui/statement/SageStatementViewDefine.h"
#include "app/core/customer/SageCustomerAccess.h"
#include "app/core/customer/SageCustomerSettings.h"
#include "app/core/statement/SageStatementAccess.h"
#include "app/core/statement/SageStatementPublisher.h"

namespace {

volatile LONG g_nRunningStatementWorkers = 0;

struct SageStatementCustomersTask
{
    HWND hNotifyWnd;
};

struct SageStatementTargetsTask
{
    HWND hNotifyWnd;
    CString strCompany;
    CString strProfessor;
};

struct SageStatementPublishTask
{
    HWND hNotifyWnd;
    SageStatementPublishRequestDto request;
};

template <typename TResult>
void PostStatementResult(HWND hWnd, UINT nMessage, TResult* pResult) {
    if (!::IsWindow(hWnd) || !::PostMessage(hWnd, nMessage, 0, reinterpret_cast<LPARAM>(pResult)))
        delete pResult;
}

class SageStatementProgressPoster : public ISageStatementPublishListener
{
public:
    explicit SageStatementProgressPoster(HWND hNotifyWnd) : m_hNotifyWnd(hNotifyWnd) {}

    virtual void OnFileStarted(int nFileIndex, int nFileCount, const CString& strFileName) {
        SageStatementPublishProgress* pProgress = new SageStatementPublishProgress();
        pProgress->nFileIndex = nFileIndex;
        pProgress->nFileCount = nFileCount;
        pProgress->strFileName = strFileName;
        PostStatementResult(m_hNotifyWnd, WM_SAGE_STATEMENT_PUBLISH_PROGRESS, pProgress);
    }

private:
    HWND m_hNotifyWnd;
};

BOOL StartStatementWorker(AFX_THREADPROC pfnWorker, LPVOID pTask) {
    ::InterlockedIncrement(&g_nRunningStatementWorkers);
    if (AfxBeginThread(pfnWorker, pTask, THREAD_PRIORITY_NORMAL, 0, 0, NULL) != NULL)
        return TRUE;
    ::InterlockedDecrement(&g_nRunningStatementWorkers);
    return FALSE;
}

UINT RunStatementCustomersWorker(LPVOID pParam) {
    SageStatementCustomersTask* pTask = static_cast<SageStatementCustomersTask*>(pParam);
    SageStatementCustomersResult* pResult = new SageStatementCustomersResult();
    ISageCustomerStore* pStore = SageCustomerAccess::FindStore();
    if (pStore == NULL)
        pResult->strError = SAGE_UI_STATEMENT_STORE_MISSING;
    else
        pResult->bSuccess = pStore->LoadCustomerRules(pResult->arrCustomers, pResult->strError);
    SageCustomerSettings::SortCustomers(pResult->arrCustomers);
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    ::InterlockedDecrement(&g_nRunningStatementWorkers);
    PostStatementResult(hNotifyWnd, WM_SAGE_STATEMENT_CUSTOMERS_LOADED, pResult);
    return 0;
}

UINT RunStatementTargetsWorker(LPVOID pParam) {
    SageStatementTargetsTask* pTask = static_cast<SageStatementTargetsTask*>(pParam);
    SageStatementTargetsResult* pResult = new SageStatementTargetsResult();
    pResult->strCompany = pTask->strCompany;
    pResult->strProfessor = pTask->strProfessor;
    ISageStatementStore* pStore = SageStatementAccess::FindStore();
    if (pStore == NULL)
        pResult->strError = SAGE_UI_STATEMENT_STORE_MISSING;
    else
        pResult->bSuccess = SageStatementPublisher::LoadTargets(*pStore, pTask->strCompany, pTask->strProfessor,
                                                                pResult->customer, pResult->targets, pResult->strError);
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    ::InterlockedDecrement(&g_nRunningStatementWorkers);
    PostStatementResult(hNotifyWnd, WM_SAGE_STATEMENT_TARGETS_LOADED, pResult);
    return 0;
}

UINT RunStatementPublishWorker(LPVOID pParam) {
    SageStatementPublishTask* pTask = static_cast<SageStatementPublishTask*>(pParam);
    SageStatementPublishedResult* pResult = new SageStatementPublishedResult();
    pResult->strFolder = pTask->request.m_strFolder;
    ISageStatementStore* pStore = SageStatementAccess::FindStore();
    ISageStatementWriter* pWriter = SageStatementAccess::FindWriter();
    if (pStore == NULL || pWriter == NULL) {
        pResult->strError = SAGE_UI_STATEMENT_STORE_MISSING;
    }
    else {
        SageStatementProgressPoster poster(pTask->hNotifyWnd);
        SageStatementPublisher::Publish(*pStore, *pWriter, pTask->request, poster, pResult->result);
        pResult->strError = pResult->result.m_strError;
        pResult->bSuccess = pResult->result.m_strError.IsEmpty() ? TRUE : FALSE;
    }
    HWND hNotifyWnd = pTask->hNotifyWnd;
    delete pTask;
    ::InterlockedDecrement(&g_nRunningStatementWorkers);
    PostStatementResult(hNotifyWnd, WM_SAGE_STATEMENT_PUBLISHED, pResult);
    return 0;
}

}

BOOL SageStatementLoader::SubmitLoadCustomers(HWND hNotifyWnd) {
    SageStatementCustomersTask* pTask = new SageStatementCustomersTask();
    pTask->hNotifyWnd = hNotifyWnd;
    if (StartStatementWorker(RunStatementCustomersWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SageStatementLoader::SubmitLoadTargets(HWND hNotifyWnd, const CString& strCompany, const CString& strProfessor) {
    SageStatementTargetsTask* pTask = new SageStatementTargetsTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->strCompany = strCompany;
    pTask->strProfessor = strProfessor;
    if (StartStatementWorker(RunStatementTargetsWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SageStatementLoader::SubmitPublish(HWND hNotifyWnd, const SageStatementPublishRequestDto& request) {
    SageStatementPublishTask* pTask = new SageStatementPublishTask();
    pTask->hNotifyWnd = hNotifyWnd;
    pTask->request = request;
    if (StartStatementWorker(RunStatementPublishWorker, pTask))
        return TRUE;
    delete pTask;
    return FALSE;
}

BOOL SageStatementLoader::IsBusy() const {
    return (::InterlockedCompareExchange(&g_nRunningStatementWorkers, 0, 0) > 0) ? TRUE : FALSE;
}

void SageStatementLoader::WaitForIdle() {
    ULONGLONG nStart = ::GetTickCount64();
    while (IsBusy()) {
        if (::GetTickCount64() - nStart > SAGE_LEDGER_WORKER_WAIT_MS)
            return;
        ::Sleep(SAGE_LEDGER_WORKER_POLL_MS);
    }
}
