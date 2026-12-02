#include "pch.h"
#include "app/ui/panels/SageCompanyNamesPanel.h"
#include "app/core/customer/SageCustomerSettings.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"
#include <algorithm>

namespace {

bool IsLowerLedgerName(const SageCompanyNameDto& left, const SageCompanyNameDto& right) {
    return left.strLedgerName.Compare(right.strLedgerName) < 0;
}

SageGridColumnSpec MakeColumn(LPCWSTR pszLabel, int nWidth, UINT nAlign) {
    SageGridColumnSpec column;
    column.pszLabel = pszLabel;
    column.nWidth = nWidth;
    column.nAlign = nAlign;
    return column;
}

void NotifyParent(CWnd* pWnd, UINT nMessage) {
    CWnd* pParent = pWnd->GetParent();
    if (pParent != NULL && ::IsWindow(pParent->GetSafeHwnd()))
        pParent->SendMessage(nMessage, 0, 0);
}

}

BEGIN_MESSAGE_MAP(SageCompanyNamesPanel, CWnd)
    ON_WM_CREATE()
    ON_WM_ERASEBKGND()
    ON_WM_CTLCOLOR()
    ON_MESSAGE(WM_SAGE_GRID_CELL_CLICKED, &SageCompanyNamesPanel::OnGridCellClicked)
    ON_MESSAGE(WM_SAGE_GRID_VISIBLE_ROWS_CHANGED, &SageCompanyNamesPanel::OnGridVisibleRowsChanged)
    ON_COMMAND(ID_SAGE_CUSTOMER_NAMES_SEARCH_CMD, &SageCompanyNamesPanel::OnSearch)
    ON_BN_CLICKED(ID_SAGE_CUSTOMER_NAMES_ADD, &SageCompanyNamesPanel::OnAdd)
    ON_BN_CLICKED(ID_SAGE_CUSTOMER_NAMES_REVERT, &SageCompanyNamesPanel::OnRevert)
    ON_BN_CLICKED(ID_SAGE_CUSTOMER_NAMES_SAVE, &SageCompanyNamesPanel::OnSave)
    ON_EN_KILLFOCUS(ID_SAGE_CUSTOMER_NAMES_CELL_EDIT, &SageCompanyNamesPanel::OnCellEditKillFocus)
END_MESSAGE_MAP()

SageCompanyNamesPanel::SageCompanyNamesPanel()
    : m_bBusy(FALSE)
    , m_nEditRow(SAGE_GRID_NO_ROW)
    , m_nEditColumn(SAGE_GRID_NO_COLUMN) {
}

BOOL SageCompanyNamesPanel::Create(CWnd* pParent, UINT nId) {
    CRect rectEmpty(0, 0, 0, 0);
    return CWnd::CreateEx(0, AfxRegisterWndClass(0), NULL, WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, rectEmpty, pParent, nId);
}

int SageCompanyNamesPanel::OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;
    CreateControls();
    UpdateHeader();
    UpdateFooter();
    return 0;
}

