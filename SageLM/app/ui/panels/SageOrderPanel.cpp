#include "pch.h"
#include "app/ui/panels/SageOrderPanel.h"
#include "app/core/order/SageOrderEntry.h"
#include "app/core/order/SageOrderNumber.h"
#include "app/core/order/SageOrderPriceSuggest.h"
#include "app/core/ledger/SageLedgerDefine.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "app/common/SageIsoDate.h"
#include "app/ui/drawing/SageUiResources.h"
#include "app/ui/dialogs/SageMessageBoxDlg.h"
#include "SageDefine.h"

namespace {

const int g_arrTabColumns[] = {
    SAGE_ORDER_COL_ITEM_NAME, SAGE_ORDER_COL_QUANTITY, SAGE_ORDER_COL_UNIT, SAGE_ORDER_COL_UNIT_PRICE, SAGE_ORDER_COL_UNIT_COST
};

constexpr int SAGE_ORDER_TAB_COLUMN_COUNT = sizeof(g_arrTabColumns) / sizeof(g_arrTabColumns[0]);

enum SageOrderSummaryItem
{
    SAGE_ORDER_SUMMARY_ITEMS,
    SAGE_ORDER_SUMMARY_SUPPLY,
    SAGE_ORDER_SUMMARY_TAX,
    SAGE_ORDER_SUMMARY_TOTAL,
    SAGE_ORDER_SUMMARY_COUNT
};

SageGridColumnSpec MakeColumn(LPCWSTR pszLabel, int nWidth, UINT nAlign) {
    SageGridColumnSpec column;
    column.pszLabel = pszLabel;
    column.nWidth = nWidth;
    column.nAlign = nAlign;
    return column;
}

int GetFixedColumnsWidth() {
    return SAGE_ORDER_COL_NUMBER_WIDTH + SAGE_ORDER_COL_QUANTITY_WIDTH + SAGE_ORDER_COL_UNIT_WIDTH
        + SAGE_ORDER_COL_PRICE_WIDTH * 2 + SAGE_ORDER_COL_SUPPLY_WIDTH + SAGE_ORDER_COL_ORDER_NO_WIDTH
        + SAGE_ORDER_COL_DELETE_WIDTH;
}

BOOL IsNumberColumn(int nColumn) {
    return (nColumn == SAGE_ORDER_COL_QUANTITY || nColumn == SAGE_ORDER_COL_UNIT_PRICE
        || nColumn == SAGE_ORDER_COL_UNIT_COST) ? TRUE : FALSE;
}

}

BEGIN_MESSAGE_MAP(SageOrderPanel, CWnd)
    ON_WM_CREATE()
    ON_WM_DESTROY()
    ON_WM_ERASEBKGND()
    ON_WM_CTLCOLOR()
    ON_MESSAGE(WM_SAGE_ORDER_PREPARED, &SageOrderPanel::OnPrepared)
    ON_MESSAGE(WM_SAGE_ORDER_SAVED, &SageOrderPanel::OnSaved)
    ON_MESSAGE(WM_SAGE_GRID_CELL_CLICKED, &SageOrderPanel::OnGridCellClicked)
    ON_MESSAGE(WM_SAGE_GRID_VISIBLE_ROWS_CHANGED, &SageOrderPanel::OnGridVisibleRowsChanged)
    ON_CBN_SELCHANGE(ID_SAGE_ORDER_COMPANY, &SageOrderPanel::OnCompanyChanged)
    ON_CBN_EDITCHANGE(ID_SAGE_ORDER_COMPANY, &SageOrderPanel::OnCompanyChanged)
    ON_EN_CHANGE(ID_SAGE_ORDER_DATE, &SageOrderPanel::OnDateChanged)
    ON_EN_CHANGE(ID_SAGE_ORDER_PREFIX, &SageOrderPanel::OnPrefixChanged)
    ON_EN_CHANGE(ID_SAGE_ORDER_CELL_EDIT, &SageOrderPanel::OnCellEditChanged)
    ON_MESSAGE(WM_SAGE_SUGGEST_CHOSEN, &SageOrderPanel::OnSuggestChosen)
    ON_EN_KILLFOCUS(ID_SAGE_ORDER_CELL_EDIT, &SageOrderPanel::CommitEdit)
    ON_BN_CLICKED(ID_SAGE_ORDER_ADD_LINE, &SageOrderPanel::OnAddLine)
    ON_COMMAND(ID_SAGE_ORDER_EMPTY_CMD, &SageOrderPanel::OnAddLine)
    ON_BN_CLICKED(ID_SAGE_ORDER_RESET, &SageOrderPanel::OnReset)
    ON_BN_CLICKED(ID_SAGE_ORDER_SAVE, &SageOrderPanel::OnSave)
END_MESSAGE_MAP()

SageOrderPanel::SageOrderPanel()
    : m_bActivated(FALSE)
    , m_bSaving(FALSE)
    , m_bPrefixEdited(FALSE)
    , m_bSettingPrefix(FALSE)
    , m_nEditRow(SAGE_GRID_NO_ROW)
    , m_nEditColumn(SAGE_GRID_NO_COLUMN)
    , m_bSettingCellText(FALSE)
    , m_bLeavePending(FALSE)
    , m_bLeaveClosing(FALSE)
    , m_nLeaveTarget(SAGE_SIDEBAR_ACTION_NONE) {
}

BOOL SageOrderPanel::Create(CWnd* pParent, UINT nId) {
    CRect rectEmpty(0, 0, 0, 0);
    return CWnd::CreateEx(0, AfxRegisterWndClass(0), NULL, WS_CHILD | WS_CLIPCHILDREN, rectEmpty, pParent, nId);
}

int SageOrderPanel::OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;
    CreateInfoControls();
    CreateItemControls();
    ConfigureGrid();
    return 0;
}

void SageOrderPanel::OnDestroy() {
    m_loader.WaitForIdle();
    CWnd::OnDestroy();
}

CSageLabel& SageOrderPanel::AddLabel(CSageLabel& wndLabel, LPCWSTR pszText, SageFontRole nFont, SageTextRole nTextRole) {
    CRect rectEmpty(0, 0, 0, 0);
    wndLabel.Create(pszText, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, rectEmpty, this);
    wndLabel.SetFontRole(nFont);
    wndLabel.SetTextColorRole(nTextRole);
    wndLabel.SetBackgroundRole(SAGE_BG_PANEL);
    return wndLabel;
}

