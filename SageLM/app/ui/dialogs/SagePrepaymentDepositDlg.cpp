#include "pch.h"
#include "app/ui/dialogs/SagePrepaymentDepositDlg.h"
#include "app/ui/prepayment/SagePrepaymentViewDefine.h"
#include "app/ui/drawing/SageUiResources.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "SageDefine.h"

BEGIN_MESSAGE_MAP(SagePrepaymentDepositDlg, SageFramelessDialog)
    ON_WM_CTLCOLOR()
    ON_EN_CHANGE(ID_SAGE_PREPAYMENT_DLG_DEPOSIT_DATE, &SagePrepaymentDepositDlg::OnFieldChanged)
    ON_EN_CHANGE(ID_SAGE_PREPAYMENT_DLG_MEMO, &SagePrepaymentDepositDlg::OnFieldChanged)
    ON_EN_CHANGE(ID_SAGE_PREPAYMENT_DLG_SUPPLY, &SagePrepaymentDepositDlg::OnSupplyChanged)
    ON_EN_CHANGE(ID_SAGE_PREPAYMENT_DLG_TOTAL, &SagePrepaymentDepositDlg::OnTotalChanged)
    ON_CBN_SELCHANGE(ID_SAGE_PREPAYMENT_DLG_COMPANY, &SagePrepaymentDepositDlg::OnCompanyChanged)
    ON_CBN_EDITCHANGE(ID_SAGE_PREPAYMENT_DLG_COMPANY, &SagePrepaymentDepositDlg::OnCompanyChanged)
    ON_CBN_EDITCHANGE(ID_SAGE_PREPAYMENT_DLG_PROFESSOR, &SagePrepaymentDepositDlg::OnFieldChanged)
END_MESSAGE_MAP()

SagePrepaymentDepositDlg::SagePrepaymentDepositDlg(const SagePrepaymentDepositInputDto& input, __int64 nId,
                                                   const std::vector<SagePrepaymentBalanceDto>& arrBalances, CWnd* pParent)
    : SageFramelessDialog(pParent)
    , m_input(input)
    , m_arrBalances(arrBalances)
    , m_bAutoTotal(FALSE)
    , m_bSettingTotal(FALSE) {
    m_deposit.nId = nId;
    m_bAutoTotal = IsAutoTotal(input);
}

INT_PTR SagePrepaymentDepositDlg::DoModal() {
    BYTE* pTemplate = BuildFramelessTemplate(GetTitle(), SAGE_MSGBOX_TEMPLATE_CX, SAGE_MSGBOX_TEMPLATE_CY);
    InitModalIndirect(reinterpret_cast<DLGTEMPLATE*>(pTemplate), m_pDlgParent);
    INT_PTR nResult = CDialog::DoModal();
    delete[] pTemplate;
    return nResult;
}

const SagePrepaymentDepositSaveDto& SagePrepaymentDepositDlg::GetDeposit() const {
    return m_deposit;
}

LPCWSTR SagePrepaymentDepositDlg::GetTitle() const {
    return (m_deposit.nId == 0) ? SAGE_UI_PREPAYMENT_DEPOSIT_ADD : SAGE_UI_PREPAYMENT_DEPOSIT_EDIT_TITLE;
}

BOOL SagePrepaymentDepositDlg::IsAutoTotal(const SagePrepaymentDepositInputDto& input) const {
    if (input.strTotal.IsEmpty())
        return TRUE;
    SageMoney nTotal = 0;
    if (!SagePrepaymentEditor::CalcDepositTotal(input.strSupply, nTotal))
        return FALSE;
    return (SageLedgerFormatter::FormatMoney(nTotal) == input.strTotal) ? TRUE : FALSE;
}

BOOL SagePrepaymentDepositDlg::OnInitDialog() {
    CDialog::OnInitDialog();
    SetWindowText(GetTitle());
    m_brushBackground.CreateSolidBrush(SAGE_COLOR_PANEL);
    CreateCaptionBar(GetTitle());
    CreateControls();
    LoadInput();
    SizeFramelessClient(SAGE_PREPAYMENT_DEPOSIT_DLG_WIDTH, LayoutControls());
    m_wndCompany.SetWindowText(m_input.strCompany);
    m_wndProfessor.SetWindowText(m_input.strProfessor);
    if (m_input.strCompany.IsEmpty())
        m_wndCompany.SetFocus();
    else
        m_wndSupply.SetFocus();
    return FALSE;
}

