#include "pch.h"
#include "app/ui/panels/SagePriceDetailPanel.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"

namespace {

const LPCWSTR g_arrFieldLabels[SAGE_PRICE_FIELD_COUNT] = {
    SAGE_UI_PRICE_FIELD_NAME, SAGE_UI_PRICE_FIELD_SALE, SAGE_UI_PRICE_FIELD_COST,
    SAGE_UI_PRICE_FIELD_STOCK, SAGE_UI_PRICE_FIELD_LEAD_TIME, SAGE_UI_PRICE_FIELD_EXPECTED_DATE
};

int GetStockPillIndex(SagePriceStock nStock) {
    if (nStock == SAGE_PRICE_STOCK_YES)
        return SAGE_PRICE_DETAIL_PILL_YES;
    if (nStock == SAGE_PRICE_STOCK_NO)
        return SAGE_PRICE_DETAIL_PILL_NO;
    return SAGE_PRICE_DETAIL_PILL_UNKNOWN;
}

SagePriceStock GetStockFromPill(int nIndex) {
    if (nIndex == SAGE_PRICE_DETAIL_PILL_YES)
        return SAGE_PRICE_STOCK_YES;
    if (nIndex == SAGE_PRICE_DETAIL_PILL_NO)
        return SAGE_PRICE_STOCK_NO;
    return SAGE_PRICE_STOCK_UNKNOWN;
}

CString GetEditText(const CWnd& wnd) {
    CString strText;
    wnd.GetWindowText(strText);
    return strText;
}

}

BEGIN_MESSAGE_MAP(SagePriceDetailPanel, CWnd)
    ON_WM_CREATE()
    ON_WM_ERASEBKGND()
    ON_WM_CTLCOLOR()
    ON_EN_CHANGE(ID_SAGE_PRICE_DETAIL_NAME, &SagePriceDetailPanel::OnFieldChanged)
    ON_EN_CHANGE(ID_SAGE_PRICE_DETAIL_SALE, &SagePriceDetailPanel::OnFieldChanged)
    ON_EN_CHANGE(ID_SAGE_PRICE_DETAIL_COST, &SagePriceDetailPanel::OnFieldChanged)
    ON_EN_CHANGE(ID_SAGE_PRICE_DETAIL_LEAD_TIME, &SagePriceDetailPanel::OnFieldChanged)
    ON_EN_CHANGE(ID_SAGE_PRICE_DETAIL_EXPECTED_DATE, &SagePriceDetailPanel::OnFieldChanged)
    ON_COMMAND(ID_SAGE_PRICE_DETAIL_STOCK_CMD, &SagePriceDetailPanel::OnStockPill)
    ON_BN_CLICKED(ID_SAGE_PRICE_DETAIL_REVERT, &SagePriceDetailPanel::OnRevert)
    ON_BN_CLICKED(ID_SAGE_PRICE_DETAIL_SAVE, &SagePriceDetailPanel::OnSave)
END_MESSAGE_MAP()

SagePriceDetailPanel::SagePriceDetailPanel()
    : m_bEditing(FALSE)
    , m_bApplying(FALSE)
    , m_bBusy(FALSE)
    , m_nEditingId(0)
    , m_nRowNumber(0) {
}

BOOL SagePriceDetailPanel::Create(CWnd* pParent, UINT nId) {
    CRect rectEmpty(0, 0, 0, 0);
    return CWnd::CreateEx(0, AfxRegisterWndClass(0), NULL, WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, rectEmpty, pParent, nId);
}

int SagePriceDetailPanel::OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;
    CreateFieldControls();
    CreateFooterControls();
    ShowNothing();
    return 0;
}

