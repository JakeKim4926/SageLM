#include "pch.h"
#include "app/ui/panels/SageSplitRulePanel.h"
#include "app/core/customer/SageCustomerSettings.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"

namespace {

SageGridColumnSpec MakeColumn(LPCWSTR pszLabel, int nWidth, UINT nAlign) {
    SageGridColumnSpec column;
    column.pszLabel = pszLabel;
    column.nWidth = nWidth;
    column.nAlign = nAlign;
    return column;
}

CString FormatPill(LPCWSTR pszFormat, int nCount) {
    CString strPill;
    strPill.Format(pszFormat, nCount);
    return strPill;
}

}

BEGIN_MESSAGE_MAP(SageSplitRulePanel, CWnd)
    ON_WM_CREATE()
    ON_WM_ERASEBKGND()
    ON_WM_CTLCOLOR()
    ON_MESSAGE(WM_SAGE_GRID_CELL_CLICKED, &SageSplitRulePanel::OnGridCellClicked)
    ON_COMMAND(ID_SAGE_CUSTOMER_RULES_SEARCH_CMD, &SageSplitRulePanel::OnSearch)
    ON_COMMAND(ID_SAGE_CUSTOMER_RULES_PILLS_CMD, &SageSplitRulePanel::OnPill)
    ON_BN_CLICKED(ID_SAGE_CUSTOMER_RULES_REVERT, &SageSplitRulePanel::OnRevert)
    ON_BN_CLICKED(ID_SAGE_CUSTOMER_RULES_SAVE, &SageSplitRulePanel::OnSave)
END_MESSAGE_MAP()

SageSplitRulePanel::SageSplitRulePanel()
    : m_nFilter(SAGE_CUSTOMER_SPLIT_FILTER_ALL)
    , m_bBusy(FALSE) {
}

BOOL SageSplitRulePanel::Create(CWnd* pParent, UINT nId) {
    CRect rectEmpty(0, 0, 0, 0);
    return CWnd::CreateEx(0, AfxRegisterWndClass(0), NULL, WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, rectEmpty, pParent, nId);
}

int SageSplitRulePanel::OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;
    CreateControls();
    UpdatePills();
    UpdateFooter();
    return 0;
}

void SageSplitRulePanel::CreateControls() {
    CRect r(0, 0, 0, 0);
    CFont* pFont = SageUiResources::GetFont(SAGE_FONT_CONTENT);
    m_wndTitle.Create(SAGE_UI_CUSTOMER_RULES_TITLE, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndTitle.SetFontRole(SAGE_FONT_HEADER);
    m_wndSearch.CreateBox(this, ID_SAGE_CUSTOMER_RULES_SEARCH_BOX, ID_SAGE_CUSTOMER_RULES_SEARCH_EDIT);
    m_wndSearch.SetCommand(ID_SAGE_CUSTOMER_RULES_SEARCH_CMD);
    m_wndSearch.SetPlaceholder(SAGE_UI_CUSTOMER_RULES_SEARCH_PLACEHOLDER);
    m_wndSearch.SetFont(pFont);
    m_wndPills.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW | SS_NOTIFY, r, this, ID_SAGE_CUSTOMER_RULES_PILLS);
    m_wndPills.SetCommand(ID_SAGE_CUSTOMER_RULES_PILLS_CMD);
    m_wndPills.SetFont(pFont);
    m_wndDescription.Create(SAGE_UI_CUSTOMER_RULES_DESC, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, r, this);
    m_wndDescription.SetFontRole(SAGE_FONT_CAPTION);
    m_wndDescription.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndGrid.Create(this, ID_SAGE_CUSTOMER_RULES_GRID);
    m_wndGrid.SetGroupRowVisible(FALSE);
    m_wndGrid.SetDataSource(this);
    m_wndChanged.Create(L"", WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndChanged.SetFontRole(SAGE_FONT_CAPTION);
    m_wndChanged.SetTextColorRole(SAGE_TEXT_SECONDARY);
    for (CSageLabel* pLabel : { &m_wndTitle, &m_wndDescription, &m_wndChanged })
        pLabel->SetBackgroundRole(SAGE_BG_PANEL);
    m_wndRevertBtn.Create(SAGE_UI_CUSTOMER_REVERT, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, r, this, ID_SAGE_CUSTOMER_RULES_REVERT);
    m_wndRevertBtn.SetVariant(SAGE_BUTTON_GHOST);
    m_wndRevertBtn.SetIcon(SAGE_BUTTON_ICON_RESET);
    m_wndSaveBtn.Create(SAGE_UI_CUSTOMER_SAVE, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, r, this, ID_SAGE_CUSTOMER_RULES_SAVE);
    m_wndSaveBtn.SetVariant(SAGE_BUTTON_PRIMARY);
    m_wndRevertBtn.SetFont(pFont);
    m_wndSaveBtn.SetFont(pFont);
}

int SageSplitRulePanel::MeasureText(const CString& strText, SageFontRole nFont) {
    CClientDC dc(this);
    CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(nFont));
    int nWidth = dc.GetTextExtent(strText).cx;
    dc.SelectObject(pOldFont);
    return nWidth;
}