void SageCompanyNamesPanel::CreateControls() {
    CRect r(0, 0, 0, 0);
    CFont* pFont = SageUiResources::GetFont(SAGE_FONT_CONTENT);
    m_wndTitle.Create(SAGE_UI_CUSTOMER_NAMES_TITLE, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndTitle.SetFontRole(SAGE_FONT_HEADER);
    m_wndTitle.SetBackgroundRole(SAGE_BG_PANEL);
    m_wndMissingBadge.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_CUSTOMER_NAMES_BADGE);
    m_wndMissingBadge.SetSurfaceColor(SAGE_COLOR_PANEL);
    m_wndSearch.CreateBox(this, ID_SAGE_CUSTOMER_NAMES_SEARCH_BOX, ID_SAGE_CUSTOMER_NAMES_SEARCH_EDIT);
    m_wndSearch.SetCommand(ID_SAGE_CUSTOMER_NAMES_SEARCH_CMD);
    m_wndSearch.SetPlaceholder(SAGE_UI_CUSTOMER_NAMES_SEARCH_PLACEHOLDER);
    m_wndSearch.SetFont(pFont);
    m_wndAddBtn.Create(SAGE_UI_CUSTOMER_ADD, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, r, this, ID_SAGE_CUSTOMER_NAMES_ADD);
    m_wndAddBtn.SetVariant(SAGE_BUTTON_SECONDARY);
    m_wndAddBtn.SetIcon(SAGE_BUTTON_ICON_ADD);
    m_wndGrid.Create(this, ID_SAGE_CUSTOMER_NAMES_GRID);
    m_wndGrid.ModifyStyle(0, WS_CLIPSIBLINGS);
    m_wndGrid.SetGroupRowVisible(FALSE);
    SageGridBadgeStyle missing;
    missing.clrBackground = SAGE_COLOR_INLINE_WARN_BG;
    missing.clrBorder = SAGE_COLOR_INLINE_WARN_BORDER;
    missing.clrText = SAGE_COLOR_INLINE_WARN_TEXT;
    m_wndGrid.SetBadgeStyle(SAGE_CUSTOMER_BADGE_MISSING, missing);
    m_wndGrid.SetDataSource(this);
    m_wndCellEdit.Create(WS_CHILD | ES_AUTOHSCROLL, r, this, ID_SAGE_CUSTOMER_NAMES_CELL_EDIT);
    m_wndCellEdit.SetFont(SageUiResources::GetFont(SAGE_FONT_LIST));
    m_wndCellEdit.ApplyTextInset();
    m_wndChanged.Create(L"", WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndChanged.SetFontRole(SAGE_FONT_CAPTION);
    m_wndChanged.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndChanged.SetBackgroundRole(SAGE_BG_PANEL);
    m_wndRevertBtn.Create(SAGE_UI_CUSTOMER_REVERT, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, r, this, ID_SAGE_CUSTOMER_NAMES_REVERT);
    m_wndRevertBtn.SetVariant(SAGE_BUTTON_GHOST);
    m_wndRevertBtn.SetIcon(SAGE_BUTTON_ICON_RESET);
    m_wndSaveBtn.Create(SAGE_UI_CUSTOMER_SAVE, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, r, this, ID_SAGE_CUSTOMER_NAMES_SAVE);
    m_wndSaveBtn.SetVariant(SAGE_BUTTON_PRIMARY);
    for (CSageButton* pButton : { &m_wndAddBtn, &m_wndRevertBtn, &m_wndSaveBtn })
        pButton->SetFont(pFont);
}

int SageCompanyNamesPanel::MeasureText(const CString& strText, SageFontRole nFont) {
    CClientDC dc(this);
    CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(nFont));
    int nWidth = dc.GetTextExtent(strText).cx;
    dc.SelectObject(pOldFont);
    return nWidth;
}

void SageCompanyNamesPanel::ApplyColumns() {
    std::vector<SageGridColumnSpec> arrColumns(SAGE_COMPANY_COL_COUNT);
    arrColumns[SAGE_COMPANY_COL_LEDGER] = MakeColumn(SAGE_UI_CUSTOMER_COL_LEDGER, SAGE_CUSTOMER_COL_LEDGER_WIDTH, DT_LEFT);
    arrColumns[SAGE_COMPANY_COL_FORMAL] = MakeColumn(SAGE_UI_CUSTOMER_COL_FORMAL, SAGE_CUSTOMER_COL_FORMAL_WIDTH, DT_LEFT);
    arrColumns[SAGE_COMPANY_COL_SHORT] = MakeColumn(SAGE_UI_CUSTOMER_COL_SHORT, SAGE_CUSTOMER_COL_SHORT_WIDTH, DT_LEFT);
    arrColumns[SAGE_COMPANY_COL_PROFESSORS] = MakeColumn(SAGE_UI_CUSTOMER_COL_PROFESSORS, SAGE_CUSTOMER_COL_PROFESSORS_WIDTH, DT_RIGHT);
    arrColumns[SAGE_COMPANY_COL_STATUS] = MakeColumn(SAGE_UI_CUSTOMER_COL_STATUS, SAGE_CUSTOMER_COL_STATUS_WIDTH, DT_CENTER);
    m_wndGrid.SetColumns(arrColumns, std::vector<CString>(), 0);
    m_wndGrid.SetRowCount(static_cast<int>(m_arrRows.size()));
}