void SageOrderPanel::CreateInfoControls() {
    CRect r(0, 0, 0, 0);
    CFont* pFont = SageUiResources::GetFont(SAGE_FONT_CONTENT);
    AddLabel(m_wndInfoTitle, SAGE_UI_ORDER_INFO_TITLE, SAGE_FONT_HEADER, SAGE_TEXT_DEFAULT);
    AddLabel(m_wndCompanyLabel, SAGE_UI_ORDER_LABEL_COMPANY, SAGE_FONT_CONTENT, SAGE_TEXT_MUTED);
    AddLabel(m_wndProfessorLabel, SAGE_UI_ORDER_LABEL_PROFESSOR, SAGE_FONT_CONTENT, SAGE_TEXT_MUTED);
    AddLabel(m_wndDateLabel, SAGE_UI_ORDER_LABEL_DATE, SAGE_FONT_CONTENT, SAGE_TEXT_MUTED);
    AddLabel(m_wndPrefixLabel, SAGE_UI_ORDER_LABEL_PREFIX, SAGE_FONT_CONTENT, SAGE_TEXT_MUTED);
    AddLabel(m_wndPrefixHint, SAGE_UI_ORDER_PREFIX_HINT, SAGE_FONT_CAPTION, SAGE_TEXT_SECONDARY);
    AddLabel(m_wndMemoLabel, SAGE_UI_ORDER_LABEL_MEMO, SAGE_FONT_CONTENT, SAGE_TEXT_MUTED);

    for (CSageComboBox* pCombo : { &m_wndCompany, &m_wndProfessor }) {
        UINT nId = (pCombo == &m_wndCompany) ? ID_SAGE_ORDER_COMPANY : ID_SAGE_ORDER_PROFESSOR;
        pCombo->Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWN | CBS_AUTOHSCROLL, r, this, nId);
        pCombo->SetFont(pFont);
        pCombo->SetFrameVisible(TRUE);
    }
    m_wndDate.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, r, this, ID_SAGE_ORDER_DATE);
    m_wndPrefix.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, r, this, ID_SAGE_ORDER_PREFIX);
    m_wndMemo.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, r, this, ID_SAGE_ORDER_MEMO);
    for (CSageEdit* pEdit : { &m_wndDate, &m_wndPrefix, &m_wndMemo }) {
        pEdit->SetFont(pFont);
        pEdit->ApplyTextInset();
    }
}

void SageOrderPanel::CreateItemControls() {
    CRect r(0, 0, 0, 0);
    CFont* pFont = SageUiResources::GetFont(SAGE_FONT_CONTENT);
    AddLabel(m_wndItemsTitle, SAGE_UI_ORDER_ITEMS_TITLE, SAGE_FONT_HEADER, SAGE_TEXT_DEFAULT);
    AddLabel(m_wndItemsHint, SAGE_UI_ORDER_ITEMS_HINT, SAGE_FONT_CAPTION, SAGE_TEXT_SECONDARY);
    AddLabel(m_wndStatusLabel, SAGE_UI_ORDER_SAVE_STATE_LABEL, SAGE_FONT_CONTENT, SAGE_TEXT_MUTED);

    m_wndAddLineBtn.Create(SAGE_UI_ORDER_ADD_LINE, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, r, this, ID_SAGE_ORDER_ADD_LINE);
    m_wndAddLineBtn.SetVariant(SAGE_BUTTON_SECONDARY);
    m_wndAddLineBtn.SetIcon(SAGE_BUTTON_ICON_ADD);
    m_wndGrid.Create(this, ID_SAGE_ORDER_GRID);
    m_wndGrid.ModifyStyle(0, WS_CLIPSIBLINGS);
    m_wndCellEdit.Create(WS_CHILD | ES_AUTOHSCROLL, r, this, ID_SAGE_ORDER_CELL_EDIT);
    m_wndCellEdit.SetFont(SageUiResources::GetFont(SAGE_FONT_LIST));
    m_wndCellEdit.ApplyTextInset();
    m_wndSuggest.Create(this, ID_SAGE_ORDER_SUGGEST);
    m_wndSuggest.SetDataSource(this);
    m_wndEmpty.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_ORDER_EMPTY);
    m_wndEmpty.SetContent(SAGE_UI_ORDER_EMPTY_TITLE, SAGE_UI_ORDER_EMPTY_DESC);
    m_wndEmpty.SetAction(SAGE_UI_ORDER_ADD_LINE, ID_SAGE_ORDER_EMPTY_CMD);
    m_wndSummary.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this, ID_SAGE_ORDER_SUMMARY);
    m_wndError.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this, ID_SAGE_ORDER_ERROR);
    m_wndError.SetBackgroundRole(SAGE_BG_PANEL);
    m_wndStatusPills.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW | SS_NOTIFY, r, this, ID_SAGE_ORDER_STATUS_PILLS);
    m_wndStatusPills.SetCommand(ID_SAGE_ORDER_STATUS_CMD);
    m_wndStatusPills.SetFont(pFont);
    std::vector<CString> arrStatus;
    arrStatus.push_back(SAGE_UI_LEDGER_STATUS_QUOTE);
    arrStatus.push_back(SAGE_UI_LEDGER_STATUS_CONFIRMED);
    m_wndStatusPills.SetLabels(arrStatus);
    m_wndStatusPills.SetSelectedIndex(SAGE_ORDER_STATUS_CONFIRMED_INDEX);
    m_wndResetBtn.Create(SAGE_UI_ORDER_RESET, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, r, this, ID_SAGE_ORDER_RESET);
    m_wndResetBtn.SetVariant(SAGE_BUTTON_GHOST);
    m_wndResetBtn.SetIcon(SAGE_BUTTON_ICON_RESET);
    m_wndSaveBtn.Create(SAGE_UI_ORDER_SAVE, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, r, this, ID_SAGE_ORDER_SAVE);
    m_wndSaveBtn.SetVariant(SAGE_BUTTON_PRIMARY);
    for (CSageButton* pButton : { &m_wndAddLineBtn, &m_wndResetBtn, &m_wndSaveBtn })
        pButton->SetFont(pFont);
}

void SageOrderPanel::ConfigureGrid() {
    m_wndGrid.SetGroupRowVisible(FALSE);
    m_wndGrid.SetDataSource(this);
}

int SageOrderPanel::MeasureText(const CString& strText, SageFontRole nFont) {
    CClientDC dc(this);
    CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(nFont));
    int nWidth = dc.GetTextExtent(strText).cx;
    dc.SelectObject(pOldFont);
    return nWidth;
}

int SageOrderPanel::LayoutLabeled(CSageLabel& wndLabel, CWnd& wndField, int nX, int nTop, int nWidth) {
    CString strLabel;
    wndLabel.GetWindowText(strLabel);
    int nLabelWidth = MeasureText(strLabel, SAGE_FONT_CONTENT);
    wndLabel.MoveWindow(nX, nTop, nLabelWidth, SAGE_EDIT_HEIGHT);
    nX += nLabelWidth + SAGE_ORDER_LABEL_GAP;
    wndField.MoveWindow(nX, nTop, nWidth, SAGE_EDIT_HEIGHT);
    return nX + nWidth + SAGE_ORDER_FIELD_GAP;
}

