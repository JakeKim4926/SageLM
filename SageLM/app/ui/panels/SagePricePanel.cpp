#include "pch.h"
#include "app/ui/panels/SagePricePanel.h"
#include "app/core/price/SagePriceCatalog.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"

namespace {

enum SagePriceSummaryItem
{
    SAGE_PRICE_SUMMARY_RESULT,
    SAGE_PRICE_SUMMARY_TOTAL,
    SAGE_PRICE_SUMMARY_COUNT
};

SageGridColumnSpec MakeColumn(LPCWSTR pszLabel, int nWidth, UINT nAlign) {
    SageGridColumnSpec column;
    column.pszLabel = pszLabel;
    column.nWidth = nWidth;
    column.nAlign = nAlign;
    return column;
}

BOOL FindSortColumn(int nGridColumn, SagePriceSortColumn& nSortColumn) {
    switch (nGridColumn) {
    case SAGE_PRICE_COL_NAME:          nSortColumn = SAGE_PRICE_SORT_NAME; return TRUE;
    case SAGE_PRICE_COL_SALE:          nSortColumn = SAGE_PRICE_SORT_SALE; return TRUE;
    case SAGE_PRICE_COL_COST:          nSortColumn = SAGE_PRICE_SORT_COST; return TRUE;
    case SAGE_PRICE_COL_STOCK:         nSortColumn = SAGE_PRICE_SORT_STOCK; return TRUE;
    case SAGE_PRICE_COL_LEAD_TIME:     nSortColumn = SAGE_PRICE_SORT_LEAD_TIME; return TRUE;
    case SAGE_PRICE_COL_EXPECTED_DATE: nSortColumn = SAGE_PRICE_SORT_EXPECTED_DATE; return TRUE;
    default:                           return FALSE;
    }
}

int FindGridColumn(SagePriceSortColumn nSortColumn) {
    switch (nSortColumn) {
    case SAGE_PRICE_SORT_SALE:          return SAGE_PRICE_COL_SALE;
    case SAGE_PRICE_SORT_COST:          return SAGE_PRICE_COL_COST;
    case SAGE_PRICE_SORT_STOCK:         return SAGE_PRICE_COL_STOCK;
    case SAGE_PRICE_SORT_LEAD_TIME:     return SAGE_PRICE_COL_LEAD_TIME;
    case SAGE_PRICE_SORT_EXPECTED_DATE: return SAGE_PRICE_COL_EXPECTED_DATE;
    default:                            return SAGE_PRICE_COL_NAME;
    }
}

void SetMoneyCell(BOOL bHasValue, SageMoney nValue, SageGridCell& cell) {
    if (bHasValue)
        cell.strText = SageLedgerFormatter::FormatMoney(nValue);
    else
        cell.nStyle = SAGE_GRID_CELL_EMPTY_MARK;
}

}

BEGIN_MESSAGE_MAP(SagePricePanel, CWnd)
    ON_WM_CREATE()
    ON_WM_DESTROY()
    ON_WM_ERASEBKGND()
    ON_WM_CTLCOLOR()
    ON_MESSAGE(WM_SAGE_PRICE_LOADED, &SagePricePanel::OnLoaded)
    ON_MESSAGE(WM_SAGE_GRID_SORT_REQUESTED, &SagePricePanel::OnGridSortRequested)
    ON_MESSAGE(WM_SAGE_GRID_SELECTION_CHANGED, &SagePricePanel::OnGridSelectionChanged)
    ON_COMMAND(ID_SAGE_PRICE_SEARCH_CMD, &SagePricePanel::OnSearch)
    ON_COMMAND(ID_SAGE_PRICE_STOCK_PILLS_CMD, &SagePricePanel::OnStockPill)
    ON_COMMAND(ID_SAGE_PRICE_SELECT_ALL_CMD, &SagePricePanel::OnSelectAll)
    ON_COMMAND(ID_SAGE_PRICE_CLEAR_CMD, &SagePricePanel::OnClearSelection)
END_MESSAGE_MAP()

SagePricePanel::SagePricePanel()
    : m_bLoaded(FALSE) {
}

BOOL SagePricePanel::Create(CWnd* pParent, UINT nId) {
    CRect rectEmpty(0, 0, 0, 0);
    return CWnd::CreateEx(0, AfxRegisterWndClass(0), NULL, WS_CHILD | WS_CLIPCHILDREN, rectEmpty, pParent, nId);
}