void SageCompanyNamesPanel::Layout(const CRect& rectPanel) {
    CancelEdit();
    MoveWindow(rectPanel);
    CRect rectClient;
    GetClientRect(&rectClient);
    CRect rectInner(rectClient);
    rectInner.DeflateRect(SAGE_BORDER_THICKNESS, SAGE_BORDER_THICKNESS);
    int nHeaderBottom = rectInner.top + SAGE_CARD_HEADER_HEIGHT - SAGE_BORDER_THICKNESS;
    m_rectHeaderLine.SetRect(rectInner.left, nHeaderBottom, rectInner.right, nHeaderBottom + SAGE_BORDER_THICKNESS);
    int nLeft = rectInner.left + SAGE_CUSTOMER_PAD_X;
    int nRight = rectInner.right - SAGE_CUSTOMER_PAD_X;
    int nControlTop = rectInner.top + (SAGE_CARD_HEADER_HEIGHT - SAGE_BUTTON_HEIGHT) / 2;
    m_wndTitle.MoveWindow(nLeft, rectInner.top, MeasureText(SAGE_UI_CUSTOMER_NAMES_TITLE, SAGE_FONT_HEADER), nHeaderBottom - rectInner.top);
    m_wndAddBtn.MoveWindow(nRight - SAGE_CUSTOMER_ADD_BUTTON_WIDTH, nControlTop, SAGE_CUSTOMER_ADD_BUTTON_WIDTH, SAGE_BUTTON_HEIGHT);
    int nSearchLeft = nRight - SAGE_CUSTOMER_ADD_BUTTON_WIDTH - SAGE_CUSTOMER_HEADER_GAP - SAGE_CUSTOMER_NAMES_SEARCH_WIDTH;
    m_wndSearch.MoveWindow(nSearchLeft, nControlTop, SAGE_CUSTOMER_NAMES_SEARCH_WIDTH, SAGE_BUTTON_HEIGHT);
    CRect rectFooter(rectInner.left, rectInner.bottom - SAGE_ORDER_FOOTER_HEIGHT, rectInner.right, rectInner.bottom);
    m_rectFooterLine.SetRect(rectFooter.left, rectFooter.top, rectFooter.right, rectFooter.top + SAGE_BORDER_THICKNESS);
    int nButtonTop = rectFooter.top + (rectFooter.Height() - SAGE_CARD_ACTION_BUTTON_HEIGHT) / 2;
    m_wndSaveBtn.MoveWindow(nRight - SAGE_ORDER_SAVE_BUTTON_WIDTH, nButtonTop, SAGE_ORDER_SAVE_BUTTON_WIDTH, SAGE_CARD_ACTION_BUTTON_HEIGHT);
    int nRevertLeft = nRight - SAGE_ORDER_SAVE_BUTTON_WIDTH - SAGE_PRICE_DETAIL_BUTTON_GAP - SAGE_PRICE_REVERT_BUTTON_WIDTH;
    m_wndRevertBtn.MoveWindow(nRevertLeft, nButtonTop, SAGE_PRICE_REVERT_BUTTON_WIDTH, SAGE_CARD_ACTION_BUTTON_HEIGHT);
    m_wndChanged.MoveWindow(nLeft, rectFooter.top, nRevertLeft - nLeft, rectFooter.Height());
    CRect rectGrid(rectInner.left, m_rectHeaderLine.bottom, rectInner.right, rectFooter.top);
    m_wndGrid.MoveWindow(rectGrid);
    ApplyColumns();
    UpdateHeader();
    Invalidate();
}

void SageCompanyNamesPanel::SetCompanies(const std::vector<SageCompanyNameDto>& arrCompanies) {
    CancelEdit();
    m_arrCompanies = arrCompanies;
    m_arrOriginal = arrCompanies;
    ApplyFilter();
}