void SageOrderPanel::Layout(const CRect& rectPanel) {
    m_rectLayout = rectPanel;
    MoveWindow(rectPanel);
    CRect rectClient;
    GetClientRect(&rectClient);
    rectClient.DeflateRect(SAGE_CONTENT_PAD_X, SAGE_CONTENT_PAD_Y);
    m_rectInfoCard.SetRect(rectClient.left, rectClient.top, rectClient.right, rectClient.top + SAGE_ORDER_INFO_CARD_HEIGHT);
    m_rectItemCard.SetRect(rectClient.left, m_rectInfoCard.bottom + SAGE_CARD_GAP, rectClient.right, rectClient.bottom);
    LayoutInfoCard(m_rectInfoCard);
    LayoutItemCard(m_rectItemCard);
    Invalidate();
}

void SageOrderPanel::LayoutInfoCard(const CRect& rectCard) {
    int nLeft = rectCard.left + SAGE_CARD_PADDING;
    int nRight = rectCard.right - SAGE_CARD_PADDING;
    m_wndInfoTitle.MoveWindow(nLeft, rectCard.top + SAGE_BORDER_THICKNESS, nRight - nLeft, SAGE_CARD_HEADER_HEIGHT - SAGE_BORDER_THICKNESS);
    int nTop = rectCard.top + SAGE_CARD_HEADER_HEIGHT + SAGE_CARD_PADDING;
    int nX = LayoutLabeled(m_wndCompanyLabel, m_wndCompany, nLeft, nTop, SAGE_ORDER_COMPANY_WIDTH);
    m_wndCompany.ApplyFieldHeight();
    m_wndCompany.SetEditSel(-1, 0);
    nX = LayoutLabeled(m_wndProfessorLabel, m_wndProfessor, nX, nTop, SAGE_ORDER_PROFESSOR_WIDTH);
    m_wndProfessor.ApplyFieldHeight();
    m_wndProfessor.SetEditSel(-1, 0);
    nX = LayoutLabeled(m_wndDateLabel, m_wndDate, nX, nTop, SAGE_ORDER_DATE_WIDTH);
    nX = LayoutLabeled(m_wndPrefixLabel, m_wndPrefix, nX, nTop, SAGE_ORDER_PREFIX_WIDTH);
    int nHintWidth = MeasureText(SAGE_UI_ORDER_PREFIX_HINT, SAGE_FONT_CAPTION);
    m_wndPrefixHint.MoveWindow(nX - SAGE_ORDER_FIELD_GAP + SAGE_ORDER_LABEL_GAP, nTop, nHintWidth, SAGE_EDIT_HEIGHT);
    nX += nHintWidth + SAGE_ORDER_LABEL_GAP;
    int nMemoLabelWidth = MeasureText(SAGE_UI_ORDER_LABEL_MEMO, SAGE_FONT_CONTENT);
    int nMemoWidth = nRight - nX - nMemoLabelWidth - SAGE_ORDER_LABEL_GAP;
    LayoutLabeled(m_wndMemoLabel, m_wndMemo, nX, nTop, (nMemoWidth > 0) ? nMemoWidth : 0);
}

