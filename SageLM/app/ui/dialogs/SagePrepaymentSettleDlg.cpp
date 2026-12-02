#include "pch.h"
#include "app/ui/dialogs/SagePrepaymentSettleDlg.h"
#include "app/ui/prepayment/SagePrepaymentViewDefine.h"
#include "app/ui/drawing/SageUiResources.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "app/core/order/SageOrderPriceSuggest.h"
#include "SageDefine.h"

namespace {

enum SagePrepaymentAmountItem
{
    SAGE_PREPAYMENT_AMOUNT_SUPPLY,
    SAGE_PREPAYMENT_AMOUNT_VAT,
    SAGE_PREPAYMENT_AMOUNT_TOTAL,
    SAGE_PREPAYMENT_AMOUNT_COUNT
};

CString FormatSuggestNumber(const SagePrepaymentNumberDto& number, BOOL bMoney) {
    if (!number.bHasValue)
        return number.strRaw;
    return bMoney ? SageLedgerFormatter::FormatMoney(number.nValue) : SageLedgerFormatter::FormatInteger(number.nValue);
}

}

BEGIN_MESSAGE_MAP(SagePrepaymentSettleDlg, SageFramelessDialog)
    ON_WM_CTLCOLOR()
    ON_EN_CHANGE(ID_SAGE_PREPAYMENT_DLG_ORDER_NO, &SagePrepaymentSettleDlg::OnOrderNoChanged)
    ON_EN_KILLFOCUS(ID_SAGE_PREPAYMENT_DLG_ORDER_NO, &SagePrepaymentSettleDlg::OnOrderNoKillFocus)
    ON_EN_CHANGE(ID_SAGE_PREPAYMENT_DLG_ITEM_NAME, &SagePrepaymentSettleDlg::OnFieldChanged)
    ON_EN_CHANGE(ID_SAGE_PREPAYMENT_DLG_QUANTITY, &SagePrepaymentSettleDlg::OnAmountChanged)
    ON_EN_CHANGE(ID_SAGE_PREPAYMENT_DLG_UNIT_PRICE, &SagePrepaymentSettleDlg::OnAmountChanged)
    ON_EN_CHANGE(ID_SAGE_PREPAYMENT_DLG_SETTLE_DATE, &SagePrepaymentSettleDlg::OnFieldChanged)
    ON_EN_CHANGE(ID_SAGE_PREPAYMENT_DLG_MEMO, &SagePrepaymentSettleDlg::OnFieldChanged)
    ON_MESSAGE(WM_SAGE_SUGGEST_CHOSEN, &SagePrepaymentSettleDlg::OnSuggestChosen)
END_MESSAGE_MAP()

SagePrepaymentSettleDlg::SagePrepaymentSettleDlg(const SagePrepaymentSettleInputDto& input, const CString& strStoredDate,
                                                 const SagePrepaymentSettleSaveDto& target, const SagePrepaymentSettleSources& sources,
                                                 CWnd* pParent)
    : SageFramelessDialog(pParent)
    , m_input(input)
    , m_strStoredDate(strStoredDate)
    , m_settle(target)
    , m_sources(sources)
    , m_bLoadingInput(FALSE) {
}

INT_PTR SagePrepaymentSettleDlg::DoModal() {
    BYTE* pTemplate = BuildFramelessTemplate(GetTitle(), SAGE_MSGBOX_TEMPLATE_CX, SAGE_MSGBOX_TEMPLATE_CY);
    InitModalIndirect(reinterpret_cast<DLGTEMPLATE*>(pTemplate), m_pDlgParent);
    INT_PTR nResult = CDialog::DoModal();
    delete[] pTemplate;
    return nResult;
}

const SagePrepaymentSettleSaveDto& SagePrepaymentSettleDlg::GetSettle() const {
    return m_settle;
}

LPCWSTR SagePrepaymentSettleDlg::GetTitle() const {
    return (m_settle.nId == 0) ? SAGE_UI_PREPAYMENT_SETTLE_ADD : SAGE_UI_PREPAYMENT_SETTLE_EDIT_TITLE;
}