void SageSplitRulePanel::ApplyColumns() {
    std::vector<SageGridColumnSpec> arrColumns(SAGE_SPLIT_COL_COUNT);
    arrColumns[SAGE_SPLIT_COL_COMPANY] = MakeColumn(SAGE_UI_CUSTOMER_COL_COMPANY, SAGE_CUSTOMER_RULE_COL_COMPANY_WIDTH, DT_LEFT);
    arrColumns[SAGE_SPLIT_COL_PROFESSOR] = MakeColumn(SAGE_UI_CUSTOMER_COL_PROFESSOR, SAGE_CUSTOMER_RULE_COL_PROFESSOR_WIDTH, DT_LEFT);
    arrColumns[SAGE_SPLIT_COL_RULE] = MakeColumn(SAGE_UI_CUSTOMER_COL_SPLIT, SAGE_CUSTOMER_RULE_COL_SPLIT_WIDTH, DT_CENTER);
    arrColumns[SAGE_SPLIT_COL_LAST_DATE] = MakeColumn(SAGE_UI_CUSTOMER_COL_LAST_DATE, SAGE_CUSTOMER_RULE_COL_LAST_WIDTH, DT_CENTER);
    arrColumns[SAGE_SPLIT_COL_NOTE] = MakeColumn(L"", SAGE_CUSTOMER_RULE_COL_NOTE_WIDTH, DT_LEFT);
    m_wndGrid.SetColumns(arrColumns, std::vector<CString>(), 0);
    m_wndGrid.SetRowCount(static_cast<int>(m_arrRows.size()));
}

void SageSplitRulePanel::Layout(const CRect& rectPanel) {
    MoveWindow(rectPanel);
    CRect rectClient;
    GetClientRect(&rectClient);
    CRect rectInner(rectClient);
    rectInner.DeflateRect(SAGE_BORDER_THICKNESS, SAGE_BORDER_THICKNESS);
    int nHeaderBottom = rectInner.top + SAGE_CARD_HEADER_HEIGHT - SAGE_BORDER_THICKNESS;
    m_rectHeaderLine.SetRect(rectInner.left, nHeaderBottom, rectInner.right, nHeaderBottom + SAGE_BORDER_THICKNESS);
    int nLeft = rectInner.left + SAGE_CUSTOMER_PAD_X;
    int nRight = rectInner.right - SAGE_CUSTOMER_PAD_X;
    m_wndTitle.MoveWindow(nLeft, rectInner.top, nRight - nLeft, nHeaderBottom - rectInner.top);
    int nTop = m_rectHeaderLine.bottom + SAGE_CUSTOMER_RULES_FILTER_PAD_Y;
    m_wndSearch.MoveWindow(nLeft, nTop, SAGE_CUSTOMER_RULES_SEARCH_WIDTH, SAGE_BUTTON_HEIGHT);
    int nPillsLeft = nLeft + SAGE_CUSTOMER_RULES_SEARCH_WIDTH + SAGE_CUSTOMER_RULES_FILTER_GAP;
    m_wndPills.MoveWindow(nPillsLeft, nTop + (SAGE_BUTTON_HEIGHT - SAGE_LEDGER_PILL_HEIGHT) / 2,
                          nRight - nPillsLeft, SAGE_LEDGER_PILL_HEIGHT);
    nTop += SAGE_BUTTON_HEIGHT + SAGE_CUSTOMER_RULES_FILTER_GAP;
    m_wndDescription.MoveWindow(nLeft, nTop, nRight - nLeft, SAGE_CUSTOMER_RULES_DESC_HEIGHT);
    nTop += SAGE_CUSTOMER_RULES_DESC_HEIGHT + SAGE_CUSTOMER_RULES_FILTER_PAD_Y;
    m_rectFilterLine.SetRect(rectInner.left, nTop, rectInner.right, nTop + SAGE_BORDER_THICKNESS);
    CRect rectFooter(rectInner.left, rectInner.bottom - SAGE_ORDER_FOOTER_HEIGHT, rectInner.right, rectInner.bottom);
    m_rectFooterLine.SetRect(rectFooter.left, rectFooter.top, rectFooter.right, rectFooter.top + SAGE_BORDER_THICKNESS);
    int nButtonTop = rectFooter.top + (rectFooter.Height() - SAGE_CARD_ACTION_BUTTON_HEIGHT) / 2;
    m_wndSaveBtn.MoveWindow(nRight - SAGE_ORDER_SAVE_BUTTON_WIDTH, nButtonTop, SAGE_ORDER_SAVE_BUTTON_WIDTH, SAGE_CARD_ACTION_BUTTON_HEIGHT);
    int nRevertLeft = nRight - SAGE_ORDER_SAVE_BUTTON_WIDTH - SAGE_PRICE_DETAIL_BUTTON_GAP - SAGE_PRICE_REVERT_BUTTON_WIDTH;
    m_wndRevertBtn.MoveWindow(nRevertLeft, nButtonTop, SAGE_PRICE_REVERT_BUTTON_WIDTH, SAGE_CARD_ACTION_BUTTON_HEIGHT);
    m_wndChanged.MoveWindow(nLeft, rectFooter.top, nRevertLeft - nLeft, rectFooter.Height());
    m_wndGrid.MoveWindow(rectInner.left, m_rectFilterLine.bottom, rectInner.Width(), rectFooter.top - m_rectFilterLine.bottom);
    ApplyColumns();
    Invalidate();
}