const std::vector<SageCompanyNameDto>& SageCompanyNamesPanel::GetCompanies() const {
    return m_arrCompanies;
}

void SageCompanyNamesPanel::CollectChanged(std::vector<SageCompanyNameDto>& arrChanged) {
    CommitEdit();
    arrChanged.clear();
    for (size_t i = 0; i < m_arrCompanies.size() && i < m_arrOriginal.size(); ++i) {
        if (SageCustomerSettings::IsSameNames(m_arrCompanies[i], m_arrOriginal[i]))
            continue;
        SageCompanyNameDto company = m_arrCompanies[i];
        company.strFormalName = SageCustomerSettings::TrimName(company.strFormalName);
        company.strFileShortName = SageCustomerSettings::TrimName(company.strFileShortName);
        arrChanged.push_back(company);
    }
}

BOOL SageCompanyNamesPanel::IsDirty() const {
    return (CountChangedCells() > 0) ? TRUE : FALSE;
}

void SageCompanyNamesPanel::Revert() {
    CancelEdit();
    m_arrCompanies = m_arrOriginal;
    ApplyFilter();
}

void SageCompanyNamesPanel::AcceptChanges() {
    CommitEdit();
    for (SageCompanyNameDto& company : m_arrCompanies) {
        company.strFormalName = SageCustomerSettings::TrimName(company.strFormalName);
        company.strFileShortName = SageCustomerSettings::TrimName(company.strFileShortName);
    }
    m_arrOriginal = m_arrCompanies;
    ApplyFilter();
}

void SageCompanyNamesPanel::AddCompany(const SageCompanyNameDto& company) {
    CancelEdit();
    m_arrCompanies.push_back(company);
    m_arrOriginal.push_back(company);
    std::stable_sort(m_arrCompanies.begin(), m_arrCompanies.end(), IsLowerLedgerName);
    std::stable_sort(m_arrOriginal.begin(), m_arrOriginal.end(), IsLowerLedgerName);
    ApplyFilter();
}

void SageCompanyNamesPanel::SetBusy(BOOL bBusy) {
    m_bBusy = bBusy;
    m_wndGrid.EnableWindow(bBusy ? FALSE : TRUE);
    m_wndAddBtn.EnableWindow(bBusy ? FALSE : TRUE);
    UpdateFooter();
}

void SageCompanyNamesPanel::ApplyFilter() {
    SageCustomerSettings::FilterCompanies(m_arrCompanies, m_strKeyword, m_arrRows);
    m_wndGrid.SetRowCount(static_cast<int>(m_arrRows.size()));
    m_wndGrid.Invalidate(FALSE);
    UpdateHeader();
    UpdateFooter();
}

void SageCompanyNamesPanel::UpdateHeader() {
    int nMissing = SageCustomerSettings::CountMissingFormalName(m_arrCompanies);
    if (nMissing == 0) {
        m_wndMissingBadge.ShowWindow(SW_HIDE);
        return;
    }
    CString strBadge;
    strBadge.Format(SAGE_UI_CUSTOMER_MISSING_FORMAT, nMissing);
    m_wndMissingBadge.SetBadge(strBadge, SAGE_COLOR_INLINE_WARN_BG, SAGE_COLOR_INLINE_WARN_BORDER, SAGE_COLOR_INLINE_WARN_TEXT);
    CRect rectSearch;
    m_wndSearch.GetWindowRect(&rectSearch);
    ScreenToClient(&rectSearch);
    int nWidth = m_wndMissingBadge.GetContentWidth();
    m_wndMissingBadge.MoveWindow(rectSearch.left - SAGE_CUSTOMER_HEADER_GAP - nWidth,
                                 rectSearch.top + (rectSearch.Height() - SAGE_LIST_BADGE_HEIGHT) / 2, nWidth, SAGE_LIST_BADGE_HEIGHT);
    m_wndMissingBadge.ShowWindow(SW_SHOW);
    m_wndMissingBadge.Invalidate();
}