BOOL SagePrepaymentSettleDlg::OnInitDialog() {
    CDialog::OnInitDialog();
    SetWindowText(GetTitle());
    m_brushBackground.CreateSolidBrush(SAGE_COLOR_PANEL);
    CreateCaptionBar(GetTitle());
    CreateControls();
    for (CWnd* pChild = GetWindow(GW_CHILD); pChild != NULL; pChild = pChild->GetWindow(GW_HWNDNEXT))
        pChild->ModifyStyle(0, WS_CLIPSIBLINGS);
    LoadInput(m_input);
    SizeFramelessClient(SAGE_PREPAYMENT_SETTLE_DLG_WIDTH, LayoutControls());
    m_bLoadingInput = TRUE;
    m_wndUnit.SetWindowText(m_input.strUnit);
    m_bLoadingInput = FALSE;
    RefreshAmounts();
    m_wndOrderNo.SetFocus();
    return FALSE;
}

void SagePrepaymentSettleDlg::CreateLabel(CSageLabel& wndLabel, LPCWSTR pszText) {
    CRect r(0, 0, 0, 0);
    wndLabel.Create(pszText, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    wndLabel.SetFontRole(SAGE_FONT_CONTENT);
    wndLabel.SetTextColorRole(SAGE_TEXT_MUTED);
    wndLabel.SetBackgroundRole(SAGE_BG_PANEL);
}

void SagePrepaymentSettleDlg::CreateEdit(CSageEdit& wndEdit, UINT nId, DWORD dwExtraStyle) {
    CRect r(0, 0, 0, 0);
    wndEdit.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | dwExtraStyle, r, this, nId);
    wndEdit.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    wndEdit.ApplyTextInset();
}

void SagePrepaymentSettleDlg::CreateControls() {
    CRect r(0, 0, 0, 0);
    CreateLabel(m_wndCustomerLabel, SAGE_UI_PREPAYMENT_DLG_CUSTOMER);
    CString strCustomer;
    strCustomer.Format(SAGE_UI_PREPAYMENT_DETAIL_TITLE_FORMAT, m_settle.strCompany.GetString(), m_settle.strProfessor.GetString());
    m_wndCustomer.Create(strCustomer, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX | SS_ENDELLIPSIS, r, this);
    m_wndCustomer.SetFontRole(SAGE_FONT_CONTENT);
    m_wndCustomer.SetTextColorRole(SAGE_TEXT_DEFAULT);
    m_wndCustomer.SetBackgroundRole(SAGE_BG_PANEL);
    CreateLabel(m_wndOrderNoLabel, SAGE_UI_PREPAYMENT_DLG_ORDER_NO);
    CreateEdit(m_wndOrderNo, ID_SAGE_PREPAYMENT_DLG_ORDER_NO, ES_AUTOHSCROLL);
    m_wndOrderHint.Create(SAGE_UI_PREPAYMENT_DLG_ORDER_HINT, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndOrderHint.SetFontRole(SAGE_FONT_CAPTION);
    m_wndOrderHint.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndOrderHint.SetBackgroundRole(SAGE_BG_PANEL);
    CreateLabel(m_wndItemNameLabel, SAGE_UI_PREPAYMENT_DLG_ITEM_NAME);
    CreateEdit(m_wndItemName, ID_SAGE_PREPAYMENT_DLG_ITEM_NAME, ES_MULTILINE | ES_AUTOVSCROLL);
    CreateLabel(m_wndQuantityLabel, SAGE_UI_PREPAYMENT_DLG_QUANTITY_UNIT);
    CreateEdit(m_wndQuantity, ID_SAGE_PREPAYMENT_DLG_QUANTITY, ES_AUTOHSCROLL | ES_RIGHT);
    m_wndUnit.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWN | CBS_AUTOHSCROLL, r, this, ID_SAGE_PREPAYMENT_DLG_UNIT);
    m_wndUnit.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    m_wndUnit.SetFrameVisible(TRUE);
    CreateLabel(m_wndUnitPriceLabel, SAGE_UI_PREPAYMENT_DLG_UNIT_PRICE);
    CreateEdit(m_wndUnitPrice, ID_SAGE_PREPAYMENT_DLG_UNIT_PRICE, ES_AUTOHSCROLL | ES_RIGHT);
    m_wndAmounts.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this);
    m_wndAmounts.SetSurfaceColor(SAGE_COLOR_ACCENT_SURFACE);
    m_wndAmounts.SetContentInset(SAGE_PREPAYMENT_DLG_AMOUNT_INSET);
    m_wndAmounts.SetValueFontRole(SAGE_FONT_LIST_SEMIBOLD);
    CreateLabel(m_wndDateLabel, SAGE_UI_PREPAYMENT_DLG_SETTLE_DATE);
    CreateEdit(m_wndDate, ID_SAGE_PREPAYMENT_DLG_SETTLE_DATE, ES_AUTOHSCROLL);
    CreateLabel(m_wndMemoLabel, SAGE_UI_PREPAYMENT_DLG_MEMO);
    CreateEdit(m_wndMemo, ID_SAGE_PREPAYMENT_DLG_MEMO, ES_AUTOHSCROLL);
    m_wndError.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this, ID_SAGE_PREPAYMENT_DLG_ERROR);
    m_wndError.SetBackgroundRole(SAGE_BG_PANEL);
    m_wndCancelBtn.Create(SAGE_UI_PREPAYMENT_DLG_CANCEL, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, r, this, IDCANCEL);
    m_wndCancelBtn.SetVariant(SAGE_BUTTON_SECONDARY);
    m_wndSaveBtn.Create(SAGE_UI_PREPAYMENT_DLG_SAVE, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, r, this, IDOK);
    m_wndSaveBtn.SetVariant(SAGE_BUTTON_PRIMARY);
    m_wndCancelBtn.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    m_wndSaveBtn.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    m_wndSuggest.Create(this, ID_SAGE_PREPAYMENT_DLG_SUGGEST);
    m_wndSuggest.SetDataSource(this);
}