void SageSplitRulePanel::SetCustomers(const std::vector<SageCustomerRuleDto>& arrCustomers) {
    m_arrCustomers = arrCustomers;
    m_arrOriginal = arrCustomers;
    ApplyFilter();
}

BOOL SageSplitRulePanel::IsChanged(int nIndex) const {
    if (nIndex < 0 || nIndex >= static_cast<int>(m_arrCustomers.size()) || nIndex >= static_cast<int>(m_arrOriginal.size()))
        return FALSE;
    return (m_arrCustomers[nIndex].bSplitRule != m_arrOriginal[nIndex].bSplitRule) ? TRUE : FALSE;
}

int SageSplitRulePanel::CountChanged() const {
    int nCount = 0;
    for (size_t i = 0; i < m_arrCustomers.size(); ++i) {
        if (IsChanged(static_cast<int>(i)))
            ++nCount;
    }
    return nCount;
}

void SageSplitRulePanel::CollectChanged(std::vector<SageCustomerRuleDto>& arrChanged) const {
    arrChanged.clear();
    for (size_t i = 0; i < m_arrCustomers.size(); ++i) {
        if (IsChanged(static_cast<int>(i)))
            arrChanged.push_back(m_arrCustomers[i]);
    }
}

BOOL SageSplitRulePanel::IsDirty() const {
    return (CountChanged() > 0) ? TRUE : FALSE;
}

void SageSplitRulePanel::Revert() {
    m_arrCustomers = m_arrOriginal;
    ApplyFilter();
}

void SageSplitRulePanel::AcceptChanges() {
    m_arrOriginal = m_arrCustomers;
    ApplyFilter();
}

void SageSplitRulePanel::SetBusy(BOOL bBusy) {
    m_bBusy = bBusy;
    m_wndGrid.EnableWindow(bBusy ? FALSE : TRUE);
    UpdateFooter();
}

void SageSplitRulePanel::ApplyFilter() {
    SageCustomerSettings::FilterCustomers(m_arrCustomers, m_strKeyword, m_nFilter, m_arrRows);
    m_wndGrid.SetRowCount(static_cast<int>(m_arrRows.size()));
    m_wndGrid.Invalidate(FALSE);
    UpdatePills();
    UpdateFooter();
}

void SageSplitRulePanel::UpdatePills() {
    int nOn = 0;
    int nOff = 0;
    SageCustomerSettings::CountSplitRules(m_arrCustomers, m_strKeyword, nOn, nOff);
    std::vector<CString> arrLabels;
    arrLabels.push_back(FormatPill(SAGE_UI_CUSTOMER_PILL_ALL_FORMAT, nOn + nOff));
    arrLabels.push_back(FormatPill(SAGE_UI_CUSTOMER_PILL_ON_FORMAT, nOn));
    arrLabels.push_back(FormatPill(SAGE_UI_CUSTOMER_PILL_OFF_FORMAT, nOff));
    m_wndPills.SetLabels(arrLabels);
    m_wndPills.SetSelectedIndex(m_nFilter);
}

void SageSplitRulePanel::UpdateFooter() {
    int nChanged = CountChanged();
    CString strChanged;
    if (nChanged > 0)
        strChanged.Format(SAGE_UI_CUSTOMER_CHANGED_RULES_FORMAT, nChanged);
    m_wndChanged.SetWindowText(strChanged);
    m_wndRevertBtn.EnableWindow((nChanged > 0 && !m_bBusy) ? TRUE : FALSE);
    m_wndSaveBtn.EnableWindow((nChanged > 0 && !m_bBusy) ? TRUE : FALSE);
}