int SagePricePanel::OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;
    CreateControls();
    ConfigureGrid();
    UpdateSummary();
    UpdateEmptyState();
    return 0;
}

void SagePricePanel::OnDestroy() {
    m_loader.WaitForIdle();
    CWnd::OnDestroy();
}

void SagePricePanel::CreateControls() {
    CRect r(0, 0, 0, 0);
    CFont* pFont = SageUiResources::GetFont(SAGE_FONT_CONTENT);
    m_wndSearch.CreateBox(this, ID_SAGE_PRICE_SEARCH_BOX, ID_SAGE_PRICE_SEARCH_EDIT);
    m_wndSearch.SetCommand(ID_SAGE_PRICE_SEARCH_CMD);
    m_wndSearch.SetPlaceholder(SAGE_UI_PRICE_SEARCH_PLACEHOLDER);
    m_wndSearch.SetFont(pFont);
    m_wndStockLabel.Create(SAGE_UI_PRICE_LABEL_STOCK, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndStockLabel.SetFontRole(SAGE_FONT_CONTENT);
    m_wndStockLabel.SetTextColorRole(SAGE_TEXT_MUTED);
    m_wndStockLabel.SetBackgroundRole(SAGE_BG_APP);
    m_wndStockPills.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW | SS_NOTIFY, r, this, ID_SAGE_PRICE_STOCK_PILLS);
    m_wndStockPills.SetCommand(ID_SAGE_PRICE_STOCK_PILLS_CMD);
    m_wndStockPills.SetFont(pFont);
    std::vector<CString> arrStock;
    arrStock.push_back(SAGE_UI_PRICE_STOCK_ALL);
    arrStock.push_back(SAGE_UI_PRICE_STOCK_YES);
    arrStock.push_back(SAGE_UI_PRICE_STOCK_NO);
    arrStock.push_back(SAGE_UI_PRICE_STOCK_UNKNOWN);
    m_wndStockPills.SetLabels(arrStock);
    m_wndStockPills.SetSelectedIndex(SAGE_PRICE_STOCK_FILTER_ALL);
    m_wndSummary.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this, ID_SAGE_PRICE_SUMMARY);
    m_wndSelection.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this, ID_SAGE_PRICE_SELECTION);
    m_wndSelection.SetCommands(ID_SAGE_PRICE_SELECT_ALL_CMD, ID_SAGE_PRICE_CLEAR_CMD);
    m_wndGrid.Create(this, ID_SAGE_PRICE_GRID);
    m_wndGrid.ModifyStyle(0, WS_CLIPSIBLINGS);
    m_wndEmpty.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_PRICE_EMPTY);
    m_wndDetail.Create(this, ID_SAGE_PRICE_DETAIL);
}

void SagePricePanel::ConfigureGrid() {
    SageGridBadgeStyle yes;
    yes.clrBackground = SAGE_COLOR_BADGE_BG_SUCCESS;
    yes.clrBorder = SAGE_COLOR_STATUS_CARD_BORDER_SUCCESS;
    yes.clrText = SAGE_COLOR_STATUS_CARD_TEXT_SUCCESS;
    m_wndGrid.SetBadgeStyle(SAGE_PRICE_BADGE_YES, yes);
    SageGridBadgeStyle no;
    no.clrBackground = SAGE_COLOR_INLINE_WARN_BG;
    no.clrBorder = SAGE_COLOR_INLINE_WARN_BORDER;
    no.clrText = SAGE_COLOR_INLINE_WARN_TEXT;
    m_wndGrid.SetBadgeStyle(SAGE_PRICE_BADGE_NO, no);
    m_wndGrid.SetGroupRowVisible(FALSE);
    m_wndGrid.SetSortState(FindGridColumn(m_sort.nColumn), m_sort.bAscending);
    m_wndGrid.SetDataSource(this);
}

int SagePricePanel::MeasureText(const CString& strText, SageFontRole nFont) {
    CClientDC dc(this);
    CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(nFont));
    int nWidth = dc.GetTextExtent(strText).cx;
    dc.SelectObject(pOldFont);
    return nWidth;
}

