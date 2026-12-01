#include "pch.h"
#include "app/ui/panels/SageCustomerPanel.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "app/ui/dialogs/SageCompanyAddDlg.h"
#include "app/ui/dialogs/SageMessageBoxDlg.h"
#include "SageDefine.h"

BEGIN_MESSAGE_MAP(SageCustomerPanel, CWnd)
    ON_WM_CREATE()
    ON_WM_DESTROY()
    ON_WM_ERASEBKGND()
    ON_MESSAGE(WM_SAGE_CUSTOMER_LOADED, &SageCustomerPanel::OnLoaded)
    ON_MESSAGE(WM_SAGE_CUSTOMER_NAMES_SAVED, &SageCustomerPanel::OnNamesSaved)
    ON_MESSAGE(WM_SAGE_CUSTOMER_RULES_SAVED, &SageCustomerPanel::OnRulesSaved)
    ON_MESSAGE(WM_SAGE_CUSTOMER_SAVE_NAMES, &SageCustomerPanel::OnSaveNamesRequested)
    ON_MESSAGE(WM_SAGE_CUSTOMER_SAVE_RULES, &SageCustomerPanel::OnSaveRulesRequested)
    ON_MESSAGE(WM_SAGE_CUSTOMER_ADD_REQUESTED, &SageCustomerPanel::OnAddRequested)
END_MESSAGE_MAP()

SageCustomerPanel::SageCustomerPanel()
    : m_bWorking(FALSE)
    , m_bSavingAddedCompany(FALSE)
    , m_bSaveRulesAfterNames(FALSE)
    , m_bLeavePending(FALSE)
    , m_bLeaveClosing(FALSE)
    , m_nLeaveTarget(SAGE_SIDEBAR_ACTION_NONE) {
}

BOOL SageCustomerPanel::Create(CWnd* pParent, UINT nId) {
    CRect rectEmpty(0, 0, 0, 0);
    return CWnd::CreateEx(0, AfxRegisterWndClass(0), NULL, WS_CHILD | WS_CLIPCHILDREN, rectEmpty, pParent, nId);
}

int SageCustomerPanel::OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;
    m_wndNames.Create(this, ID_SAGE_CUSTOMER_NAMES_PANEL);
    m_wndRules.Create(this, ID_SAGE_CUSTOMER_RULES_PANEL);
    return 0;
}

void SageCustomerPanel::OnDestroy() {
    m_loader.WaitForIdle();
    CWnd::OnDestroy();
}

BOOL SageCustomerPanel::OnEraseBkgnd(CDC* pDC) {
    CRect rectClient;
    GetClientRect(&rectClient);
    pDC->FillSolidRect(rectClient, SAGE_COLOR_APP_BACKGROUND);
    return TRUE;
}

void SageCustomerPanel::Layout(const CRect& rectPanel) {
    MoveWindow(rectPanel);
    CRect rectClient;
    GetClientRect(&rectClient);
    rectClient.DeflateRect(SAGE_CONTENT_PAD_X, SAGE_CONTENT_PAD_Y);
    int nNamesWidth = SAGE_CUSTOMER_NAMES_WIDTH;
    if (nNamesWidth > rectClient.Width() / 2)
        nNamesWidth = rectClient.Width() / 2;
    m_wndNames.Layout(CRect(rectClient.left, rectClient.top, rectClient.left + nNamesWidth, rectClient.bottom));
    m_wndRules.Layout(CRect(rectClient.left + nNamesWidth + SAGE_CUSTOMER_PANEL_GAP, rectClient.top, rectClient.right, rectClient.bottom));
    Invalidate();
}

void SageCustomerPanel::Activate() {
    if (IsDirty() || m_bWorking)
        return;
    StartLoad();
}

BOOL SageCustomerPanel::IsBusy() const {
    return (m_loader.IsBusy() || m_bWorking) ? TRUE : FALSE;
}

BOOL SageCustomerPanel::IsDirty() const {
    return (m_wndNames.IsDirty() || m_wndRules.IsDirty()) ? TRUE : FALSE;
}