BOOL SageSplitRulePanel::FindCell(int nRow, int nColumn, SageGridCell& cell) const {
    if (nRow < 0 || nRow >= static_cast<int>(m_arrRows.size()))
        return FALSE;
    int nIndex = m_arrRows[nRow];
    const SageCustomerRuleDto& customer = m_arrCustomers[nIndex];
    switch (nColumn) {
    case SAGE_SPLIT_COL_COMPANY:
        cell.strText = customer.strCompany;
        return TRUE;
    case SAGE_SPLIT_COL_PROFESSOR:
        if (customer.strProfessor.IsEmpty())
            cell.nStyle = SAGE_GRID_CELL_EMPTY_MARK;
        cell.strText = customer.strProfessor;
        return TRUE;
    case SAGE_SPLIT_COL_RULE:
        cell.nStyle = SAGE_GRID_CELL_TOGGLE;
        cell.bChecked = customer.bSplitRule;
        cell.strText = customer.bSplitRule ? SAGE_UI_CUSTOMER_SPLIT_ON : SAGE_UI_CUSTOMER_SPLIT_OFF;
        return TRUE;
    case SAGE_SPLIT_COL_LAST_DATE:
        cell.strText = customer.strLastStatementDate;
        return TRUE;
    case SAGE_SPLIT_COL_NOTE:
        if (IsChanged(nIndex)) {
            cell.nStyle = SAGE_GRID_CELL_NOTE;
            cell.strText = SAGE_UI_CUSTOMER_CHANGED_NOTE;
        }
        return TRUE;
    default:
        return TRUE;
    }
}

LRESULT SageSplitRulePanel::OnGridCellClicked(WPARAM wParam, LPARAM lParam) {
    int nRow = static_cast<int>(wParam);
    if (m_bBusy || static_cast<int>(lParam) != SAGE_SPLIT_COL_RULE || nRow < 0 || nRow >= static_cast<int>(m_arrRows.size()))
        return 0;
    SageCustomerRuleDto& customer = m_arrCustomers[m_arrRows[nRow]];
    customer.bSplitRule = customer.bSplitRule ? FALSE : TRUE;
    m_wndGrid.InvalidateRows(nRow, nRow);
    UpdatePills();
    UpdateFooter();
    return 0;
}

BOOL SageSplitRulePanel::PreTranslateMessage(MSG* pMsg) {
    if (pMsg != NULL && pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_RETURN && m_wndSearch.IsEditMessage(pMsg)) {
        OnSearch();
        return TRUE;
    }
    return CWnd::PreTranslateMessage(pMsg);
}

void SageSplitRulePanel::OnSearch() {
    m_strKeyword = m_wndSearch.GetKeyword();
    ApplyFilter();
}

void SageSplitRulePanel::OnPill() {
    int nIndex = m_wndPills.GetSelectedIndex();
    m_nFilter = (nIndex >= 0 && nIndex < SAGE_CUSTOMER_SPLIT_FILTER_COUNT)
        ? static_cast<SageCustomerSplitFilter>(nIndex) : SAGE_CUSTOMER_SPLIT_FILTER_ALL;
    ApplyFilter();
}

void SageSplitRulePanel::OnRevert() {
    Revert();
}

void SageSplitRulePanel::OnSave() {
    CWnd* pParent = GetParent();
    if (pParent != NULL && ::IsWindow(pParent->GetSafeHwnd()))
        pParent->SendMessage(WM_SAGE_CUSTOMER_SAVE_RULES, 0, 0);
}

BOOL SageSplitRulePanel::OnEraseBkgnd(CDC* pDC) {
    CRect rectClient;
    GetClientRect(&rectClient);
    pDC->FillSolidRect(rectClient, SAGE_COLOR_PANEL);
    CBrush brushBorder(SAGE_COLOR_BORDER);
    pDC->FrameRect(rectClient, &brushBorder);
    pDC->FillSolidRect(m_rectHeaderLine, SAGE_COLOR_LIST_GRID);
    pDC->FillSolidRect(m_rectFilterLine, SAGE_COLOR_LIST_GRID);
    pDC->FillSolidRect(m_rectFooterLine, SAGE_COLOR_LIST_GRID);
    return TRUE;
}

HBRUSH SageSplitRulePanel::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    HBRUSH hBrush = CWnd::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)))
        return hBrush;
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    pDC->SetBkColor(SAGE_COLOR_PANEL);
    return SageUiResources::GetBrush(SAGE_BG_PANEL);
}