void SageOrderPanel::LayoutItemCard(const CRect& rectCard) {
    int nLeft = rectCard.left + SAGE_CARD_PADDING;
    int nRight = rectCard.right - SAGE_CARD_PADDING;
    m_wndItemsTitle.MoveWindow(nLeft, rectCard.top + SAGE_BORDER_THICKNESS, MeasureText(SAGE_UI_ORDER_ITEMS_TITLE, SAGE_FONT_HEADER),
                               SAGE_CARD_HEADER_HEIGHT - SAGE_BORDER_THICKNESS);
    int nButtonTop = rectCard.top + (SAGE_CARD_HEADER_HEIGHT - SAGE_BUTTON_HEIGHT) / 2;
    m_wndAddLineBtn.MoveWindow(nRight - SAGE_ORDER_ADD_BUTTON_WIDTH, nButtonTop, SAGE_ORDER_ADD_BUTTON_WIDTH, SAGE_BUTTON_HEIGHT);
    int nHintWidth = MeasureText(SAGE_UI_ORDER_ITEMS_HINT, SAGE_FONT_CAPTION);
    m_wndItemsHint.MoveWindow(nRight - SAGE_ORDER_ADD_BUTTON_WIDTH - SAGE_CARD_ROW_GAP - nHintWidth, rectCard.top + SAGE_BORDER_THICKNESS,
                              nHintWidth, SAGE_CARD_HEADER_HEIGHT - SAGE_BORDER_THICKNESS);

    m_rectFooter.SetRect(rectCard.left + SAGE_BORDER_THICKNESS, rectCard.bottom - SAGE_ORDER_FOOTER_HEIGHT,
                         rectCard.right - SAGE_BORDER_THICKNESS, rectCard.bottom - SAGE_BORDER_THICKNESS);
    CRect rectGrid(rectCard.left + SAGE_BORDER_THICKNESS, rectCard.top + SAGE_CARD_HEADER_HEIGHT + SAGE_BORDER_THICKNESS,
                   rectCard.right - SAGE_BORDER_THICKNESS, m_rectFooter.top);
    int nItemWidth = rectGrid.Width() - GetFixedColumnsWidth() - SAGE_SCROLLBAR_THICKNESS;
    if (nItemWidth < SAGE_ORDER_COL_ITEM_NAME_MIN_WIDTH)
        nItemWidth = SAGE_ORDER_COL_ITEM_NAME_MIN_WIDTH;
    std::vector<SageGridColumnSpec> arrColumns(SAGE_ORDER_COL_COUNT);
    arrColumns[SAGE_ORDER_COL_NUMBER] = MakeColumn(SAGE_UI_ORDER_COL_NUMBER, SAGE_ORDER_COL_NUMBER_WIDTH, DT_CENTER);
    arrColumns[SAGE_ORDER_COL_ITEM_NAME] = MakeColumn(SAGE_UI_ORDER_COL_ITEM_NAME, nItemWidth, DT_LEFT);
    arrColumns[SAGE_ORDER_COL_QUANTITY] = MakeColumn(SAGE_UI_ORDER_COL_QUANTITY, SAGE_ORDER_COL_QUANTITY_WIDTH, DT_RIGHT);
    arrColumns[SAGE_ORDER_COL_UNIT] = MakeColumn(SAGE_UI_ORDER_COL_UNIT, SAGE_ORDER_COL_UNIT_WIDTH, DT_CENTER);
    arrColumns[SAGE_ORDER_COL_UNIT_PRICE] = MakeColumn(SAGE_UI_ORDER_COL_UNIT_PRICE, SAGE_ORDER_COL_PRICE_WIDTH, DT_RIGHT);
    arrColumns[SAGE_ORDER_COL_UNIT_COST] = MakeColumn(SAGE_UI_ORDER_COL_UNIT_COST, SAGE_ORDER_COL_PRICE_WIDTH, DT_RIGHT);
    arrColumns[SAGE_ORDER_COL_SUPPLY] = MakeColumn(SAGE_UI_ORDER_COL_SUPPLY, SAGE_ORDER_COL_SUPPLY_WIDTH, DT_RIGHT);
    arrColumns[SAGE_ORDER_COL_ORDER_NO] = MakeColumn(SAGE_UI_ORDER_COL_ORDER_NO, SAGE_ORDER_COL_ORDER_NO_WIDTH, DT_CENTER);
    arrColumns[SAGE_ORDER_COL_DELETE] = MakeColumn(SAGE_UI_ORDER_COL_DELETE, SAGE_ORDER_COL_DELETE_WIDTH, DT_CENTER);
    CancelEdit();
    m_wndGrid.SetColumns(arrColumns, std::vector<CString>(), 0);
    m_wndGrid.SetRowCount(static_cast<int>(m_arrLines.size()));
    m_wndGrid.MoveWindow(rectGrid);
    m_wndEmpty.MoveWindow(rectGrid);

    int nFooterMid = m_rectFooter.top + m_rectFooter.Height() / 2;
    int nSaveLeft = nRight - SAGE_ORDER_SAVE_BUTTON_WIDTH;
    m_wndSaveBtn.MoveWindow(nSaveLeft, nFooterMid - SAGE_CARD_ACTION_BUTTON_HEIGHT / 2, SAGE_ORDER_SAVE_BUTTON_WIDTH, SAGE_CARD_ACTION_BUTTON_HEIGHT);
    int nResetLeft = nSaveLeft - SAGE_ORDER_FIELD_GAP - SAGE_ORDER_RESET_BUTTON_WIDTH;
    m_wndResetBtn.MoveWindow(nResetLeft, nFooterMid - SAGE_CARD_ACTION_BUTTON_HEIGHT / 2, SAGE_ORDER_RESET_BUTTON_WIDTH, SAGE_CARD_ACTION_BUTTON_HEIGHT);
    int nPillsLeft = nResetLeft - SAGE_ORDER_FIELD_GAP - SAGE_ORDER_PILLS_WIDTH;
    m_wndStatusPills.MoveWindow(nPillsLeft, nFooterMid - SAGE_EDIT_HEIGHT / 2, SAGE_ORDER_PILLS_WIDTH, SAGE_EDIT_HEIGHT);
    int nStatusLabelWidth = MeasureText(SAGE_UI_ORDER_SAVE_STATE_LABEL, SAGE_FONT_CONTENT);
    int nStatusLabelLeft = nPillsLeft - SAGE_ORDER_STATUS_LABEL_GAP - nStatusLabelWidth;
    m_wndStatusLabel.MoveWindow(nStatusLabelLeft, nFooterMid - SAGE_EDIT_HEIGHT / 2, nStatusLabelWidth, SAGE_EDIT_HEIGHT);
    int nSummaryWidth = (nStatusLabelLeft - nLeft) / 2;
    m_wndSummary.MoveWindow(nLeft, nFooterMid - SAGE_EDIT_HEIGHT / 2, nSummaryWidth, SAGE_EDIT_HEIGHT);
    int nErrorLeft = nLeft + nSummaryWidth;
    m_wndError.MoveWindow(nErrorLeft, nFooterMid - SAGE_EDIT_HEIGHT / 2, nStatusLabelLeft - SAGE_ORDER_FIELD_GAP - nErrorLeft, SAGE_EDIT_HEIGHT);
    RefreshLines();
}

BOOL SageOrderPanel::OnEraseBkgnd(CDC* pDC) {
    CRect rectClient;
    GetClientRect(&rectClient);
    pDC->FillSolidRect(rectClient, SAGE_COLOR_APP_BACKGROUND);
    CBrush brushBorder(SAGE_COLOR_BORDER);
    for (const CRect* pCard : { &m_rectInfoCard, &m_rectItemCard }) {
        if (pCard->IsRectEmpty())
            continue;
        pDC->FillSolidRect(pCard, SAGE_COLOR_PANEL);
        pDC->FrameRect(pCard, &brushBorder);
        pDC->FillSolidRect(pCard->left + SAGE_BORDER_THICKNESS, pCard->top + SAGE_CARD_HEADER_HEIGHT,
                           pCard->Width() - SAGE_BORDER_THICKNESS * 2, SAGE_BORDER_THICKNESS, SAGE_COLOR_LIST_GRID);
    }
    if (!m_rectFooter.IsRectEmpty())
        pDC->FillSolidRect(m_rectFooter.left, m_rectFooter.top, m_rectFooter.Width(), SAGE_BORDER_THICKNESS, SAGE_COLOR_LIST_GRID);
    return TRUE;
}

HBRUSH SageOrderPanel::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    HBRUSH hBrush = CWnd::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)) || pWnd->IsKindOf(RUNTIME_CLASS(CSageEdit)))
        return hBrush;
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    pDC->SetBkColor(SAGE_COLOR_PANEL);
    return SageUiResources::GetBrush(SAGE_BG_PANEL);
}

void SageOrderPanel::Activate() {
    if (!m_bActivated) {
        m_bActivated = TRUE;
        ResetForm(FALSE);
    }
    RequestSerial(TRUE);
}

BOOL SageOrderPanel::IsBusy() const {
    return m_loader.IsBusy();
}

void SageOrderPanel::ResetForm(BOOL bKeepCustomer) {
    CancelEdit();
    m_arrLines.clear();
    m_wndMemo.SetWindowText(L"");
    if (!bKeepCustomer) {
        m_wndCompany.SetWindowText(L"");
        m_wndProfessor.SetWindowText(L"");
        m_wndStatusPills.SetSelectedIndex(SAGE_ORDER_STATUS_CONFIRMED_INDEX);
        m_bPrefixEdited = FALSE;
        m_wndDate.SetWindowText(SageIsoDate::Today());
    }
    m_strDateCode = SageOrderNumber::BuildDateCode(GetControlText(m_wndDate));
    m_wndError.ClearMessage();
    m_wndGrid.SetRowCount(0);
    RefreshLines();
}

void SageOrderPanel::RequestSerial(BOOL bWithOptions) {
    if (m_strDateCode.IsEmpty() && !bWithOptions)
        return;
    m_loader.SubmitPrepare(GetSafeHwnd(), m_strDateCode, bWithOptions);
}