void SagePricePanel::Layout(const CRect& rectPanel) {
    MoveWindow(rectPanel);
    CRect rectClient;
    GetClientRect(&rectClient);
    rectClient.DeflateRect(SAGE_CONTENT_PAD_X, SAGE_CONTENT_PAD_Y);
    CRect rectDetail(rectClient.right - SAGE_PRICE_DETAIL_WIDTH, rectClient.top, rectClient.right, rectClient.bottom);
    m_wndDetail.Layout(rectDetail);
    CRect rectList(rectClient.left, rectClient.top, rectDetail.left - SAGE_PRICE_COLUMN_GAP, rectClient.bottom);
    LayoutTopRow(CRect(rectList.left, rectList.top, rectList.right, rectList.top + SAGE_LEDGER_BAR_HEIGHT));
    int nSelectionTop = rectList.top + SAGE_LEDGER_BAR_HEIGHT + SAGE_LEDGER_TABLE_GAP;
    m_rectTableCard.SetRect(rectList.left, nSelectionTop + SAGE_LEDGER_BAR_HEIGHT + SAGE_LEDGER_TABLE_GAP, rectList.right, rectList.bottom);
    CRect rectGrid(m_rectTableCard);
    rectGrid.DeflateRect(SAGE_BORDER_THICKNESS, SAGE_BORDER_THICKNESS);
    int nNameWidth = rectGrid.Width() - SAGE_PRICE_COL_CHECK_WIDTH - SAGE_PRICE_COL_MONEY_WIDTH * 2 - SAGE_PRICE_COL_STOCK_WIDTH
        - SAGE_PRICE_COL_LEAD_TIME_WIDTH - SAGE_PRICE_COL_DATE_WIDTH - SAGE_SCROLLBAR_THICKNESS;
    if (nNameWidth < SAGE_PRICE_COL_NAME_MIN_WIDTH)
        nNameWidth = SAGE_PRICE_COL_NAME_MIN_WIDTH;
    std::vector<SageGridColumnSpec> arrColumns(SAGE_PRICE_COL_COUNT);
    arrColumns[SAGE_PRICE_COL_CHECK] = MakeColumn(L"", SAGE_PRICE_COL_CHECK_WIDTH, DT_CENTER);
    arrColumns[SAGE_PRICE_COL_CHECK].bSelectionCheck = TRUE;
    arrColumns[SAGE_PRICE_COL_NAME] = MakeColumn(SAGE_UI_PRICE_COL_NAME, nNameWidth, DT_LEFT);
    arrColumns[SAGE_PRICE_COL_SALE] = MakeColumn(SAGE_UI_PRICE_FIELD_SALE, SAGE_PRICE_COL_MONEY_WIDTH, DT_RIGHT);
    arrColumns[SAGE_PRICE_COL_COST] = MakeColumn(SAGE_UI_PRICE_FIELD_COST, SAGE_PRICE_COL_MONEY_WIDTH, DT_RIGHT);
    arrColumns[SAGE_PRICE_COL_STOCK] = MakeColumn(SAGE_UI_PRICE_LABEL_STOCK, SAGE_PRICE_COL_STOCK_WIDTH, DT_CENTER);
    arrColumns[SAGE_PRICE_COL_LEAD_TIME] = MakeColumn(SAGE_UI_PRICE_FIELD_LEAD_TIME, SAGE_PRICE_COL_LEAD_TIME_WIDTH, DT_LEFT);
    arrColumns[SAGE_PRICE_COL_EXPECTED_DATE] = MakeColumn(SAGE_UI_PRICE_FIELD_EXPECTED_DATE, SAGE_PRICE_COL_DATE_WIDTH, DT_CENTER);
    m_wndGrid.SetColumns(arrColumns, std::vector<CString>(), 0);
    m_wndGrid.SetSortState(FindGridColumn(m_sort.nColumn), m_sort.bAscending);
    m_wndGrid.SetRowCount(static_cast<int>(m_arrRows.size()));
    m_wndGrid.MoveWindow(rectGrid);
    CRect rectEmpty(rectGrid);
    rectEmpty.top += SAGE_LIST_HEADER_HEIGHT;
    m_wndEmpty.MoveWindow(rectEmpty);
    UpdateSelectionBar();
    Invalidate();
}