void SagePrepaymentSettleDlg::LoadInput(const SagePrepaymentSettleInputDto& input) {
    m_bLoadingInput = TRUE;
    m_wndOrderNo.SetWindowText(input.strOrderNo);
    m_wndItemName.SetWindowText(input.strItemName);
    m_wndQuantity.SetWindowText(input.strQuantity);
    m_wndUnit.ResetContent();
    for (const CString& strUnit : m_sources.arrUnits)
        m_wndUnit.AddString(strUnit);
    m_wndUnit.SetWindowText(input.strUnit);
    m_wndUnitPrice.SetWindowText(input.strUnitPrice);
    m_wndDate.SetWindowText(input.strSettleDate);
    m_wndMemo.SetWindowText(input.strMemo);
    m_bLoadingInput = FALSE;
}

CString SagePrepaymentSettleDlg::GetText(const CWnd& wnd) const {
    CString strText;
    wnd.GetWindowText(strText);
    return strText;
}

SagePrepaymentSettleInputDto SagePrepaymentSettleDlg::CollectInput() const {
    SagePrepaymentSettleInputDto input;
    input.strOrderNo = GetText(m_wndOrderNo);
    input.strItemName = GetText(m_wndItemName);
    input.strQuantity = GetText(m_wndQuantity);
    input.strUnit = GetText(m_wndUnit);
    input.strUnitPrice = GetText(m_wndUnitPrice);
    input.strSettleDate = GetText(m_wndDate);
    input.strMemo = GetText(m_wndMemo);
    return input;
}