LRESULT SageOrderPanel::OnPrepared(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    SageOrderPrepareResult* pResult = reinterpret_cast<SageOrderPrepareResult*>(lParam);
    if (pResult == NULL)
        return 0;
    if (!pResult->bSuccess) {
        m_wndError.SetMessage(pResult->strError, SAGE_INLINE_ERROR);
        delete pResult;
        return 0;
    }
    if (pResult->bWithOptions) {
        m_arrPriceItems.swap(pResult->arrPriceItems);
        SageOrderPriceSuggest::BuildSearchNames(m_arrPriceItems, m_arrPriceSearchNames);
        m_options = pResult->options;
        CString strCompany = GetControlText(m_wndCompany);
        m_wndCompany.ResetContent();
        for (const CString& strItem : m_options.arrCompanies)
            m_wndCompany.AddString(strItem);
        m_wndCompany.SetWindowText(strCompany);
        m_wndCompany.SetEditSel(-1, 0);
    }
    if (pResult->strDateCode == m_strDateCode && !m_bPrefixEdited) {
        m_setUsedSerials.clear();
        for (const CString& strOrderNo : pResult->arrOrderNos) {
            CString strSerial;
            if (SageOrderNumber::FindSerial(strOrderNo, m_strDateCode, strSerial))
                m_setUsedSerials.insert(strSerial);
        }
        ApplyPrefix(SageOrderNumber::BuildPrefix(m_strDateCode, SageOrderNumber::NextSerial(m_setUsedSerials)));
    }
    delete pResult;
    return 0;
}

void SageOrderPanel::ApplyPrefix(const CString& strPrefix) {
    m_bSettingPrefix = TRUE;
    m_wndPrefix.SetWindowText(strPrefix);
    m_bSettingPrefix = FALSE;
    SageOrderEntry::RenumberLines(strPrefix, m_arrLines);
    RefreshLines();
}

void SageOrderPanel::OnPrefixChanged() {
    if (m_bSettingPrefix)
        return;
    m_bPrefixEdited = TRUE;
    SageOrderEntry::RenumberLines(GetControlText(m_wndPrefix), m_arrLines);
    RefreshLines();
}

void SageOrderPanel::OnDateChanged() {
    CString strDateCode = SageOrderNumber::BuildDateCode(GetControlText(m_wndDate));
    if (strDateCode.IsEmpty() || strDateCode == m_strDateCode)
        return;
    m_strDateCode = strDateCode;
    if (!m_bPrefixEdited)
        RequestSerial(FALSE);
}

void SageOrderPanel::OnCompanyChanged() {
    int nSelected = m_wndCompany.GetCurSel();
    if (nSelected != CB_ERR) {
        CString strCompany;
        m_wndCompany.GetLBText(nSelected, strCompany);
        m_wndCompany.SetWindowText(strCompany);
    }
    FillProfessors();
}

void SageOrderPanel::FillProfessors() {
    CString strCompany = GetControlText(m_wndCompany);
    CString strProfessor = GetControlText(m_wndProfessor);
    m_wndProfessor.ResetContent();
    for (const SageLedgerCustomerPair& customer : m_options.arrCustomers) {
        if (customer.strCompany == strCompany)
            m_wndProfessor.AddString(customer.strProfessor);
    }
    m_wndProfessor.SetWindowText(strProfessor);
    m_wndProfessor.SetEditSel(-1, 0);
}

CString SageOrderPanel::GetControlText(const CWnd& wnd) const {
    CString strText;
    wnd.GetWindowText(strText);
    return strText;
}

SageOrderHeaderDto SageOrderPanel::ReadHeader() const {
    SageOrderHeaderDto header;
    header.strCompany = GetControlText(m_wndCompany);
    header.strProfessor = GetControlText(m_wndProfessor);
    header.strOrderDate = GetControlText(m_wndDate);
    header.strPrefix = GetControlText(m_wndPrefix);
    header.strMemo = GetControlText(m_wndMemo);
    header.nStatus = (m_wndStatusPills.GetSelectedIndex() == SAGE_ORDER_STATUS_QUOTE_INDEX)
        ? SAGE_ORDER_STATUS_QUOTE : SAGE_ORDER_STATUS_CONFIRMED;
    return header;
}

void SageOrderPanel::RefreshLines() {
    BOOL bHasLines = m_arrLines.empty() ? FALSE : TRUE;
    m_wndGrid.ShowWindow(bHasLines ? SW_SHOW : SW_HIDE);
    m_wndEmpty.ShowWindow(bHasLines ? SW_HIDE : SW_SHOW);
    m_wndEmpty.Invalidate();
    m_wndGrid.Invalidate(FALSE);
    UpdateFooter();
}

void SageOrderPanel::UpdateFooter() {
    SageOrderTotalsDto totals = SageOrderEntry::CalcTotals(m_arrLines);
    std::vector<SageSummaryBarItem> arrItems(SAGE_ORDER_SUMMARY_COUNT);
    arrItems[SAGE_ORDER_SUMMARY_ITEMS].strLabel = SAGE_UI_ORDER_SUMMARY_ITEMS;
    arrItems[SAGE_ORDER_SUMMARY_ITEMS].strValue = SageLedgerFormatter::FormatInteger(totals.nLineCount);
    arrItems[SAGE_ORDER_SUMMARY_ITEMS].strUnit = SAGE_UI_ORDER_SUMMARY_ITEMS_UNIT;
    arrItems[SAGE_ORDER_SUMMARY_SUPPLY].strLabel = SAGE_UI_ORDER_SUMMARY_SUPPLY;
    arrItems[SAGE_ORDER_SUMMARY_SUPPLY].strValue = SageLedgerFormatter::FormatMoney(totals.nSupply);
    arrItems[SAGE_ORDER_SUMMARY_SUPPLY].strUnit = SAGE_UI_DELIVERY_WON_UNIT;
    arrItems[SAGE_ORDER_SUMMARY_TAX].strLabel = SAGE_UI_ORDER_SUMMARY_TAX;
    arrItems[SAGE_ORDER_SUMMARY_TAX].strValue = SageLedgerFormatter::FormatMoney(totals.nTax);
    arrItems[SAGE_ORDER_SUMMARY_TAX].strUnit = SAGE_UI_DELIVERY_WON_UNIT;
    arrItems[SAGE_ORDER_SUMMARY_TOTAL].strLabel = SAGE_UI_ORDER_SUMMARY_TOTAL;
    arrItems[SAGE_ORDER_SUMMARY_TOTAL].strValue = SageLedgerFormatter::FormatMoney(totals.nTotal);
    arrItems[SAGE_ORDER_SUMMARY_TOTAL].strUnit = SAGE_UI_DELIVERY_WON_UNIT;
    arrItems[SAGE_ORDER_SUMMARY_TOTAL].bHighlight = TRUE;
    m_wndSummary.SetItems(arrItems);
}

