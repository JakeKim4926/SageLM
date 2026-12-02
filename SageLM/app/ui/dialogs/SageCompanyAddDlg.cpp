#include "pch.h"
#include "app/ui/dialogs/SageCompanyAddDlg.h"
#include "app/core/customer/SageCustomerSettings.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"

BEGIN_MESSAGE_MAP(SageCompanyAddDlg, SageFramelessDialog)
    ON_WM_CTLCOLOR()
    ON_EN_CHANGE(ID_SAGE_COMPANY_ADD_LEDGER, &SageCompanyAddDlg::OnFieldChanged)
    ON_EN_CHANGE(ID_SAGE_COMPANY_ADD_FORMAL, &SageCompanyAddDlg::OnFieldChanged)
    ON_EN_CHANGE(ID_SAGE_COMPANY_ADD_SHORT, &SageCompanyAddDlg::OnFieldChanged)
END_MESSAGE_MAP()

SageCompanyAddDlg::SageCompanyAddDlg(const std::vector<SageCompanyNameDto>& arrCompanies, CWnd* pParent)
    : SageFramelessDialog(pParent)
    , m_arrCompanies(arrCompanies) {
}

INT_PTR SageCompanyAddDlg::DoModal() {
    BYTE* pTemplate = BuildFramelessTemplate(SAGE_UI_COMPANY_ADD_TITLE, SAGE_MSGBOX_TEMPLATE_CX, SAGE_MSGBOX_TEMPLATE_CY);
    InitModalIndirect(reinterpret_cast<DLGTEMPLATE*>(pTemplate), m_pDlgParent);
    INT_PTR nResult = CDialog::DoModal();
    delete[] pTemplate;
    return nResult;
}

const SageCompanyNameDto& SageCompanyAddDlg::GetCompany() const {
    return m_company;
}

BOOL SageCompanyAddDlg::OnInitDialog() {
    CDialog::OnInitDialog();
    SetWindowText(SAGE_UI_COMPANY_ADD_TITLE);
    m_brushBackground.CreateSolidBrush(SAGE_COLOR_PANEL);
    CreateCaptionBar(SAGE_UI_COMPANY_ADD_TITLE);
    CreateControls();
    SizeFramelessClient(SAGE_COMPANY_ADD_DIALOG_WIDTH, LayoutControls());
    m_wndLedger.SetFocus();
    return FALSE;
}

void SageCompanyAddDlg::CreateControls() {
    CRect r(0, 0, 0, 0);
    CFont* pFont = SageUiResources::GetFont(SAGE_FONT_CONTENT);
    m_wndLedgerLabel.Create(SAGE_UI_COMPANY_ADD_LABEL_LEDGER, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndFormalLabel.Create(SAGE_UI_COMPANY_ADD_LABEL_FORMAL, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndShortLabel.Create(SAGE_UI_COMPANY_ADD_LABEL_SHORT, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndLedgerHint.Create(SAGE_UI_COMPANY_ADD_HINT_LEDGER, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    for (CSageLabel* pLabel : { &m_wndLedgerLabel, &m_wndFormalLabel, &m_wndShortLabel }) {
        pLabel->SetFontRole(SAGE_FONT_CONTENT);
        pLabel->SetTextColorRole(SAGE_TEXT_MUTED);
        pLabel->SetBackgroundRole(SAGE_BG_PANEL);
    }
    m_wndLedgerHint.SetFontRole(SAGE_FONT_CAPTION);
    m_wndLedgerHint.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndLedgerHint.SetBackgroundRole(SAGE_BG_PANEL);
    m_wndLedger.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, r, this, ID_SAGE_COMPANY_ADD_LEDGER);
    m_wndFormal.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, r, this, ID_SAGE_COMPANY_ADD_FORMAL);
    m_wndShort.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, r, this, ID_SAGE_COMPANY_ADD_SHORT);
    for (CSageEdit* pEdit : { &m_wndLedger, &m_wndFormal, &m_wndShort }) {
        pEdit->SetFont(pFont);
        pEdit->ApplyTextInset();
    }
    m_wndFormal.SetCueBanner(SAGE_UI_COMPANY_ADD_HINT_FORMAL);
    m_wndError.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this);
    m_wndError.SetBackgroundRole(SAGE_BG_PANEL);
    m_wndCancelBtn.Create(SAGE_UI_COMPANY_ADD_CANCEL, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, r, this, IDCANCEL);
    m_wndCancelBtn.SetVariant(SAGE_BUTTON_SECONDARY);
    m_wndAddBtn.Create(SAGE_UI_COMPANY_ADD_CONFIRM, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, r, this, IDOK);
    m_wndAddBtn.SetVariant(SAGE_BUTTON_PRIMARY);
    m_wndCancelBtn.SetFont(pFont);
    m_wndAddBtn.SetFont(pFont);
}