void SagePrepaymentDepositDlg::CreateLabel(CSageLabel& wndLabel, LPCWSTR pszText) {
    CRect r(0, 0, 0, 0);
    wndLabel.Create(pszText, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    wndLabel.SetFontRole(SAGE_FONT_CONTENT);
    wndLabel.SetTextColorRole(SAGE_TEXT_MUTED);
    wndLabel.SetBackgroundRole(SAGE_BG_PANEL);
}

void SagePrepaymentDepositDlg::CreateEdit(CSageEdit& wndEdit, UINT nId, BOOL bRightAlign) {
    CRect r(0, 0, 0, 0);
    DWORD dwStyle = WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL;
    if (bRightAlign)
        dwStyle |= ES_RIGHT;
    wndEdit.Create(dwStyle, r, this, nId);
    wndEdit.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    wndEdit.ApplyTextInset();
}

void SagePrepaymentDepositDlg::CreateCombo(CSageComboBox& wndCombo, UINT nId) {
    CRect r(0, 0, 0, 0);
    wndCombo.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWN | CBS_AUTOHSCROLL, r, this, nId);
    wndCombo.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    wndCombo.SetFrameVisible(TRUE);
}

void SagePrepaymentDepositDlg::CreateControls() {
    CRect r(0, 0, 0, 0);
    CreateLabel(m_wndCompanyLabel, SAGE_UI_PREPAYMENT_DLG_COMPANY);
    CreateCombo(m_wndCompany, ID_SAGE_PREPAYMENT_DLG_COMPANY);
    CreateLabel(m_wndProfessorLabel, SAGE_UI_PREPAYMENT_DLG_PROFESSOR);
    CreateCombo(m_wndProfessor, ID_SAGE_PREPAYMENT_DLG_PROFESSOR);
    CreateLabel(m_wndDateLabel, SAGE_UI_PREPAYMENT_DLG_DATE);
    CreateEdit(m_wndDate, ID_SAGE_PREPAYMENT_DLG_DEPOSIT_DATE, FALSE);
    CreateLabel(m_wndSupplyLabel, SAGE_UI_PREPAYMENT_DLG_SUPPLY);
    CreateEdit(m_wndSupply, ID_SAGE_PREPAYMENT_DLG_SUPPLY, TRUE);
    CreateLabel(m_wndTotalLabel, SAGE_UI_PREPAYMENT_DLG_TOTAL);
    CreateEdit(m_wndTotal, ID_SAGE_PREPAYMENT_DLG_TOTAL, TRUE);
    m_wndTotalHint.Create(SAGE_UI_PREPAYMENT_DLG_TOTAL_HINT, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndTotalHint.SetFontRole(SAGE_FONT_CAPTION);
    m_wndTotalHint.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndTotalHint.SetBackgroundRole(SAGE_BG_PANEL);
    CreateLabel(m_wndMemoLabel, SAGE_UI_PREPAYMENT_DLG_MEMO);
    CreateEdit(m_wndMemo, ID_SAGE_PREPAYMENT_DLG_MEMO, FALSE);
    m_wndError.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this, ID_SAGE_PREPAYMENT_DLG_ERROR);
    m_wndError.SetBackgroundRole(SAGE_BG_PANEL);
    m_wndCancelBtn.Create(SAGE_UI_PREPAYMENT_DLG_CANCEL, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, r, this, IDCANCEL);
    m_wndCancelBtn.SetVariant(SAGE_BUTTON_SECONDARY);
    m_wndSaveBtn.Create(SAGE_UI_PREPAYMENT_DLG_SAVE, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, r, this, IDOK);
    m_wndSaveBtn.SetVariant(SAGE_BUTTON_PRIMARY);
    m_wndCancelBtn.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    m_wndSaveBtn.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
}

void SagePrepaymentDepositDlg::FillCombo(CSageComboBox& wndCombo, const std::vector<CString>& arrItems, const CString& strText) {
    wndCombo.ResetContent();
    for (const CString& strItem : arrItems)
        wndCombo.AddString(strItem);
    wndCombo.SetWindowText(strText);
    wndCombo.SetEditSel(-1, 0);
}

void SagePrepaymentDepositDlg::FillProfessors(const CString& strProfessor) {
    CString strCompany = GetComboText(m_wndCompany);
    strCompany.Trim();
    std::vector<CString> arrProfessors;
    for (const SagePrepaymentBalanceDto& balance : m_arrBalances) {
        if (balance.strCompany == strCompany)
            arrProfessors.push_back(balance.strProfessor);
    }
    FillCombo(m_wndProfessor, arrProfessors, strProfessor);
}