void SageOrderPanel::ShowIssues(const std::vector<SageOrderIssueDto>& arrIssues) {
    CString strSummary = SageOrderEntry::BuildIssueSummary(arrIssues);
    if (strSummary.IsEmpty())
        m_wndError.ClearMessage();
    else
        m_wndError.SetMessage(strSummary, SAGE_INLINE_ERROR);
}

BOOL SageOrderPanel::FindCell(int nRow, int nColumn, SageGridCell& cell) const {
    if (nRow < 0 || nRow >= static_cast<int>(m_arrLines.size()))
        return FALSE;
    const SageOrderLineDto& line = m_arrLines[nRow];
    switch (nColumn) {
    case SAGE_ORDER_COL_NUMBER:
        cell.strText = SageLedgerFormatter::FormatInteger(nRow + 1);
        return TRUE;
    case SAGE_ORDER_COL_SUPPLY: {
        SageLedgerRecord record = SageOrderEntry::BuildRecord(SageOrderHeaderDto(), line);
        const SageFieldValue& supply = record.arrFields[SAGE_LEDGER_VIEW_COL_SUPPLY];
        if (supply.bHasValue)
            cell.strText = SageLedgerFormatter::FormatMoney(supply.nNumber);
        else
            cell.nStyle = SAGE_GRID_CELL_EMPTY_MARK;
        return TRUE;
    }
    case SAGE_ORDER_COL_DELETE:
        cell.strText = SAGE_UI_ORDER_DELETE_LINE;
        return TRUE;
    default:
        cell.strText = GetLineText(line, nColumn);
        if (cell.strText.IsEmpty() && IsNumberColumn(nColumn))
            cell.nStyle = SAGE_GRID_CELL_EMPTY_MARK;
        return TRUE;
    }
}

BOOL SageOrderPanel::IsEditableColumn(int nColumn) const {
    return (nColumn != SAGE_ORDER_COL_NUMBER && nColumn != SAGE_ORDER_COL_SUPPLY && nColumn != SAGE_ORDER_COL_DELETE
        && nColumn >= 0 && nColumn < SAGE_ORDER_COL_COUNT) ? TRUE : FALSE;
}

CString SageOrderPanel::GetLineText(const SageOrderLineDto& line, int nColumn) const {
    switch (nColumn) {
    case SAGE_ORDER_COL_ITEM_NAME:  return line.strItemName;
    case SAGE_ORDER_COL_QUANTITY:   return line.strQuantity;
    case SAGE_ORDER_COL_UNIT:       return line.strUnit;
    case SAGE_ORDER_COL_UNIT_PRICE: return line.strUnitPrice;
    case SAGE_ORDER_COL_UNIT_COST:  return line.strUnitCost;
    case SAGE_ORDER_COL_ORDER_NO:   return line.strOrderNo;
    default:                        return CString();
    }
}

void SageOrderPanel::SetLineText(SageOrderLineDto& line, int nColumn, const CString& strText) {
    switch (nColumn) {
    case SAGE_ORDER_COL_ITEM_NAME:  line.strItemName = strText; break;
    case SAGE_ORDER_COL_QUANTITY:   line.strQuantity = strText; break;
    case SAGE_ORDER_COL_UNIT:       line.strUnit = strText; break;
    case SAGE_ORDER_COL_UNIT_PRICE: line.strUnitPrice = strText; break;
    case SAGE_ORDER_COL_UNIT_COST:  line.strUnitCost = strText; break;
    case SAGE_ORDER_COL_ORDER_NO:
        if (line.strOrderNo != strText)
            line.bOrderNoEdited = TRUE;
        line.strOrderNo = strText;
        break;
    default:
        break;
    }
}

void SageOrderPanel::BeginEdit(int nRow, int nColumn) {
    if (nRow < 0 || nRow >= static_cast<int>(m_arrLines.size()) || !IsEditableColumn(nColumn))
        return;
    CommitEdit();
    m_wndGrid.ScrollRowIntoView(nRow);
    CRect rectCell;
    if (!m_wndGrid.FindCellRect(nRow, nColumn, rectCell))
        return;
    m_wndGrid.ClientToScreen(&rectCell);
    ScreenToClient(&rectCell);
    m_nEditRow = nRow;
    m_nEditColumn = nColumn;
    m_wndCellEdit.ModifyStyle(ES_RIGHT | ES_CENTER, IsNumberColumn(nColumn) ? ES_RIGHT : 0);
    SetCellEditText(GetLineText(m_arrLines[nRow], nColumn));
    m_wndCellEdit.SetState(SAGE_EDIT_ACTIVE);
    m_wndCellEdit.SetWindowPos(&CWnd::wndTop, rectCell.left, rectCell.top, rectCell.Width(), rectCell.Height(), SWP_SHOWWINDOW);
    m_wndCellEdit.ApplyTextInset();
    m_wndCellEdit.SetFocus();
    m_wndCellEdit.SetSel(0, -1);
}

void SageOrderPanel::CommitEdit() {
    if (m_nEditRow == SAGE_GRID_NO_ROW)
        return;
    int nRow = m_nEditRow;
    int nColumn = m_nEditColumn;
    m_nEditRow = SAGE_GRID_NO_ROW;
    m_nEditColumn = SAGE_GRID_NO_COLUMN;
    CString strText = GetControlText(m_wndCellEdit);
    HideSuggest();
    m_wndCellEdit.ShowWindow(SW_HIDE);
    if (nRow < static_cast<int>(m_arrLines.size()))
        SetLineText(m_arrLines[nRow], nColumn, strText);
    m_wndError.ClearMessage();
    RefreshLines();
}

void SageOrderPanel::CancelEdit() {
    m_nEditRow = SAGE_GRID_NO_ROW;
    m_nEditColumn = SAGE_GRID_NO_COLUMN;
    HideSuggest();
    if (::IsWindow(m_wndCellEdit.GetSafeHwnd()))
        m_wndCellEdit.ShowWindow(SW_HIDE);
}

int SageOrderPanel::FindNextEditableColumn(int nColumn, BOOL bForward) const {
    for (int i = 0; i < SAGE_ORDER_TAB_COLUMN_COUNT; ++i) {
        if (g_arrTabColumns[i] != nColumn)
            continue;
        int nNext = i + (bForward ? 1 : -1);
        if (nNext < 0 || nNext >= SAGE_ORDER_TAB_COLUMN_COUNT)
            return SAGE_GRID_NO_COLUMN;
        return g_arrTabColumns[nNext];
    }
    return SAGE_GRID_NO_COLUMN;
}