int SagePrepaymentSettleDlg::LayoutRow(CSageLabel& wndLabel, CWnd& wndField, int nTop, int nHeight) {
    int nFieldLeft = SAGE_MARGIN + SAGE_PREPAYMENT_DLG_LABEL_WIDTH + SAGE_PREPAYMENT_DLG_LABEL_GAP;
    wndLabel.MoveWindow(SAGE_MARGIN, nTop, SAGE_PREPAYMENT_DLG_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    wndField.MoveWindow(nFieldLeft, nTop, SAGE_PREPAYMENT_SETTLE_DLG_WIDTH - SAGE_MARGIN - nFieldLeft, nHeight);
    return nTop + nHeight;
}

int SagePrepaymentSettleDlg::LayoutControls() {
    int nFieldLeft = SAGE_MARGIN + SAGE_PREPAYMENT_DLG_LABEL_WIDTH + SAGE_PREPAYMENT_DLG_LABEL_GAP;
    int nFieldWidth = SAGE_PREPAYMENT_SETTLE_DLG_WIDTH - SAGE_MARGIN - nFieldLeft;
    int nTop = GetContentTop() + SAGE_PREPAYMENT_DLG_PAD_TOP;
    nTop = LayoutRow(m_wndCustomerLabel, m_wndCustomer, nTop, SAGE_EDIT_HEIGHT) + SAGE_PREPAYMENT_DLG_ROW_GAP;
    nTop = LayoutRow(m_wndOrderNoLabel, m_wndOrderNo, nTop, SAGE_EDIT_HEIGHT) + SAGE_PREPAYMENT_DLG_HINT_GAP;
    m_wndOrderHint.MoveWindow(nFieldLeft, nTop, nFieldWidth, SAGE_PREPAYMENT_DLG_HINT_HEIGHT);
    nTop += SAGE_PREPAYMENT_DLG_HINT_HEIGHT + SAGE_PREPAYMENT_DLG_ROW_GAP;
    nTop = LayoutRow(m_wndItemNameLabel, m_wndItemName, nTop, SAGE_PREPAYMENT_DLG_ITEM_NAME_HEIGHT) + SAGE_PREPAYMENT_DLG_ROW_GAP;
    m_wndQuantityLabel.MoveWindow(SAGE_MARGIN, nTop, SAGE_PREPAYMENT_DLG_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    m_wndQuantity.MoveWindow(nFieldLeft, nTop, SAGE_PREPAYMENT_DLG_QUANTITY_WIDTH, SAGE_EDIT_HEIGHT);
    m_wndUnit.MoveWindow(nFieldLeft + SAGE_PREPAYMENT_DLG_QUANTITY_WIDTH + SAGE_PREPAYMENT_DLG_FIELD_GAP, nTop,
                         SAGE_PREPAYMENT_DLG_UNIT_WIDTH, SAGE_EDIT_HEIGHT);
    m_wndUnit.ApplyFieldHeight();
    m_wndUnit.SetEditSel(-1, 0);
    nTop += SAGE_EDIT_HEIGHT + SAGE_PREPAYMENT_DLG_ROW_GAP;
    nTop = LayoutRow(m_wndUnitPriceLabel, m_wndUnitPrice, nTop, SAGE_EDIT_HEIGHT) + SAGE_PREPAYMENT_DLG_ROW_GAP;
    m_wndAmounts.MoveWindow(SAGE_MARGIN, nTop, SAGE_PREPAYMENT_SETTLE_DLG_WIDTH - SAGE_MARGIN * 2, SAGE_PREPAYMENT_DLG_AMOUNT_HEIGHT);
    nTop += SAGE_PREPAYMENT_DLG_AMOUNT_HEIGHT + SAGE_PREPAYMENT_DLG_ROW_GAP;
    nTop = LayoutRow(m_wndDateLabel, m_wndDate, nTop, SAGE_EDIT_HEIGHT) + SAGE_PREPAYMENT_DLG_ROW_GAP;
    nTop = LayoutRow(m_wndMemoLabel, m_wndMemo, nTop, SAGE_EDIT_HEIGHT) + SAGE_PREPAYMENT_DLG_ROW_GAP;
    for (CSageEdit* pEdit : { &m_wndOrderNo, &m_wndItemName, &m_wndQuantity, &m_wndUnitPrice, &m_wndDate, &m_wndMemo })
        pEdit->ApplyTextInset();
    m_wndError.MoveWindow(SAGE_MARGIN, nTop, SAGE_PREPAYMENT_SETTLE_DLG_WIDTH - SAGE_MARGIN * 2, SAGE_PREPAYMENT_DLG_ERROR_HEIGHT);
    nTop += SAGE_PREPAYMENT_DLG_ERROR_HEIGHT + SAGE_PREPAYMENT_DLG_ERROR_GAP;
    int nRight = SAGE_PREPAYMENT_SETTLE_DLG_WIDTH - SAGE_MARGIN;
    m_wndSaveBtn.MoveWindow(nRight - SAGE_PREPAYMENT_DLG_BUTTON_WIDTH, nTop, SAGE_PREPAYMENT_DLG_BUTTON_WIDTH, SAGE_BUTTON_HEIGHT);
    m_wndCancelBtn.MoveWindow(nRight - SAGE_PREPAYMENT_DLG_BUTTON_WIDTH * 2 - SAGE_PREPAYMENT_DLG_BUTTON_GAP, nTop,
                              SAGE_PREPAYMENT_DLG_BUTTON_WIDTH, SAGE_BUTTON_HEIGHT);
    return nTop + SAGE_BUTTON_HEIGHT + SAGE_MARGIN;
}

void SagePrepaymentSettleDlg::RefreshAmounts() {
    SageMoney nSupply = 0;
    SageMoney nVat = 0;
    SageMoney nTotal = 0;
    BOOL bHasAmounts = SagePrepaymentEditor::CalcSettleAmounts(GetText(m_wndQuantity), GetText(m_wndUnitPrice), nSupply, nVat, nTotal);
    LPCWSTR arrLabels[SAGE_PREPAYMENT_AMOUNT_COUNT] = { SAGE_UI_PREPAYMENT_DLG_SUPPLY, SAGE_UI_PREPAYMENT_DLG_VAT, SAGE_UI_PREPAYMENT_DLG_TOTAL };
    SageMoney arrValues[SAGE_PREPAYMENT_AMOUNT_COUNT] = { nSupply, nVat, nTotal };
    std::vector<SageSummaryBarItem> arrItems(SAGE_PREPAYMENT_AMOUNT_COUNT);
    for (int i = 0; i < SAGE_PREPAYMENT_AMOUNT_COUNT; ++i) {
        arrItems[i].strLabel = arrLabels[i];
        if (bHasAmounts) {
            arrItems[i].strValue = SageLedgerFormatter::FormatMoney(arrValues[i]);
            arrItems[i].strUnit = SAGE_UI_PREPAYMENT_WON_UNIT;
        }
    }
    m_wndAmounts.SetItems(arrItems);
}

void SagePrepaymentSettleDlg::ClearErrors() {
    for (CSageEdit* pEdit : { &m_wndOrderNo, &m_wndItemName, &m_wndQuantity, &m_wndUnitPrice, &m_wndDate, &m_wndMemo })
        pEdit->SetState(SAGE_EDIT_NORMAL);
    if (m_wndError.HasMessage())
        m_wndError.ClearMessage();
}

void SagePrepaymentSettleDlg::OnFieldChanged() {
    if (!m_bLoadingInput)
        ClearErrors();
}

void SagePrepaymentSettleDlg::OnAmountChanged() {
    if (m_bLoadingInput)
        return;
    ClearErrors();
    RefreshAmounts();
}

void SagePrepaymentSettleDlg::ShowFieldError(SagePrepaymentInputField nField, const CString& strError) {
    m_wndError.SetMessage(strError, SAGE_INLINE_ERROR);
    CSageEdit* pEdit = (nField == SAGE_PREPAYMENT_INPUT_ITEM_NAME) ? &m_wndItemName
        : (nField == SAGE_PREPAYMENT_INPUT_QUANTITY) ? &m_wndQuantity
        : (nField == SAGE_PREPAYMENT_INPUT_UNIT_PRICE) ? &m_wndUnitPrice
        : (nField == SAGE_PREPAYMENT_INPUT_SETTLE_DATE) ? &m_wndDate : NULL;
    if (pEdit == NULL)
        return;
    pEdit->SetState(SAGE_EDIT_ERROR);
    pEdit->SetFocus();
    pEdit->SetSel(0, -1);
}

void SagePrepaymentSettleDlg::OnOrderNoChanged() {
    if (m_bLoadingInput)
        return;
    ClearErrors();
    UpdateSuggest();
}

void SagePrepaymentSettleDlg::OnOrderNoKillFocus() {
    HideSuggest();
}

void SagePrepaymentSettleDlg::UpdateSuggest() {
    CString strInput = GetText(m_wndOrderNo);
    SagePrepaymentEditor::FindOrderMatches(m_sources.arrSearchKeys, strInput, m_arrSuggestTerms, m_arrSuggestMatches);
    if (m_arrSuggestMatches.empty()) {
        HideSuggest();
        return;
    }
    strInput.Trim();
    CString strCaption;
    strCaption.Format(SAGE_UI_PREPAYMENT_SUGGEST_CAPTION_FORMAT,
                      SageLedgerFormatter::FormatInteger(static_cast<__int64>(m_sources.arrCandidates.size())).GetString(),
                      strInput.GetString(),
                      SageLedgerFormatter::FormatInteger(static_cast<__int64>(m_arrSuggestMatches.size())).GetString());
    m_wndSuggest.SetHeader(strCaption, SAGE_UI_PREPAYMENT_DLG_QUANTITY, SAGE_UI_PREPAYMENT_DLG_UNIT_PRICE);
    m_wndSuggest.SetRowCount(static_cast<int>(m_arrSuggestMatches.size()));
    CRect rectEdit;
    m_wndOrderNo.GetWindowRect(&rectEdit);
    ScreenToClient(&rectEdit);
    int nHeight = CSageSuggestList::CalcHeight(m_wndSuggest.GetRowCount());
    m_wndSuggest.SetWindowPos(&CWnd::wndTop, rectEdit.left, rectEdit.bottom, rectEdit.Width(), nHeight, SWP_SHOWWINDOW | SWP_NOACTIVATE);
    m_wndSuggest.Invalidate(FALSE);
}

void SagePrepaymentSettleDlg::HideSuggest() {
    if (IsSuggestVisible())
        m_wndSuggest.ShowWindow(SW_HIDE);
}

BOOL SagePrepaymentSettleDlg::IsSuggestVisible() const {
    return (::IsWindow(m_wndSuggest.GetSafeHwnd()) && m_wndSuggest.IsWindowVisible()) ? TRUE : FALSE;
}

BOOL SagePrepaymentSettleDlg::HandleSuggestKey(UINT nKey) {
    switch (nKey) {
    case VK_DOWN:   m_wndSuggest.MoveSelection(1); return TRUE;
    case VK_UP:     m_wndSuggest.MoveSelection(-1); return TRUE;
    case VK_NEXT:   m_wndSuggest.MoveSelection(SAGE_SUGGEST_MAX_VISIBLE_ROWS); return TRUE;
    case VK_PRIOR:  m_wndSuggest.MoveSelection(-SAGE_SUGGEST_MAX_VISIBLE_ROWS); return TRUE;
    case VK_RETURN: ChooseSuggest(m_wndSuggest.GetSelectedIndex()); return TRUE;
    case VK_ESCAPE: HideSuggest(); return TRUE;
    default:        return FALSE;
    }
}

BOOL SagePrepaymentSettleDlg::PreTranslateMessage(MSG* pMsg) {
    if (pMsg != NULL && pMsg->message == WM_KEYDOWN && pMsg->hwnd == m_wndOrderNo.GetSafeHwnd() && IsSuggestVisible()
        && HandleSuggestKey(static_cast<UINT>(pMsg->wParam)))
        return TRUE;
    return SageFramelessDialog::PreTranslateMessage(pMsg);
}

void SagePrepaymentSettleDlg::ChooseSuggest(int nIndex) {
    if (nIndex < 0 || nIndex >= static_cast<int>(m_arrSuggestMatches.size()))
        return;
    HideSuggest();
    SagePrepaymentSettleInputDto input = CollectInput();
    SagePrepaymentEditor::ApplyOrderCandidate(m_sources.arrCandidates[m_arrSuggestMatches[nIndex]], input);
    LoadInput(input);
    RefreshAmounts();
    m_wndQuantity.SetFocus();
    m_wndQuantity.SetSel(0, -1);
}

LRESULT SagePrepaymentSettleDlg::OnSuggestChosen(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    ChooseSuggest(static_cast<int>(wParam));
    return 0;
}

BOOL SagePrepaymentSettleDlg::FindSuggestRow(int nIndex, SageSuggestRow& row) const {
    if (nIndex < 0 || nIndex >= static_cast<int>(m_arrSuggestMatches.size()))
        return FALSE;
    const SagePrepaymentOrderCandidateDto& candidate = m_sources.arrCandidates[m_arrSuggestMatches[nIndex]];
    row.strText = SagePrepaymentEditor::FormatOrderCandidate(candidate);
    SageOrderPriceSuggest::BuildBoldMask(row.strText, m_arrSuggestTerms, row.arrBold);
    CString strQuantity = FormatSuggestNumber(candidate.quantity, FALSE);
    row.strFirstValue = strQuantity;
    if (!candidate.strUnit.IsEmpty())
        row.strFirstValue.Format(SAGE_UI_PREPAYMENT_SUGGEST_QUANTITY_FORMAT, strQuantity.GetString(), candidate.strUnit.GetString());
    row.strSecondValue = FormatSuggestNumber(candidate.unitPrice, TRUE);
    return TRUE;
}

void SagePrepaymentSettleDlg::OnOK() {
    if (IsSuggestVisible()) {
        ChooseSuggest(m_wndSuggest.GetSelectedIndex());
        return;
    }
    SagePrepaymentInputField nField = SAGE_PREPAYMENT_INPUT_NONE;
    CString strError;
    if (!SagePrepaymentEditor::ApplySettleInput(CollectInput(), m_strStoredDate, m_settle, nField, strError)) {
        ShowFieldError(nField, strError);
        return;
    }
    CDialog::OnOK();
}

HBRUSH SagePrepaymentSettleDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    HBRUSH hBrush = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)) || pWnd->IsKindOf(RUNTIME_CLASS(CSageEdit)))
        return hBrush;
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    pDC->SetBkColor(SAGE_COLOR_PANEL);
    return m_brushBackground;
}