void SagePricePanel::LayoutTopRow(const CRect& rectRow) {
    int nX = rectRow.left;
    m_wndSearch.MoveWindow(nX, rectRow.top, SAGE_PRICE_SEARCH_WIDTH, rectRow.Height());
    nX += SAGE_PRICE_SEARCH_WIDTH + SAGE_LEDGER_FIELD_GAP;
    int nLabelWidth = MeasureText(SAGE_UI_PRICE_LABEL_STOCK, SAGE_FONT_CONTENT);
    m_wndStockLabel.MoveWindow(nX, rectRow.top, nLabelWidth, rectRow.Height());
    nX += nLabelWidth + SAGE_LEDGER_LABEL_GAP;
    m_wndStockPills.MoveWindow(nX, rectRow.top + (rectRow.Height() - SAGE_LEDGER_PILL_HEIGHT) / 2,
                               SAGE_PRICE_STOCK_PILLS_WIDTH, SAGE_LEDGER_PILL_HEIGHT);
    int nSummaryWidth = m_wndSummary.GetContentWidth();
    m_wndSummary.MoveWindow(rectRow.right - nSummaryWidth, rectRow.top, nSummaryWidth, rectRow.Height());
}

BOOL SagePricePanel::OnEraseBkgnd(CDC* pDC) {
    CRect rectClient;
    GetClientRect(&rectClient);
    pDC->FillSolidRect(rectClient, SAGE_COLOR_APP_BACKGROUND);
    if (!m_rectTableCard.IsRectEmpty()) {
        CBrush brushBorder(SAGE_COLOR_BORDER);
        pDC->FillSolidRect(m_rectTableCard, SAGE_COLOR_PANEL);
        pDC->FrameRect(m_rectTableCard, &brushBorder);
    }
    return TRUE;
}

HBRUSH SagePricePanel::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    HBRUSH hBrush = CWnd::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)))
        return hBrush;
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    pDC->SetBkColor(SAGE_COLOR_PANEL);
    return SageUiResources::GetBrush(SAGE_BG_PANEL);
}

BOOL SagePricePanel::PreTranslateMessage(MSG* pMsg) {
    if (pMsg != NULL && pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_RETURN && m_wndSearch.IsEditMessage(pMsg)) {
        OnSearch();
        return TRUE;
    }
    return CWnd::PreTranslateMessage(pMsg);
}

void SagePricePanel::Activate() {
    if (!m_loader.SubmitLoad(GetSafeHwnd()))
        NotifyStatus(SAGE_UI_WORKFLOW_START_FAILED);
    else
        NotifyStatus(SAGE_UI_PRICE_LOADING);
}

BOOL SagePricePanel::IsBusy() const {
    return m_loader.IsBusy();
}

LRESULT SagePricePanel::OnLoaded(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    SagePriceLoadResult* pResult = reinterpret_cast<SagePriceLoadResult*>(lParam);
    if (pResult == NULL)
        return 0;
    __int64 nKeepId = FindSelectedId();
    m_bLoaded = pResult->bSuccess;
    m_strLoadError = pResult->strError;
    if (pResult->bSuccess) {
        m_arrItems.swap(pResult->arrItems);
        SagePriceCatalog::BuildSearchNames(m_arrItems, m_arrSearchNames);
    }
    delete pResult;
    ApplyView(nKeepId);
    CString strStatus;
    if (m_bLoaded)
        strStatus.Format(SAGE_UI_PRICE_LOADED_FORMAT, SageLedgerFormatter::FormatInteger(static_cast<__int64>(m_arrItems.size())).GetString());
    else
        strStatus = m_strLoadError;
    NotifyStatus(strStatus);
    return 0;
}

void SagePricePanel::ApplyView(__int64 nKeepId) {
    SagePriceCatalog::BuildView(m_arrItems, m_arrSearchNames, m_filter, m_sort, m_arrRows);
    m_wndGrid.SetRowCount(static_cast<int>(m_arrRows.size()));
    int nKeepRow = SagePriceCatalog::FindRowById(m_arrItems, m_arrRows, nKeepId);
    if (nKeepRow != SAGE_PRICE_NO_ROW) {
        m_wndGrid.SelectOnlyRow(nKeepRow);
        m_wndGrid.ScrollRowIntoView(nKeepRow);
    }
    m_wndGrid.Invalidate(FALSE);
    UpdateSummary();
    UpdateSelectionBar();
    UpdateDetail();
    UpdateEmptyState();
}