void SagePrepaymentDepositDlg::LoadInput() {
    std::vector<CString> arrCompanies;
    for (const SagePrepaymentBalanceDto& balance : m_arrBalances) {
        if (arrCompanies.empty() || arrCompanies.back() != balance.strCompany)
            arrCompanies.push_back(balance.strCompany);
    }
    FillCombo(m_wndCompany, arrCompanies, m_input.strCompany);
    FillProfessors(m_input.strProfessor);
    m_wndDate.SetWindowText(m_input.strDate);
    m_wndSupply.SetWindowText(m_input.strSupply);
    m_bSettingTotal = TRUE;
    m_wndTotal.SetWindowText(m_input.strTotal);
    m_bSettingTotal = FALSE;
    m_wndMemo.SetWindowText(m_input.strMemo);
}

CString SagePrepaymentDepositDlg::GetComboText(CSageComboBox& wndCombo) const {
    CString strText;
    wndCombo.GetWindowText(strText);
    return strText;
}

int SagePrepaymentDepositDlg::LayoutRow(CSageLabel& wndLabel, CWnd& wndField, int nTop) {
    int nFieldLeft = SAGE_MARGIN + SAGE_PREPAYMENT_DLG_LABEL_WIDTH + SAGE_PREPAYMENT_DLG_LABEL_GAP;
    wndLabel.MoveWindow(SAGE_MARGIN, nTop, SAGE_PREPAYMENT_DLG_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    wndField.MoveWindow(nFieldLeft, nTop, SAGE_PREPAYMENT_DEPOSIT_DLG_WIDTH - SAGE_MARGIN - nFieldLeft, SAGE_EDIT_HEIGHT);
    return nTop + SAGE_EDIT_HEIGHT;
}

int SagePrepaymentDepositDlg::LayoutControls() {
    int nTop = GetContentTop() + SAGE_PREPAYMENT_DLG_PAD_TOP;
    nTop = LayoutRow(m_wndCompanyLabel, m_wndCompany, nTop) + SAGE_PREPAYMENT_DLG_ROW_GAP;
    nTop = LayoutRow(m_wndProfessorLabel, m_wndProfessor, nTop) + SAGE_PREPAYMENT_DLG_ROW_GAP;
    nTop = LayoutRow(m_wndDateLabel, m_wndDate, nTop) + SAGE_PREPAYMENT_DLG_ROW_GAP;
    nTop = LayoutRow(m_wndSupplyLabel, m_wndSupply, nTop) + SAGE_PREPAYMENT_DLG_ROW_GAP;
    nTop = LayoutRow(m_wndTotalLabel, m_wndTotal, nTop) + SAGE_PREPAYMENT_DLG_HINT_GAP;
    int nFieldLeft = SAGE_MARGIN + SAGE_PREPAYMENT_DLG_LABEL_WIDTH + SAGE_PREPAYMENT_DLG_LABEL_GAP;
    m_wndTotalHint.MoveWindow(nFieldLeft, nTop, SAGE_PREPAYMENT_DEPOSIT_DLG_WIDTH - SAGE_MARGIN - nFieldLeft, SAGE_PREPAYMENT_DLG_HINT_HEIGHT);
    nTop += SAGE_PREPAYMENT_DLG_HINT_HEIGHT + SAGE_PREPAYMENT_DLG_ROW_GAP;
    nTop = LayoutRow(m_wndMemoLabel, m_wndMemo, nTop) + SAGE_PREPAYMENT_DLG_ROW_GAP;
    for (CSageComboBox* pCombo : { &m_wndCompany, &m_wndProfessor }) {
        pCombo->ApplyFieldHeight();
        pCombo->SetEditSel(-1, 0);
    }
    for (CSageEdit* pEdit : { &m_wndDate, &m_wndSupply, &m_wndTotal, &m_wndMemo })
        pEdit->ApplyTextInset();
    m_wndError.MoveWindow(SAGE_MARGIN, nTop, SAGE_PREPAYMENT_DEPOSIT_DLG_WIDTH - SAGE_MARGIN * 2, SAGE_PREPAYMENT_DLG_ERROR_HEIGHT);
    nTop += SAGE_PREPAYMENT_DLG_ERROR_HEIGHT + SAGE_PREPAYMENT_DLG_ERROR_GAP;
    int nRight = SAGE_PREPAYMENT_DEPOSIT_DLG_WIDTH - SAGE_MARGIN;
    m_wndSaveBtn.MoveWindow(nRight - SAGE_PREPAYMENT_DLG_BUTTON_WIDTH, nTop, SAGE_PREPAYMENT_DLG_BUTTON_WIDTH, SAGE_BUTTON_HEIGHT);
    m_wndCancelBtn.MoveWindow(nRight - SAGE_PREPAYMENT_DLG_BUTTON_WIDTH * 2 - SAGE_PREPAYMENT_DLG_BUTTON_GAP, nTop,
                              SAGE_PREPAYMENT_DLG_BUTTON_WIDTH, SAGE_BUTTON_HEIGHT);
    return nTop + SAGE_BUTTON_HEIGHT + SAGE_MARGIN;
}

void SagePrepaymentDepositDlg::ClearErrors() {
    for (CSageEdit* pEdit : { &m_wndDate, &m_wndSupply, &m_wndTotal, &m_wndMemo })
        pEdit->SetState(SAGE_EDIT_NORMAL);
    if (m_wndError.HasMessage())
        m_wndError.ClearMessage();
}

void SagePrepaymentDepositDlg::OnFieldChanged() {
    ClearErrors();
}

void SagePrepaymentDepositDlg::OnCompanyChanged() {
    ClearErrors();
    int nSelected = m_wndCompany.GetCurSel();
    if (nSelected != CB_ERR) {
        CString strCompany;
        m_wndCompany.GetLBText(nSelected, strCompany);
        m_wndCompany.SetWindowText(strCompany);
    }
    FillProfessors(GetComboText(m_wndProfessor));
}

void SagePrepaymentDepositDlg::OnSupplyChanged() {
    ClearErrors();
    if (!m_bAutoTotal)
        return;
    CString strSupply;
    m_wndSupply.GetWindowText(strSupply);
    SageMoney nTotal = 0;
    CString strTotal = SagePrepaymentEditor::CalcDepositTotal(strSupply, nTotal) ? SageLedgerFormatter::FormatMoney(nTotal) : CString();
    m_bSettingTotal = TRUE;
    m_wndTotal.SetWindowText(strTotal);
    m_bSettingTotal = FALSE;
}

void SagePrepaymentDepositDlg::OnTotalChanged() {
    if (m_bSettingTotal)
        return;
    ClearErrors();
    CString strTotal;
    m_wndTotal.GetWindowText(strTotal);
    m_bAutoTotal = strTotal.IsEmpty() ? TRUE : FALSE;
}

void SagePrepaymentDepositDlg::ShowFieldError(SagePrepaymentInputField nField, const CString& strError) {
    m_wndError.SetMessage(strError, SAGE_INLINE_ERROR);
    if (nField == SAGE_PREPAYMENT_INPUT_COMPANY) {
        m_wndCompany.SetFocus();
        return;
    }
    if (nField == SAGE_PREPAYMENT_INPUT_PROFESSOR) {
        m_wndProfessor.SetFocus();
        return;
    }
    CSageEdit* pEdit = (nField == SAGE_PREPAYMENT_INPUT_DEPOSIT_DATE) ? &m_wndDate
        : (nField == SAGE_PREPAYMENT_INPUT_SUPPLY) ? &m_wndSupply
        : (nField == SAGE_PREPAYMENT_INPUT_TOTAL) ? &m_wndTotal : NULL;
    if (pEdit == NULL)
        return;
    pEdit->SetState(SAGE_EDIT_ERROR);
    pEdit->SetFocus();
    pEdit->SetSel(0, -1);
}

void SagePrepaymentDepositDlg::OnOK() {
    SagePrepaymentDepositInputDto input;
    input.strCompany = GetComboText(m_wndCompany);
    input.strProfessor = GetComboText(m_wndProfessor);
    m_wndDate.GetWindowText(input.strDate);
    m_wndSupply.GetWindowText(input.strSupply);
    m_wndTotal.GetWindowText(input.strTotal);
    m_wndMemo.GetWindowText(input.strMemo);
    SagePrepaymentInputField nField = SAGE_PREPAYMENT_INPUT_NONE;
    CString strError;
    if (!SagePrepaymentEditor::ApplyDepositInput(input, m_deposit, nField, strError)) {
        ShowFieldError(nField, strError);
        return;
    }
    CDialog::OnOK();
}

HBRUSH SagePrepaymentDepositDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    HBRUSH hBrush = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)) || pWnd->IsKindOf(RUNTIME_CLASS(CSageEdit)))
        return hBrush;
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    pDC->SetBkColor(SAGE_COLOR_PANEL);
    return m_brushBackground;
}