void SageCustomerPanel::StartLoad() {
    if (m_loader.SubmitLoad(GetSafeHwnd()))
        NotifyStatus(SAGE_UI_CUSTOMER_LOADING);
    else
        NotifyStatus(SAGE_UI_WORKFLOW_START_FAILED);
}

LRESULT SageCustomerPanel::OnLoaded(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    SageCustomerLoadResult* pResult = reinterpret_cast<SageCustomerLoadResult*>(lParam);
    if (pResult == NULL)
        return 0;
    if (!pResult->bSuccess) {
        CString strError = pResult->strError;
        delete pResult;
        NotifyStatus(strError);
        return 0;
    }
    if (!m_wndNames.IsDirty())
        m_wndNames.SetCompanies(pResult->arrCompanies);
    if (!m_wndRules.IsDirty())
        m_wndRules.SetCustomers(pResult->arrCustomers);
    CString strStatus;
    strStatus.Format(SAGE_UI_CUSTOMER_LOADED_FORMAT,
                     SageLedgerFormatter::FormatInteger(static_cast<__int64>(pResult->arrCompanies.size())).GetString(),
                     SageLedgerFormatter::FormatInteger(static_cast<__int64>(pResult->arrCustomers.size())).GetString());
    delete pResult;
    if (!m_strPendingStatus.IsEmpty())
        strStatus = m_strPendingStatus;
    m_strPendingStatus.Empty();
    NotifyStatus(strStatus);
    return 0;
}

void SageCustomerPanel::SetWorking(BOOL bWorking) {
    m_bWorking = bWorking;
    m_wndNames.SetBusy(bWorking);
    m_wndRules.SetBusy(bWorking);
}

BOOL SageCustomerPanel::StartSaveNames(const std::vector<SageCompanyNameDto>& arrCompanies) {
    if (m_bWorking || arrCompanies.empty())
        return FALSE;
    if (!m_loader.SubmitSaveNames(GetSafeHwnd(), arrCompanies)) {
        NotifyStatus(SAGE_UI_WORKFLOW_START_FAILED);
        return FALSE;
    }
    SetWorking(TRUE);
    NotifyStatus(SAGE_UI_CUSTOMER_SAVING);
    return TRUE;
}

BOOL SageCustomerPanel::StartSaveRules() {
    std::vector<SageCustomerRuleDto> arrChanged;
    m_wndRules.CollectChanged(arrChanged);
    if (m_bWorking || arrChanged.empty())
        return FALSE;
    if (!m_loader.SubmitSaveRules(GetSafeHwnd(), arrChanged)) {
        NotifyStatus(SAGE_UI_WORKFLOW_START_FAILED);
        return FALSE;
    }
    SetWorking(TRUE);
    NotifyStatus(SAGE_UI_CUSTOMER_SAVING);
    return TRUE;
}

LRESULT SageCustomerPanel::OnSaveNamesRequested(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    UNREFERENCED_PARAMETER(lParam);
    std::vector<SageCompanyNameDto> arrChanged;
    m_wndNames.CollectChanged(arrChanged);
    StartSaveNames(arrChanged);
    return 0;
}

LRESULT SageCustomerPanel::OnSaveRulesRequested(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    UNREFERENCED_PARAMETER(lParam);
    StartSaveRules();
    return 0;
}

LRESULT SageCustomerPanel::OnAddRequested(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    UNREFERENCED_PARAMETER(lParam);
    if (m_bWorking)
        return 0;
    SageCompanyAddDlg dlg(m_wndNames.GetCompanies(), this);
    if (dlg.DoModal() != IDOK)
        return 0;
    std::vector<SageCompanyNameDto> arrCompanies;
    arrCompanies.push_back(dlg.GetCompany());
    m_addedCompany = dlg.GetCompany();
    m_bSavingAddedCompany = StartSaveNames(arrCompanies);
    return 0;
}

BOOL SageCustomerPanel::ContinuePendingSave() {
    if (!m_bSaveRulesAfterNames)
        return FALSE;
    m_bSaveRulesAfterNames = FALSE;
    return StartSaveRules();
}