void SagePriceDetailPanel::CreateFieldControls() {
    CRect r(0, 0, 0, 0);
    CFont* pFont = SageUiResources::GetFont(SAGE_FONT_CONTENT);
    m_wndTitle.Create(SAGE_UI_PRICE_DETAIL_TITLE, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndTitle.SetFontRole(SAGE_FONT_HEADER);
    m_wndCaption.Create(L"", WS_CHILD | WS_VISIBLE | SS_RIGHT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndCaption.SetFontRole(SAGE_FONT_CAPTION);
    m_wndCaption.SetTextColorRole(SAGE_TEXT_SECONDARY);
    for (int i = 0; i < SAGE_PRICE_FIELD_COUNT; ++i) {
        m_wndLabels[i].Create(g_arrFieldLabels[i], WS_CHILD | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
        m_wndLabels[i].SetFontRole(SAGE_FONT_CONTENT);
        m_wndLabels[i].SetTextColorRole(SAGE_TEXT_MUTED);
        m_wndLabels[i].SetBackgroundRole(SAGE_BG_PANEL);
    }
    for (CSageLabel* pUnit : { &m_wndSaleUnit, &m_wndCostUnit }) {
        pUnit->Create(SAGE_UI_PRICE_UNIT_WON, WS_CHILD | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
        pUnit->SetFontRole(SAGE_FONT_CONTENT);
        pUnit->SetTextColorRole(SAGE_TEXT_SECONDARY);
    }
    for (CSageLabel* pLabel : { &m_wndTitle, &m_wndCaption, &m_wndSaleUnit, &m_wndCostUnit })
        pLabel->SetBackgroundRole(SAGE_BG_PANEL);

    m_wndName.Create(WS_CHILD | WS_TABSTOP | ES_MULTILINE | ES_AUTOVSCROLL, r, this, ID_SAGE_PRICE_DETAIL_NAME);
    m_wndSale.Create(WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL | ES_RIGHT, r, this, ID_SAGE_PRICE_DETAIL_SALE);
    m_wndCost.Create(WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL | ES_RIGHT, r, this, ID_SAGE_PRICE_DETAIL_COST);
    m_wndLeadTime.Create(WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, r, this, ID_SAGE_PRICE_DETAIL_LEAD_TIME);
    m_wndExpectedDate.Create(WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, r, this, ID_SAGE_PRICE_DETAIL_EXPECTED_DATE);
    for (CSageEdit* pEdit : { &m_wndName, &m_wndSale, &m_wndCost, &m_wndLeadTime, &m_wndExpectedDate }) {
        pEdit->SetFont(pFont);
        pEdit->ApplyTextInset();
    }
    m_wndStockPills.Create(L"", WS_CHILD | SS_OWNERDRAW | SS_NOTIFY, r, this, ID_SAGE_PRICE_DETAIL_STOCK);
    m_wndStockPills.SetCommand(ID_SAGE_PRICE_DETAIL_STOCK_CMD);
    m_wndStockPills.SetFont(pFont);
    std::vector<CString> arrStock;
    arrStock.push_back(SAGE_UI_PRICE_STOCK_YES);
    arrStock.push_back(SAGE_UI_PRICE_STOCK_NO);
    arrStock.push_back(SAGE_UI_PRICE_STOCK_UNKNOWN);
    m_wndStockPills.SetLabels(arrStock);

    m_wndEmpty.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_PRICE_DETAIL_EMPTY);
    m_wndEmpty.SetContent(SAGE_UI_PRICE_DETAIL_EMPTY_TITLE, SAGE_UI_PRICE_DETAIL_EMPTY_DESC);
}

void SagePriceDetailPanel::CreateFooterControls() {
    CRect r(0, 0, 0, 0);
    CFont* pFont = SageUiResources::GetFont(SAGE_FONT_CONTENT);
    for (int i = 0; i < SAGE_PRICE_DETAIL_ERROR_LINES; ++i) {
        m_wndErrors[i].Create(L"", WS_CHILD | SS_OWNERDRAW, r, this);
        m_wndErrors[i].SetBackgroundRole(SAGE_BG_PANEL);
    }
    m_wndRevertBtn.Create(SAGE_UI_PRICE_REVERT, WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, r, this, ID_SAGE_PRICE_DETAIL_REVERT);
    m_wndRevertBtn.SetVariant(SAGE_BUTTON_GHOST);
    m_wndRevertBtn.SetIcon(SAGE_BUTTON_ICON_RESET);
    m_wndSaveBtn.Create(SAGE_UI_PRICE_SAVE, WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, r, this, ID_SAGE_PRICE_DETAIL_SAVE);
    m_wndSaveBtn.SetVariant(SAGE_BUTTON_PRIMARY);
    m_wndRevertBtn.SetFont(pFont);
    m_wndSaveBtn.SetFont(pFont);
}

int SagePriceDetailPanel::MeasureText(const CString& strText, SageFontRole nFont) {
    CClientDC dc(this);
    CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(nFont));
    int nWidth = dc.GetTextExtent(strText).cx;
    dc.SelectObject(pOldFont);
    return nWidth;
}

void SagePriceDetailPanel::Layout(const CRect& rectPanel) {
    MoveWindow(rectPanel);
    CRect rectClient;
    GetClientRect(&rectClient);
    CRect rectInner(rectClient);
    rectInner.DeflateRect(SAGE_BORDER_THICKNESS, SAGE_BORDER_THICKNESS);
    int nHeaderBottom = rectInner.top + SAGE_CARD_HEADER_HEIGHT - SAGE_BORDER_THICKNESS;
    m_rectHeaderLine.SetRect(rectInner.left, nHeaderBottom, rectInner.right, nHeaderBottom + SAGE_BORDER_THICKNESS);
    int nLeft = rectInner.left + SAGE_PRICE_DETAIL_PAD;
    int nRight = rectInner.right - SAGE_PRICE_DETAIL_PAD;
    int nTitleWidth = MeasureText(SAGE_UI_PRICE_DETAIL_TITLE, SAGE_FONT_HEADER);
    m_wndTitle.MoveWindow(nLeft, rectInner.top, nTitleWidth, nHeaderBottom - rectInner.top);
    m_wndCaption.MoveWindow(nLeft + nTitleWidth, rectInner.top, nRight - nLeft - nTitleWidth, nHeaderBottom - rectInner.top);
    CRect rectFooter(rectInner.left, rectInner.bottom - SAGE_ORDER_FOOTER_HEIGHT, rectInner.right, rectInner.bottom);
    m_rectFooterLine.SetRect(rectFooter.left, rectFooter.top, rectFooter.right, rectFooter.top + SAGE_BORDER_THICKNESS);
    CRect rectBody(rectInner.left, m_rectHeaderLine.bottom, rectInner.right, rectFooter.top);
    m_wndEmpty.MoveWindow(rectInner.left, m_rectHeaderLine.bottom, rectInner.Width(), rectInner.bottom - m_rectHeaderLine.bottom);
    rectBody.DeflateRect(SAGE_PRICE_DETAIL_PAD, SAGE_PRICE_DETAIL_PAD);
    LayoutFields(rectBody);
    LayoutFooter(rectFooter);
    Invalidate();
}

void SagePriceDetailPanel::LayoutFields(const CRect& rectBody) {
    int nFieldLeft = rectBody.left + SAGE_PRICE_DETAIL_LABEL_WIDTH + SAGE_PRICE_DETAIL_LABEL_GAP;
    int nUnitWidth = MeasureText(SAGE_UI_PRICE_UNIT_WON, SAGE_FONT_CONTENT);
    int nTop = rectBody.top;
    m_wndLabels[SAGE_PRICE_FIELD_NAME].MoveWindow(rectBody.left, nTop, SAGE_PRICE_DETAIL_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    m_wndName.MoveWindow(nFieldLeft, nTop, rectBody.right - nFieldLeft, SAGE_PRICE_DETAIL_NAME_HEIGHT);
    m_wndName.ApplyTextInset();
    nTop += SAGE_PRICE_DETAIL_NAME_HEIGHT + SAGE_PRICE_DETAIL_ROW_GAP;
    CSageEdit* arrMoney[] = { &m_wndSale, &m_wndCost };
    CSageLabel* arrUnits[] = { &m_wndSaleUnit, &m_wndCostUnit };
    int arrMoneyFields[] = { SAGE_PRICE_FIELD_SALE, SAGE_PRICE_FIELD_COST };
    for (size_t i = 0; i < sizeof(arrMoney) / sizeof(arrMoney[0]); ++i) {
        m_wndLabels[arrMoneyFields[i]].MoveWindow(rectBody.left, nTop, SAGE_PRICE_DETAIL_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
        int nEditRight = rectBody.right - nUnitWidth - SAGE_PRICE_DETAIL_UNIT_GAP;
        arrMoney[i]->MoveWindow(nFieldLeft, nTop, nEditRight - nFieldLeft, SAGE_EDIT_HEIGHT);
        arrMoney[i]->ApplyTextInset();
        arrUnits[i]->MoveWindow(rectBody.right - nUnitWidth, nTop, nUnitWidth, SAGE_EDIT_HEIGHT);
        nTop += SAGE_EDIT_HEIGHT + SAGE_PRICE_DETAIL_ROW_GAP;
    }
    m_wndLabels[SAGE_PRICE_FIELD_STOCK].MoveWindow(rectBody.left, nTop, SAGE_PRICE_DETAIL_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    m_wndStockPills.MoveWindow(nFieldLeft, nTop + (SAGE_EDIT_HEIGHT - SAGE_LEDGER_PILL_HEIGHT) / 2,
                               rectBody.right - nFieldLeft, SAGE_LEDGER_PILL_HEIGHT);
    nTop += SAGE_EDIT_HEIGHT + SAGE_PRICE_DETAIL_ROW_GAP;
    m_wndLabels[SAGE_PRICE_FIELD_LEAD_TIME].MoveWindow(rectBody.left, nTop, SAGE_PRICE_DETAIL_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    m_wndLeadTime.MoveWindow(nFieldLeft, nTop, rectBody.right - nFieldLeft, SAGE_EDIT_HEIGHT);
    m_wndLeadTime.ApplyTextInset();
    nTop += SAGE_EDIT_HEIGHT + SAGE_PRICE_DETAIL_ROW_GAP;
    m_wndLabels[SAGE_PRICE_FIELD_EXPECTED_DATE].MoveWindow(rectBody.left, nTop, SAGE_PRICE_DETAIL_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    m_wndExpectedDate.MoveWindow(nFieldLeft, nTop, rectBody.right - nFieldLeft, SAGE_EDIT_HEIGHT);
    m_wndExpectedDate.ApplyTextInset();
    int nErrorTop = rectBody.bottom - SAGE_PRICE_DETAIL_ERROR_HEIGHT * SAGE_PRICE_DETAIL_ERROR_LINES;
    for (int i = 0; i < SAGE_PRICE_DETAIL_ERROR_LINES; ++i)
        m_wndErrors[i].MoveWindow(rectBody.left, nErrorTop + i * SAGE_PRICE_DETAIL_ERROR_HEIGHT, rectBody.Width(), SAGE_PRICE_DETAIL_ERROR_HEIGHT);
}

void SagePriceDetailPanel::LayoutFooter(const CRect& rectFooter) {
    int nRight = rectFooter.right - SAGE_PRICE_DETAIL_PAD;
    int nTop = rectFooter.top + (rectFooter.Height() - SAGE_CARD_ACTION_BUTTON_HEIGHT) / 2;
    m_wndSaveBtn.MoveWindow(nRight - SAGE_ORDER_SAVE_BUTTON_WIDTH, nTop, SAGE_ORDER_SAVE_BUTTON_WIDTH, SAGE_CARD_ACTION_BUTTON_HEIGHT);
    nRight -= SAGE_ORDER_SAVE_BUTTON_WIDTH + SAGE_PRICE_DETAIL_BUTTON_GAP;
    m_wndRevertBtn.MoveWindow(nRight - SAGE_PRICE_REVERT_BUTTON_WIDTH, nTop, SAGE_PRICE_REVERT_BUTTON_WIDTH, SAGE_CARD_ACTION_BUTTON_HEIGHT);
}

void SagePriceDetailPanel::ShowFields(BOOL bShow) {
    int nShow = bShow ? SW_SHOW : SW_HIDE;
    for (int i = 0; i < SAGE_PRICE_FIELD_COUNT; ++i)
        m_wndLabels[i].ShowWindow(nShow);
    CWnd* arrFields[] = { &m_wndName, &m_wndSale, &m_wndCost, &m_wndSaleUnit, &m_wndCostUnit,
                          &m_wndStockPills, &m_wndLeadTime, &m_wndExpectedDate, &m_wndRevertBtn, &m_wndSaveBtn };
    for (CWnd* pField : arrFields)
        pField->ShowWindow(nShow);
    for (int i = 0; i < SAGE_PRICE_DETAIL_ERROR_LINES; ++i)
        m_wndErrors[i].ShowWindow(nShow);
    m_wndEmpty.ShowWindow(bShow ? SW_HIDE : SW_SHOW);
}

void SagePriceDetailPanel::ApplyInput(const SagePriceInputDto& input) {
    m_bApplying = TRUE;
    m_wndName.SetWindowText(input.strItemName);
    m_wndSale.SetWindowText(input.strSalePrice);
    m_wndCost.SetWindowText(input.strCostPrice);
    m_wndStockPills.SetSelectedIndex(GetStockPillIndex(input.nStock));
    m_wndLeadTime.SetWindowText(input.strLeadTime);
    m_wndExpectedDate.SetWindowText(input.strExpectedDate);
    m_bApplying = FALSE;
}

void SagePriceDetailPanel::ShowItem(const SagePriceItemDto& item, int nRowNumber) {
    m_bEditing = TRUE;
    m_nEditingId = item.nId;
    m_nRowNumber = nRowNumber;
    m_original = SagePriceItemEditor::BuildInput(item);
    ApplyInput(m_original);
    ClearIssues();
    ShowFields(TRUE);
    UpdateEditState();
    Invalidate();
}

void SagePriceDetailPanel::ShowNew() {
    m_bEditing = TRUE;
    m_nEditingId = 0;
    m_nRowNumber = 0;
    m_original = SagePriceInputDto();
    ApplyInput(m_original);
    ClearIssues();
    ShowFields(TRUE);
    UpdateEditState();
    Invalidate();
}

void SagePriceDetailPanel::ShowNothing() {
    m_bEditing = FALSE;
    m_nEditingId = 0;
    m_nRowNumber = 0;
    m_original = SagePriceInputDto();
    m_wndCaption.SetWindowText(L"");
    ClearIssues();
    ShowFields(FALSE);
    Invalidate();
}

BOOL SagePriceDetailPanel::IsEditing() const {
    return m_bEditing;
}

BOOL SagePriceDetailPanel::IsDirty() const {
    if (!m_bEditing)
        return FALSE;
    return SagePriceItemEditor::IsSameInput(ReadInput(), m_original) ? FALSE : TRUE;
}

__int64 SagePriceDetailPanel::GetEditingId() const {
    return m_nEditingId;
}

SagePriceInputDto SagePriceDetailPanel::ReadInput() const {
    SagePriceInputDto input;
    input.strItemName = GetEditText(m_wndName);
    input.strSalePrice = GetEditText(m_wndSale);
    input.strCostPrice = GetEditText(m_wndCost);
    input.nStock = GetStockFromPill(m_wndStockPills.GetSelectedIndex());
    input.strLeadTime = GetEditText(m_wndLeadTime);
    input.strExpectedDate = GetEditText(m_wndExpectedDate);
    return input;
}

CSageEdit* SagePriceDetailPanel::FindFieldEdit(SagePriceInputField nField) {
    switch (nField) {
    case SAGE_PRICE_INPUT_NAME:          return &m_wndName;
    case SAGE_PRICE_INPUT_SALE:          return &m_wndSale;
    case SAGE_PRICE_INPUT_COST:          return &m_wndCost;
    case SAGE_PRICE_INPUT_EXPECTED_DATE: return &m_wndExpectedDate;
    default:                             return NULL;
    }
}

void SagePriceDetailPanel::ClearIssues() {
    for (CSageEdit* pEdit : { &m_wndName, &m_wndSale, &m_wndCost, &m_wndLeadTime, &m_wndExpectedDate })
        pEdit->SetState(SAGE_EDIT_NORMAL);
    for (int i = 0; i < SAGE_PRICE_DETAIL_ERROR_LINES; ++i)
        m_wndErrors[i].ClearMessage();
}

void SagePriceDetailPanel::ShowIssues(const std::vector<SagePriceIssueDto>& arrIssues) {
    ClearIssues();
    for (size_t i = 0; i < arrIssues.size(); ++i) {
        CSageEdit* pEdit = FindFieldEdit(arrIssues[i].nField);
        if (pEdit != NULL)
            pEdit->SetState(SAGE_EDIT_ERROR);
        if (i < static_cast<size_t>(SAGE_PRICE_DETAIL_ERROR_LINES))
            m_wndErrors[i].SetMessage(arrIssues[i].strText, SAGE_INLINE_ERROR);
    }
}

void SagePriceDetailPanel::ShowError(const CString& strError) {
    ClearIssues();
    m_wndErrors[0].SetMessage(strError, SAGE_INLINE_ERROR);
}

void SagePriceDetailPanel::SetBusy(BOOL bBusy) {
    m_bBusy = bBusy;
    UpdateEditState();
}

void SagePriceDetailPanel::FocusName() {
    m_wndName.SetFocus();
}

void SagePriceDetailPanel::UpdateEditState() {
    BOOL bDirty = IsDirty();
    CString strCaption;
    if (m_bEditing && m_nEditingId == 0)
        strCaption = SAGE_UI_PRICE_DETAIL_NEW;
    else if (m_bEditing)
        strCaption.Format(bDirty ? SAGE_UI_PRICE_DETAIL_ROW_EDITING_FORMAT : SAGE_UI_PRICE_DETAIL_ROW_FORMAT, m_nRowNumber);
    m_wndCaption.SetWindowText(strCaption);
    m_wndRevertBtn.EnableWindow((bDirty && !m_bBusy) ? TRUE : FALSE);
    m_wndSaveBtn.EnableWindow((m_bEditing && (bDirty || m_nEditingId == 0) && !m_bBusy) ? TRUE : FALSE);
}

void SagePriceDetailPanel::OnFieldChanged() {
    if (m_bApplying)
        return;
    ClearIssues();
    UpdateEditState();
}

void SagePriceDetailPanel::OnStockPill() {
    OnFieldChanged();
}

void SagePriceDetailPanel::OnRevert() {
    ApplyInput(m_original);
    ClearIssues();
    UpdateEditState();
}

void SagePriceDetailPanel::OnSave() {
    CWnd* pParent = GetParent();
    if (pParent != NULL)
        pParent->SendMessage(WM_SAGE_PRICE_SAVE_REQUESTED, 0, 0);
}

BOOL SagePriceDetailPanel::PreTranslateMessage(MSG* pMsg) {
    if (pMsg != NULL && pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_RETURN && pMsg->hwnd == m_wndName.GetSafeHwnd())
        return TRUE;
    return CWnd::PreTranslateMessage(pMsg);
}

BOOL SagePriceDetailPanel::OnEraseBkgnd(CDC* pDC) {
    CRect rectClient;
    GetClientRect(&rectClient);
    pDC->FillSolidRect(rectClient, SAGE_COLOR_PANEL);
    CBrush brushBorder(SAGE_COLOR_BORDER);
    pDC->FrameRect(rectClient, &brushBorder);
    pDC->FillSolidRect(m_rectHeaderLine, SAGE_COLOR_LIST_GRID);
    if (m_bEditing)
        pDC->FillSolidRect(m_rectFooterLine, SAGE_COLOR_LIST_GRID);
    return TRUE;
}

HBRUSH SagePriceDetailPanel::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    HBRUSH hBrush = CWnd::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)) || pWnd->IsKindOf(RUNTIME_CLASS(CSageEdit)))
        return hBrush;
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    pDC->SetBkColor(SAGE_COLOR_PANEL);
    return SageUiResources::GetBrush(SAGE_BG_PANEL);
}