void SageOrderPanel::MoveEdit(BOOL bForward, BOOL bEnterKey) {
    int nRow = m_nEditRow;
    int nColumn = m_nEditColumn;
    CommitEdit();
    int nNextColumn = FindNextEditableColumn(nColumn, bForward);
    if (nNextColumn != SAGE_GRID_NO_COLUMN) {
        BeginEdit(nRow, nNextColumn);
        return;
    }
    if (!bForward) {
        if (nRow > 0)
            BeginEdit(nRow - 1, g_arrTabColumns[SAGE_ORDER_TAB_COLUMN_COUNT - 1]);
        return;
    }
    if (nRow + 1 < static_cast<int>(m_arrLines.size())) {
        BeginEdit(nRow + 1, g_arrTabColumns[0]);
        return;
    }
    if (bEnterKey || nColumn == g_arrTabColumns[SAGE_ORDER_TAB_COLUMN_COUNT - 1])
        AddLineAndEdit();
}

void SageOrderPanel::AddLineAndEdit() {
    CommitEdit();
    m_arrLines.push_back(SageOrderLineDto());
    SageOrderEntry::RenumberLines(GetControlText(m_wndPrefix), m_arrLines);
    m_wndGrid.SetRowCount(static_cast<int>(m_arrLines.size()));
    RefreshLines();
    BeginEdit(static_cast<int>(m_arrLines.size()) - 1, SAGE_ORDER_COL_ITEM_NAME);
}

void SageOrderPanel::DeleteLine(int nRow) {
    if (nRow < 0 || nRow >= static_cast<int>(m_arrLines.size()))
        return;
    CancelEdit();
    m_arrLines.erase(m_arrLines.begin() + nRow);
    SageOrderEntry::RenumberLines(GetControlText(m_wndPrefix), m_arrLines);
    m_wndGrid.SetRowCount(static_cast<int>(m_arrLines.size()));
    RefreshLines();
}

void SageOrderPanel::OnAddLine() {
    AddLineAndEdit();
}

LRESULT SageOrderPanel::OnGridCellClicked(WPARAM wParam, LPARAM lParam) {
    int nRow = static_cast<int>(wParam);
    int nColumn = static_cast<int>(lParam);
    if (nColumn == SAGE_ORDER_COL_DELETE)
        DeleteLine(nRow);
    else
        BeginEdit(nRow, nColumn);
    return 0;
}

LRESULT SageOrderPanel::OnGridVisibleRowsChanged(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    UNREFERENCED_PARAMETER(lParam);
    if (m_nEditRow != SAGE_GRID_NO_ROW && ::GetFocus() != m_wndCellEdit.GetSafeHwnd())
        CommitEdit();
    return 0;
}

BOOL SageOrderPanel::PreTranslateMessage(MSG* pMsg) {
    if (pMsg != NULL && pMsg->message == WM_KEYDOWN && pMsg->hwnd == m_wndCellEdit.GetSafeHwnd()) {
        if (IsSuggestVisible() && HandleSuggestKey(static_cast<UINT>(pMsg->wParam)))
            return TRUE;
        if (pMsg->wParam == VK_TAB) {
            MoveEdit((::GetKeyState(VK_SHIFT) < 0) ? FALSE : TRUE, FALSE);
            return TRUE;
        }
        if (pMsg->wParam == VK_RETURN) {
            MoveEdit(TRUE, TRUE);
            return TRUE;
        }
        if (pMsg->wParam == VK_ESCAPE) {
            CancelEdit();
            m_wndGrid.SetFocus();
            return TRUE;
        }
    }
    return CWnd::PreTranslateMessage(pMsg);
}

void SageOrderPanel::OnReset() {
    ResetForm(FALSE);
    RequestSerial(FALSE);
}

void SageOrderPanel::OnSave() {
    StartSave();
}

BOOL SageOrderPanel::StartSave() {
    if (m_bSaving)
        return FALSE;
    CommitEdit();
    SageOrderHeaderDto header = ReadHeader();
    std::vector<SageOrderIssueDto> arrIssues;
    SageOrderEntry::Validate(header, m_arrLines, arrIssues);
    if (!arrIssues.empty()) {
        ShowIssues(arrIssues);
        return FALSE;
    }
    std::vector<SageLedgerRecord> arrRecords;
    SageOrderEntry::BuildRecords(header, m_arrLines, arrRecords);
    if (!m_loader.SubmitSave(GetSafeHwnd(), arrRecords)) {
        m_wndError.SetMessage(SAGE_UI_WORKFLOW_START_FAILED, SAGE_INLINE_ERROR);
        return FALSE;
    }
    m_bSaving = TRUE;
    m_wndSaveBtn.EnableWindow(FALSE);
    NotifyStatus(SAGE_UI_ORDER_SAVING);
    return TRUE;
}

BOOL SageOrderPanel::RequestLeave(DWORD_PTR nTarget, BOOL bClosing) {
    if (m_bSaving)
        return FALSE;
    CommitEdit();
    int nLineCount = SageOrderEntry::CalcTotals(m_arrLines).nLineCount;
    if (nLineCount == 0)
        return TRUE;
    CString strMessage;
    strMessage.Format(bClosing ? SAGE_UI_ORDER_LEAVE_CLOSE_FORMAT : SAGE_UI_ORDER_LEAVE_SCREEN_FORMAT, nLineCount);
    int nChoice = ShowSageChoiceBox(strMessage, SAGE_UI_ORDER_SAVE, bClosing ? SAGE_UI_ORDER_CLOSE_DISCARD : SAGE_UI_ORDER_LEAVE_DISCARD, this);
    if (nChoice == IDNO) {
        ResetForm(TRUE);
        return TRUE;
    }
    if (nChoice == IDYES && StartSave()) {
        m_bLeavePending = TRUE;
        m_bLeaveClosing = bClosing;
        m_nLeaveTarget = nTarget;
    }
    return FALSE;
}

void SageOrderPanel::FinishLeave() {
    m_bLeavePending = FALSE;
    CWnd* pParent = GetParent();
    if (pParent != NULL && ::IsWindow(pParent->GetSafeHwnd()))
        pParent->PostMessage(WM_SAGE_ORDER_LEAVE_READY, static_cast<WPARAM>(m_nLeaveTarget), m_bLeaveClosing ? 1 : 0);
}