void SageCustomerPanel::FinishSave(const CString& strStatus) {
    NotifyStatus(strStatus);
    if (m_bLeavePending) {
        m_bLeavePending = FALSE;
        CWnd* pParent = GetParent();
        if (pParent != NULL && ::IsWindow(pParent->GetSafeHwnd()))
            pParent->PostMessage(WM_SAGE_LEAVE_READY, static_cast<WPARAM>(m_nLeaveTarget), m_bLeaveClosing ? 1 : 0);
        return;
    }
    m_strPendingStatus = strStatus;
    StartLoad();
}

LRESULT SageCustomerPanel::OnNamesSaved(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    SageCustomerSaveResult* pResult = reinterpret_cast<SageCustomerSaveResult*>(lParam);
    if (pResult == NULL)
        return 0;
    SetWorking(FALSE);
    if (!pResult->bSuccess) {
        CString strError = pResult->strError;
        delete pResult;
        m_bSavingAddedCompany = FALSE;
        m_bSaveRulesAfterNames = FALSE;
        m_bLeavePending = FALSE;
        ShowSageMessageBox(strError, MB_ICONERROR, this);
        return 0;
    }
    CString strStatus;
    strStatus.Format(SAGE_UI_CUSTOMER_NAMES_SAVED_FORMAT, pResult->nSavedCount);
    delete pResult;
    if (m_bSavingAddedCompany)
        m_wndNames.AddCompany(m_addedCompany);
    else
        m_wndNames.AcceptChanges();
    m_bSavingAddedCompany = FALSE;
    if (ContinuePendingSave())
        return 0;
    FinishSave(strStatus);
    return 0;
}

LRESULT SageCustomerPanel::OnRulesSaved(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    SageCustomerSaveResult* pResult = reinterpret_cast<SageCustomerSaveResult*>(lParam);
    if (pResult == NULL)
        return 0;
    SetWorking(FALSE);
    if (!pResult->bSuccess) {
        CString strError = pResult->strError;
        delete pResult;
        m_bLeavePending = FALSE;
        ShowSageMessageBox(strError, MB_ICONERROR, this);
        return 0;
    }
    CString strStatus;
    strStatus.Format(SAGE_UI_CUSTOMER_RULES_SAVED_FORMAT, pResult->nSavedCount);
    delete pResult;
    m_wndRules.AcceptChanges();
    FinishSave(strStatus);
    return 0;
}

BOOL SageCustomerPanel::RequestLeave(DWORD_PTR nTarget, BOOL bClosing) {
    if (m_bWorking)
        return FALSE;
    if (!IsDirty())
        return TRUE;
    int nChoice = ShowSageChoiceBox(bClosing ? SAGE_UI_CUSTOMER_LEAVE_CLOSE : SAGE_UI_CUSTOMER_LEAVE_SCREEN, SAGE_UI_CUSTOMER_SAVE,
                                    bClosing ? SAGE_UI_ORDER_CLOSE_DISCARD : SAGE_UI_PRICE_LEAVE_DISCARD, this);
    if (nChoice == IDNO) {
        m_wndNames.Revert();
        m_wndRules.Revert();
        return TRUE;
    }
    if (nChoice != IDYES)
        return FALSE;
    m_nLeaveTarget = nTarget;
    m_bLeaveClosing = bClosing;
    m_bLeavePending = TRUE;
    std::vector<SageCompanyNameDto> arrChanged;
    m_wndNames.CollectChanged(arrChanged);
    m_bSaveRulesAfterNames = m_wndRules.IsDirty();
    if (StartSaveNames(arrChanged))
        return FALSE;
    m_bSaveRulesAfterNames = FALSE;
    if (!StartSaveRules())
        m_bLeavePending = FALSE;
    return FALSE;
}

void SageCustomerPanel::NotifyStatus(const CString& strStatus) {
    CWnd* pParent = GetParent();
    if (pParent == NULL || !::IsWindow(pParent->GetSafeHwnd()))
        return;
    pParent->SendMessage(WM_SAGE_WORKSPACE_STATUS, 0, reinterpret_cast<LPARAM>(strStatus.GetString()));
}