int SageCompanyNamesPanel::CountChangedCells() const {
    int nCount = 0;
    for (size_t i = 0; i < m_arrCompanies.size() && i < m_arrOriginal.size(); ++i) {
        if (m_arrCompanies[i].strFormalName != m_arrOriginal[i].strFormalName)
            ++nCount;
        if (m_arrCompanies[i].strFileShortName != m_arrOriginal[i].strFileShortName)
            ++nCount;
    }
    return nCount;
}

void SageCompanyNamesPanel::UpdateFooter() {
    int nChanged = CountChangedCells();
    CString strChanged;
    if (nChanged > 0)
        strChanged.Format(SAGE_UI_CUSTOMER_CHANGED_CELLS_FORMAT, nChanged);
    m_wndChanged.SetWindowText(strChanged);
    m_wndRevertBtn.EnableWindow((nChanged > 0 && !m_bBusy) ? TRUE : FALSE);
    m_wndSaveBtn.EnableWindow((nChanged > 0 && !m_bBusy) ? TRUE : FALSE);
}

BOOL SageCompanyNamesPanel::FindCell(int nRow, int nColumn, SageGridCell& cell) const {
    if (nRow < 0 || nRow >= static_cast<int>(m_arrRows.size()))
        return FALSE;
    const SageCompanyNameDto& company = m_arrCompanies[m_arrRows[nRow]];
    switch (nColumn) {
    case SAGE_COMPANY_COL_LEDGER:
        cell.strText = company.strLedgerName;
        return TRUE;
    case SAGE_COMPANY_COL_FORMAL:
        cell.strText = company.strFormalName;
        return TRUE;
    case SAGE_COMPANY_COL_SHORT:
        cell.strText = company.strFileShortName;
        return TRUE;
    case SAGE_COMPANY_COL_PROFESSORS:
        cell.strText.Format(SAGE_UI_CUSTOMER_PROFESSOR_COUNT_FORMAT, company.nProfessorCount);
        return TRUE;
    case SAGE_COMPANY_COL_STATUS:
        if (SageCustomerSettings::TrimName(company.strFormalName).IsEmpty()) {
            cell.nStyle = SAGE_GRID_CELL_BADGE;
            cell.nBadge = SAGE_CUSTOMER_BADGE_MISSING;
            cell.strText = SAGE_UI_CUSTOMER_MISSING_BADGE;
        }
        return TRUE;
    default:
        return TRUE;
    }
}

BOOL SageCompanyNamesPanel::IsEditableColumn(int nColumn) const {
    return (nColumn == SAGE_COMPANY_COL_FORMAL || nColumn == SAGE_COMPANY_COL_SHORT) ? TRUE : FALSE;
}

CString& SageCompanyNamesPanel::GetFieldText(SageCompanyNameDto& company, int nColumn) {
    return (nColumn == SAGE_COMPANY_COL_SHORT) ? company.strFileShortName : company.strFormalName;
}

void SageCompanyNamesPanel::BeginEdit(int nRow, int nColumn) {
    if (m_bBusy || nRow < 0 || nRow >= static_cast<int>(m_arrRows.size()) || !IsEditableColumn(nColumn))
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
    m_wndCellEdit.SetWindowText(GetFieldText(m_arrCompanies[m_arrRows[nRow]], nColumn));
    m_wndCellEdit.SetState(SAGE_EDIT_ACTIVE);
    m_wndCellEdit.SetWindowPos(&CWnd::wndTop, rectCell.left, rectCell.top, rectCell.Width(), rectCell.Height(), SWP_SHOWWINDOW);
    m_wndCellEdit.ApplyTextInset();
    m_wndCellEdit.SetFocus();
    m_wndCellEdit.SetSel(0, -1);
}

void SageCompanyNamesPanel::CommitEdit() {
    if (m_nEditRow == SAGE_GRID_NO_ROW)
        return;
    int nRow = m_nEditRow;
    int nColumn = m_nEditColumn;
    m_nEditRow = SAGE_GRID_NO_ROW;
    m_nEditColumn = SAGE_GRID_NO_COLUMN;
    CString strText;
    m_wndCellEdit.GetWindowText(strText);
    m_wndCellEdit.ShowWindow(SW_HIDE);
    if (nRow < static_cast<int>(m_arrRows.size()))
        GetFieldText(m_arrCompanies[m_arrRows[nRow]], nColumn) = strText;
    m_wndGrid.Invalidate(FALSE);
    UpdateHeader();
    UpdateFooter();
}