LRESULT SageOrderPanel::OnSaved(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    SageOrderSaveResult* pResult = reinterpret_cast<SageOrderSaveResult*>(lParam);
    if (pResult == NULL)
        return 0;
    m_bSaving = FALSE;
    m_wndSaveBtn.EnableWindow(TRUE);
    if (!pResult->bSuccess) {
        if (!pResult->arrExistingNos.empty()) {
            std::vector<SageOrderIssueDto> arrIssues;
            SageOrderEntry::AddExistingOrderNoIssues(m_arrLines, pResult->arrExistingNos, arrIssues);
            ShowIssues(arrIssues);
        }
        else {
            m_wndError.SetMessage(pResult->strError, SAGE_INLINE_ERROR);
        }
        NotifyStatus(CString());
        m_bLeavePending = FALSE;
        delete pResult;
        return 0;
    }
    CString strStatus;
    strStatus.Format(SAGE_UI_ORDER_SAVED_FORMAT, pResult->nSavedCount);
    delete pResult;
    NotifyStatus(strStatus);
    CWnd* pParent = GetParent();
    if (pParent != NULL && ::IsWindow(pParent->GetSafeHwnd()))
        pParent->SendMessage(WM_SAGE_LEDGER_DATA_CHANGED, 0, 0);
    ResetForm(TRUE);
    m_bPrefixEdited = FALSE;
    if (m_bLeavePending)
        FinishLeave();
    else
        RequestSerial(FALSE);
    return 0;
}

void SageOrderPanel::NotifyStatus(const CString& strStatus) {
    CWnd* pParent = GetParent();
    if (pParent == NULL || !::IsWindow(pParent->GetSafeHwnd()))
        return;
    pParent->SendMessage(WM_SAGE_WORKSPACE_STATUS, 0, reinterpret_cast<LPARAM>(strStatus.GetString()));
}

void SageOrderPanel::SetCellEditText(const CString& strText) {
    m_bSettingCellText = TRUE;
    m_wndCellEdit.SetWindowText(strText);
    m_bSettingCellText = FALSE;
}

void SageOrderPanel::OnCellEditChanged() {
    if (m_bSettingCellText || m_nEditColumn != SAGE_ORDER_COL_ITEM_NAME)
        return;
    UpdateSuggest();
}

void SageOrderPanel::UpdateSuggest() {
    CString strInput = GetControlText(m_wndCellEdit);
    SageOrderPriceSuggest::SplitTerms(strInput, m_arrSuggestTerms);
    SageOrderPriceSuggest::FindMatches(m_arrPriceSearchNames, m_arrSuggestTerms, m_arrSuggestMatches);
    if (m_arrSuggestMatches.empty()) {
        HideSuggest();
        return;
    }
    strInput.Trim();
    CString strCaption;
    strCaption.Format(SAGE_UI_ORDER_SUGGEST_CAPTION_FORMAT,
                      SageLedgerFormatter::FormatInteger(static_cast<__int64>(m_arrPriceItems.size())).GetString(),
                      strInput.GetString(),
                      SageLedgerFormatter::FormatInteger(static_cast<__int64>(m_arrSuggestMatches.size())).GetString());
    m_wndSuggest.SetHeader(strCaption, SAGE_UI_ORDER_COL_UNIT_PRICE, SAGE_UI_ORDER_COL_UNIT_COST);
    m_wndSuggest.SetRowCount(static_cast<int>(m_arrSuggestMatches.size()));
    PlaceSuggest();
}

void SageOrderPanel::PlaceSuggest() {
    CRect rectCell;
    if (m_nEditRow == SAGE_GRID_NO_ROW || !m_wndGrid.FindCellRect(m_nEditRow, SAGE_ORDER_COL_ITEM_NAME, rectCell))
        return;
    m_wndGrid.ClientToScreen(&rectCell);
    ScreenToClient(&rectCell);
    int nHeight = CSageSuggestList::CalcHeight(m_wndSuggest.GetRowCount());
    int nRightLimit = m_rectItemCard.right - SAGE_BORDER_THICKNESS;
    int nWidth = (rectCell.left + SAGE_ORDER_SUGGEST_WIDTH > nRightLimit) ? nRightLimit - rectCell.left : SAGE_ORDER_SUGGEST_WIDTH;
    int nTop = rectCell.bottom;
    int nAboveTop = rectCell.top - nHeight;
    if (nTop + nHeight > m_rectFooter.top && nAboveTop >= m_rectItemCard.top + SAGE_CARD_HEADER_HEIGHT)
        nTop = nAboveTop;
    m_wndSuggest.SetWindowPos(&CWnd::wndTop, rectCell.left, nTop, nWidth, nHeight, SWP_SHOWWINDOW | SWP_NOACTIVATE);
    m_wndSuggest.Invalidate(FALSE);
}

void SageOrderPanel::HideSuggest() {
    if (::IsWindow(m_wndSuggest.GetSafeHwnd()) && m_wndSuggest.IsWindowVisible())
        m_wndSuggest.ShowWindow(SW_HIDE);
}

BOOL SageOrderPanel::IsSuggestVisible() const {
    return (::IsWindow(m_wndSuggest.GetSafeHwnd()) && m_wndSuggest.IsWindowVisible()) ? TRUE : FALSE;
}

BOOL SageOrderPanel::HandleSuggestKey(UINT nKey) {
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

void SageOrderPanel::ChooseSuggest(int nIndex) {
    int nRow = m_nEditRow;
    if (nIndex < 0 || nIndex >= static_cast<int>(m_arrSuggestMatches.size()) || nRow == SAGE_GRID_NO_ROW
        || nRow >= static_cast<int>(m_arrLines.size()))
        return;
    SageOrderPriceItemDto item = m_arrPriceItems[m_arrSuggestMatches[nIndex]];
    HideSuggest();
    SetCellEditText(item.strItemName);
    CommitEdit();
    SageOrderLineDto& line = m_arrLines[nRow];
    if (item.bHasSalePrice)
        line.strUnitPrice = SageLedgerFormatter::FormatMoney(item.nSalePrice);
    if (item.bHasCostPrice)
        line.strUnitCost = SageLedgerFormatter::FormatMoney(item.nCostPrice);
    RefreshLines();
    BeginEdit(nRow, SAGE_ORDER_COL_QUANTITY);
}

LRESULT SageOrderPanel::OnSuggestChosen(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    ChooseSuggest(static_cast<int>(wParam));
    return 0;
}

BOOL SageOrderPanel::FindSuggestRow(int nIndex, SageSuggestRow& row) const {
    if (nIndex < 0 || nIndex >= static_cast<int>(m_arrSuggestMatches.size()))
        return FALSE;
    const SageOrderPriceItemDto& item = m_arrPriceItems[m_arrSuggestMatches[nIndex]];
    row.strText = item.strItemName;
    SageOrderPriceSuggest::BuildBoldMask(item.strItemName, m_arrSuggestTerms, row.arrBold);
    row.strFirstValue = item.bHasSalePrice ? SageLedgerFormatter::FormatMoney(item.nSalePrice) : CString();
    row.strSecondValue = item.bHasCostPrice ? SageLedgerFormatter::FormatMoney(item.nCostPrice) : CString();
    return TRUE;
}