const SagePriceItemDto* SagePricePanel::FindItem(int nRow) const {
    if (nRow < 0 || nRow >= static_cast<int>(m_arrRows.size()))
        return NULL;
    return &m_arrItems[m_arrRows[nRow]];
}

__int64 SagePricePanel::FindSelectedId() const {
    if (m_wndGrid.GetSelection().GetSelectedCount() != SAGE_PRICE_SINGLE_SELECTION)
        return 0;
    const SagePriceItemDto* pItem = FindItem(m_wndGrid.GetSelection().GetFirstSelectedRow());
    return (pItem != NULL) ? pItem->nId : 0;
}

BOOL SagePricePanel::FindCell(int nRow, int nColumn, SageGridCell& cell) const {
    const SagePriceItemDto* pItem = FindItem(nRow);
    if (pItem == NULL)
        return FALSE;
    switch (nColumn) {
    case SAGE_PRICE_COL_NAME:
        cell.strText = pItem->strItemName;
        return TRUE;
    case SAGE_PRICE_COL_SALE:
        SetMoneyCell(pItem->bHasSalePrice, pItem->nSalePrice, cell);
        return TRUE;
    case SAGE_PRICE_COL_COST:
        SetMoneyCell(pItem->bHasCostPrice, pItem->nCostPrice, cell);
        return TRUE;
    case SAGE_PRICE_COL_STOCK:
        if (pItem->nStock == SAGE_PRICE_STOCK_UNKNOWN)
            return TRUE;
        cell.nStyle = SAGE_GRID_CELL_BADGE;
        cell.nBadge = (pItem->nStock == SAGE_PRICE_STOCK_YES) ? SAGE_PRICE_BADGE_YES : SAGE_PRICE_BADGE_NO;
        cell.strText = (pItem->nStock == SAGE_PRICE_STOCK_YES) ? SAGE_UI_PRICE_STOCK_YES : SAGE_UI_PRICE_STOCK_NO;
        return TRUE;
    case SAGE_PRICE_COL_LEAD_TIME:
        cell.strText = pItem->strLeadTime;
        return TRUE;
    case SAGE_PRICE_COL_EXPECTED_DATE:
        cell.strText = pItem->strExpectedDate;
        return TRUE;
    default:
        return TRUE;
    }
}

LRESULT SagePricePanel::OnGridSortRequested(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    SagePriceSortColumn nColumn = SAGE_PRICE_SORT_NAME;
    if (!FindSortColumn(static_cast<int>(wParam), nColumn))
        return 0;
    if (nColumn == m_sort.nColumn)
        m_sort.bAscending = m_sort.bAscending ? FALSE : TRUE;
    else {
        m_sort.nColumn = nColumn;
        m_sort.bAscending = TRUE;
    }
    m_wndGrid.SetSortState(FindGridColumn(m_sort.nColumn), m_sort.bAscending);
    ApplyView(FindSelectedId());
    return 0;
}

LRESULT SagePricePanel::OnGridSelectionChanged(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    UNREFERENCED_PARAMETER(lParam);
    UpdateSelectionBar();
    UpdateDetail();
    return 0;
}

void SagePricePanel::OnSearch() {
    m_filter.strKeyword = m_wndSearch.GetKeyword();
    ApplyView(FindSelectedId());
}

void SagePricePanel::OnStockPill() {
    int nIndex = m_wndStockPills.GetSelectedIndex();
    m_filter.nStock = (nIndex >= 0 && nIndex < SAGE_PRICE_STOCK_FILTER_COUNT)
        ? static_cast<SagePriceStockFilter>(nIndex) : SAGE_PRICE_STOCK_FILTER_ALL;
    ApplyView(FindSelectedId());
}

void SagePricePanel::OnSelectAll() {
    m_wndGrid.SelectAll();
}

void SagePricePanel::OnClearSelection() {
    m_wndGrid.ClearSelection();
}