int SageCompanyAddDlg::LayoutField(CSageLabel& wndLabel, CSageEdit& wndEdit, int nTop) {
    int nLeft = SAGE_MARGIN;
    int nFieldLeft = nLeft + SAGE_PRICE_DETAIL_LABEL_WIDTH + SAGE_PRICE_DETAIL_LABEL_GAP;
    wndLabel.MoveWindow(nLeft, nTop, SAGE_PRICE_DETAIL_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    wndEdit.MoveWindow(nFieldLeft, nTop, SAGE_COMPANY_ADD_DIALOG_WIDTH - SAGE_MARGIN - nFieldLeft, SAGE_EDIT_HEIGHT);
    wndEdit.ApplyTextInset();
    return nTop + SAGE_EDIT_HEIGHT;
}

int SageCompanyAddDlg::LayoutControls() {
    int nTop = GetContentTop() + SAGE_COMPANY_ADD_CONTENT_PAD_TOP;
    nTop = LayoutField(m_wndLedgerLabel, m_wndLedger, nTop);
    int nHintLeft = SAGE_MARGIN + SAGE_PRICE_DETAIL_LABEL_WIDTH + SAGE_PRICE_DETAIL_LABEL_GAP;
    m_wndLedgerHint.MoveWindow(nHintLeft, nTop + SAGE_COMPANY_ADD_HINT_GAP, SAGE_COMPANY_ADD_DIALOG_WIDTH - SAGE_MARGIN - nHintLeft,
                               SAGE_COMPANY_ADD_HINT_HEIGHT);
    nTop += SAGE_COMPANY_ADD_HINT_GAP + SAGE_COMPANY_ADD_HINT_HEIGHT + SAGE_PRICE_DETAIL_ROW_GAP;
    nTop = LayoutField(m_wndFormalLabel, m_wndFormal, nTop) + SAGE_PRICE_DETAIL_ROW_GAP;
    nTop = LayoutField(m_wndShortLabel, m_wndShort, nTop) + SAGE_PRICE_DETAIL_ROW_GAP;
    m_wndError.MoveWindow(SAGE_MARGIN, nTop, SAGE_COMPANY_ADD_DIALOG_WIDTH - SAGE_MARGIN * 2, SAGE_PRICE_DETAIL_ERROR_HEIGHT);
    nTop += SAGE_PRICE_DETAIL_ERROR_HEIGHT + SAGE_COMPANY_ADD_ERROR_GAP;
    int nRight = SAGE_COMPANY_ADD_DIALOG_WIDTH - SAGE_MARGIN;
    m_wndAddBtn.MoveWindow(nRight - SAGE_COMPANY_ADD_BUTTON_WIDTH, nTop, SAGE_COMPANY_ADD_BUTTON_WIDTH, SAGE_BUTTON_HEIGHT);
    m_wndCancelBtn.MoveWindow(nRight - SAGE_COMPANY_ADD_BUTTON_WIDTH * 2 - SAGE_PRICE_DETAIL_BUTTON_GAP, nTop,
                              SAGE_COMPANY_ADD_BUTTON_WIDTH, SAGE_BUTTON_HEIGHT);
    return nTop + SAGE_BUTTON_HEIGHT + SAGE_MARGIN;
}

CSageEdit* SageCompanyAddDlg::FindFieldEdit(SageCompanyNameField nField) {
    switch (nField) {
    case SAGE_COMPANY_FIELD_LEDGER_NAME:     return &m_wndLedger;
    case SAGE_COMPANY_FIELD_FORMAL_NAME:     return &m_wndFormal;
    case SAGE_COMPANY_FIELD_FILE_SHORT_NAME: return &m_wndShort;
    default:                                 return NULL;
    }
}

void SageCompanyAddDlg::OnFieldChanged() {
    for (CSageEdit* pEdit : { &m_wndLedger, &m_wndFormal, &m_wndShort })
        pEdit->SetState(SAGE_EDIT_NORMAL);
    m_wndError.ClearMessage();
}

void SageCompanyAddDlg::OnOK() {
    SageCompanyNameDto input;
    m_wndLedger.GetWindowText(input.strLedgerName);
    m_wndFormal.GetWindowText(input.strFormalName);
    m_wndShort.GetWindowText(input.strFileShortName);
    SageCompanyNameField nField = SAGE_COMPANY_FIELD_NONE;
    CString strError;
    if (!SageCustomerSettings::ValidateNewCompany(input, m_arrCompanies, nField, strError)) {
        CSageEdit* pEdit = FindFieldEdit(nField);
        if (pEdit != NULL) {
            pEdit->SetState(SAGE_EDIT_ERROR);
            pEdit->SetFocus();
        }
        m_wndError.SetMessage(strError, SAGE_INLINE_ERROR);
        return;
    }
    m_company.strLedgerName = SageCustomerSettings::TrimName(input.strLedgerName);
    m_company.strFormalName = SageCustomerSettings::TrimName(input.strFormalName);
    m_company.strFileShortName = SageCustomerSettings::TrimName(input.strFileShortName);
    CDialog::OnOK();
}

HBRUSH SageCompanyAddDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    HBRUSH hBrush = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)) || pWnd->IsKindOf(RUNTIME_CLASS(CSageEdit)))
        return hBrush;
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    pDC->SetBkColor(SAGE_COLOR_PANEL);
    return m_brushBackground;
}