void SageCompanyNamesPanel::CancelEdit() {
    m_nEditRow = SAGE_GRID_NO_ROW;
    m_nEditColumn = SAGE_GRID_NO_COLUMN;
    if (::IsWindow(m_wndCellEdit.GetSafeHwnd()))
        m_wndCellEdit.ShowWindow(SW_HIDE);
}

void SageCompanyNamesPanel::MoveEdit() {
    int nRow = m_nEditRow;
    int nColumn = m_nEditColumn;
    CommitEdit();
    if (nColumn == SAGE_COMPANY_COL_FORMAL)
        BeginEdit(nRow, SAGE_COMPANY_COL_SHORT);
    else if (nRow + 1 < static_cast<int>(m_arrRows.size()))
        BeginEdit(nRow + 1, SAGE_COMPANY_COL_FORMAL);
}

LRESULT SageCompanyNamesPanel::OnGridCellClicked(WPARAM wParam, LPARAM lParam) {
    BeginEdit(static_cast<int>(wParam), static_cast<int>(lParam));
    return 0;
}

LRESULT SageCompanyNamesPanel::OnGridVisibleRowsChanged(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    UNREFERENCED_PARAMETER(lParam);
    if (m_nEditRow != SAGE_GRID_NO_ROW && ::GetFocus() != m_wndCellEdit.GetSafeHwnd())
        CommitEdit();
    return 0;
}

void SageCompanyNamesPanel::OnCellEditKillFocus() {
    CommitEdit();
}

BOOL SageCompanyNamesPanel::PreTranslateMessage(MSG* pMsg) {
    if (pMsg != NULL && pMsg->message == WM_KEYDOWN) {
        if (pMsg->hwnd == m_wndCellEdit.GetSafeHwnd()) {
            if (pMsg->wParam == VK_TAB || pMsg->wParam == VK_RETURN) {
                MoveEdit();
                return TRUE;
            }
            if (pMsg->wParam == VK_ESCAPE) {
                CancelEdit();
                m_wndGrid.SetFocus();
                return TRUE;
            }
        }
        if (pMsg->wParam == VK_RETURN && m_wndSearch.IsEditMessage(pMsg)) {
            OnSearch();
            return TRUE;
        }
    }
    return CWnd::PreTranslateMessage(pMsg);
}

void SageCompanyNamesPanel::OnSearch() {
    CommitEdit();
    m_strKeyword = m_wndSearch.GetKeyword();
    ApplyFilter();
}

void SageCompanyNamesPanel::OnAdd() {
    CommitEdit();
    NotifyParent(this, WM_SAGE_CUSTOMER_ADD_REQUESTED);
}

void SageCompanyNamesPanel::OnRevert() {
    Revert();
}

void SageCompanyNamesPanel::OnSave() {
    CommitEdit();
    NotifyParent(this, WM_SAGE_CUSTOMER_SAVE_NAMES);
}

BOOL SageCompanyNamesPanel::OnEraseBkgnd(CDC* pDC) {
    CRect rectClient;
    GetClientRect(&rectClient);
    pDC->FillSolidRect(rectClient, SAGE_COLOR_PANEL);
    CBrush brushBorder(SAGE_COLOR_BORDER);
    pDC->FrameRect(rectClient, &brushBorder);
    pDC->FillSolidRect(m_rectHeaderLine, SAGE_COLOR_LIST_GRID);
    pDC->FillSolidRect(m_rectFooterLine, SAGE_COLOR_LIST_GRID);
    return TRUE;
}

HBRUSH SageCompanyNamesPanel::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    HBRUSH hBrush = CWnd::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)) || pWnd->IsKindOf(RUNTIME_CLASS(CSageEdit)))
        return hBrush;
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    pDC->SetBkColor(SAGE_COLOR_PANEL);
    return SageUiResources::GetBrush(SAGE_BG_PANEL);
}