void SagePricePanel::UpdateSummary() {
    std::vector<SageSummaryBarItem> arrItems(SAGE_PRICE_SUMMARY_COUNT);
    arrItems[SAGE_PRICE_SUMMARY_RESULT].strLabel = SAGE_UI_PRICE_SUMMARY_RESULT;
    arrItems[SAGE_PRICE_SUMMARY_RESULT].strValue = m_bLoaded
        ? SageLedgerFormatter::FormatInteger(static_cast<__int64>(m_arrRows.size())) : CString(SAGE_UI_AMOUNT_EMPTY_MARK);
    arrItems[SAGE_PRICE_SUMMARY_RESULT].strUnit = SAGE_UI_PRICE_UNIT_ITEM;
    arrItems[SAGE_PRICE_SUMMARY_TOTAL].strLabel = SAGE_UI_PRICE_SUMMARY_TOTAL;
    arrItems[SAGE_PRICE_SUMMARY_TOTAL].strValue = m_bLoaded
        ? SageLedgerFormatter::FormatInteger(static_cast<__int64>(m_arrItems.size())) : CString(SAGE_UI_AMOUNT_EMPTY_MARK);
    arrItems[SAGE_PRICE_SUMMARY_TOTAL].strUnit = SAGE_UI_PRICE_UNIT_ITEM;
    m_wndSummary.SetItems(arrItems);
    CRect rectSummary;
    m_wndSummary.GetWindowRect(&rectSummary);
    ScreenToClient(&rectSummary);
    if (rectSummary.IsRectEmpty())
        return;
    int nWidth = m_wndSummary.GetContentWidth();
    m_wndSummary.MoveWindow(rectSummary.right - nWidth, rectSummary.top, nWidth, rectSummary.Height());
}

void SagePricePanel::UpdateSelectionBar() {
    m_wndSelection.SetCounts(m_wndGrid.GetRowCount(), m_wndGrid.GetSelection().GetSelectedCount());
    if (m_rectTableCard.IsRectEmpty())
        return;
    int nWidth = m_wndSelection.GetContentWidth();
    int nTop = m_rectTableCard.top - SAGE_LEDGER_TABLE_GAP - SAGE_LEDGER_BAR_HEIGHT;
    m_wndSelection.MoveWindow(m_rectTableCard.right - nWidth, nTop, nWidth, SAGE_LEDGER_BAR_HEIGHT);
}

void SagePricePanel::UpdateDetail() {
    const SageGridSelection& selection = m_wndGrid.GetSelection();
    if (selection.GetSelectedCount() != SAGE_PRICE_SINGLE_SELECTION) {
        m_wndDetail.ShowNothing();
        return;
    }
    int nRow = selection.GetFirstSelectedRow();
    const SagePriceItemDto* pItem = FindItem(nRow);
    if (pItem == NULL) {
        m_wndDetail.ShowNothing();
        return;
    }
    m_wndDetail.ShowItem(*pItem, nRow + 1);
}

void SagePricePanel::UpdateEmptyState() {
    BOOL bEmpty = m_arrRows.empty() ? TRUE : FALSE;
    if (bEmpty) {
        CString strTitle;
        CString strDescription;
        if (!m_bLoaded && !m_strLoadError.IsEmpty()) {
            strTitle = SAGE_UI_PRICE_LOAD_FAILED;
            strDescription = m_strLoadError;
        }
        else if (!m_filter.strKeyword.IsEmpty()) {
            strTitle.Format(SAGE_UI_PRICE_EMPTY_SEARCH_FORMAT, m_filter.strKeyword.GetString());
            strDescription = SAGE_UI_PRICE_EMPTY_SEARCH_DESC;
        }
        else {
            strTitle = SAGE_UI_PRICE_EMPTY_TITLE;
            strDescription = SAGE_UI_PRICE_EMPTY_DESC;
        }
        m_wndEmpty.SetContent(strTitle, strDescription);
    }
    if (bEmpty)
        m_wndEmpty.SetWindowPos(&CWnd::wndTop, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    else
        m_wndEmpty.ShowWindow(SW_HIDE);
    m_wndEmpty.Invalidate();
}

void SagePricePanel::NotifyStatus(const CString& strStatus) {
    CWnd* pParent = GetParent();
    if (pParent == NULL || !::IsWindow(pParent->GetSafeHwnd()))
        return;
    pParent->SendMessage(WM_SAGE_WORKSPACE_STATUS, 0, reinterpret_cast<LPARAM>(strStatus.GetString()));
}
