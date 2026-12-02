#include "pch.h"
#include "app/ui/panels/SageDeliveryBlockPanel.h"
#include "app/core/delivery/SageDeliveryPlanner.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"

namespace {

enum SageDeliveryBlockColumn
{
    SAGE_DELIVERY_BLOCK_COL_NUMBER,
    SAGE_DELIVERY_BLOCK_COL_ORDER_NO,
    SAGE_DELIVERY_BLOCK_COL_ITEM_NAME,
    SAGE_DELIVERY_BLOCK_COL_QUANTITY,
    SAGE_DELIVERY_BLOCK_COL_UNIT,
    SAGE_DELIVERY_BLOCK_COL_UNIT_PRICE,
    SAGE_DELIVERY_BLOCK_COL_SUPPLY,
    SAGE_DELIVERY_BLOCK_COL_COUNT
};

enum SageDeliveryTotalItem
{
    SAGE_DELIVERY_TOTAL_ITEM_SUPPLY,
    SAGE_DELIVERY_TOTAL_ITEM_TAX,
    SAGE_DELIVERY_TOTAL_ITEM_SUM,
    SAGE_DELIVERY_TOTAL_ITEM_COUNT
};

SageGridColumnSpec MakeColumn(LPCWSTR pszLabel, int nWidth, UINT nAlign) {
    SageGridColumnSpec column;
    column.pszLabel = pszLabel;
    column.nWidth = nWidth;
    column.nAlign = nAlign;
    return column;
}

int GetFixedColumnsWidth() {
    return SAGE_DELIVERY_COL_NUMBER_WIDTH + SAGE_DELIVERY_COL_ORDER_NO_WIDTH + SAGE_DELIVERY_COL_QUANTITY_WIDTH
        + SAGE_DELIVERY_COL_UNIT_WIDTH + SAGE_DELIVERY_COL_UNIT_PRICE_WIDTH + SAGE_DELIVERY_COL_SUPPLY_WIDTH;
}

}

BEGIN_MESSAGE_MAP(SageDeliveryBlockPanel, CWnd)
    ON_WM_CREATE()
    ON_WM_ERASEBKGND()
    ON_WM_CTLCOLOR()
    ON_EN_CHANGE(ID_SAGE_DELIVERY_BLOCK_DATE, &SageDeliveryBlockPanel::OnDateChanged)
END_MESSAGE_MAP()

SageDeliveryBlockPanel::SageDeliveryBlockPanel(const CString& strCompany, SageDeliveryBlockDto* pBlock,
                                               const CString& strDefaultDate)
    : m_strCompany(strCompany)
    , m_pBlock(pBlock)
    , m_strDefaultDate(strDefaultDate)
    , m_bDateValid(TRUE)
    , m_nColumnsWidth(0) {
}

BOOL SageDeliveryBlockPanel::Create(CWnd* pParent, UINT nId) {
    CRect rectEmpty(0, 0, 0, 0);
    return CWnd::CreateEx(0, AfxRegisterWndClass(0), NULL, WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
                          rectEmpty, pParent, nId);
}

int SageDeliveryBlockPanel::OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;
    CreateControls();
    return 0;
}

void SageDeliveryBlockPanel::CreateControls() {
    CRect r(0, 0, 0, 0);
    CString strTitle;
    strTitle.Format(SAGE_UI_DELIVERY_BLOCK_TITLE_FORMAT, static_cast<LPCWSTR>(m_strCompany),
                    static_cast<LPCWSTR>(m_pBlock->m_strProfessor));
    CString strCount;
    strCount.Format(SAGE_UI_DELIVERY_BLOCK_COUNT_FORMAT, static_cast<int>(m_pBlock->m_arrItems.size()));

    m_wndTitle.Create(strTitle, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_ENDELLIPSIS | SS_NOPREFIX, r, this);
    m_wndCount.Create(strCount, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
    m_wndChanged.Create(SAGE_UI_DELIVERY_BLOCK_DATE_CHANGED, WS_CHILD | SS_LEFT | SS_CENTERIMAGE, r, this);
    m_wndDateLabel.Create(SAGE_UI_DELIVERY_BLOCK_DATE_LABEL, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
    m_wndDate.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, r, this, ID_SAGE_DELIVERY_BLOCK_DATE);
    m_wndGrid.Create(this, ID_SAGE_DELIVERY_BLOCK_GRID);
    m_wndTotal.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this, ID_SAGE_DELIVERY_BLOCK_TOTAL);

    m_wndTitle.SetFontRole(SAGE_FONT_HEADER);
    m_wndCount.SetFontRole(SAGE_FONT_CAPTION);
    m_wndCount.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndChanged.SetFontRole(SAGE_FONT_CAPTION);
    m_wndChanged.SetTextColorRole(SAGE_TEXT_PRIMARY);
    m_wndDateLabel.SetFontRole(SAGE_FONT_CONTENT);
    m_wndDateLabel.SetTextColorRole(SAGE_TEXT_MUTED);
    for (CSageLabel* pLabel : { &m_wndTitle, &m_wndCount, &m_wndChanged, &m_wndDateLabel })
        pLabel->SetBackgroundRole(SAGE_BG_PANEL);
    m_wndDate.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    m_wndDate.SetMargins(SAGE_LEDGER_EDIT_TEXT_PAD_X, SAGE_LEDGER_EDIT_TEXT_PAD_X);
    m_wndDate.SetWindowText(m_pBlock->m_strDate);

    m_wndGrid.SetGroupRowVisible(FALSE);
    m_wndGrid.SetScrollBarsVisible(FALSE);
    m_wndGrid.SetDataSource(this);
    m_wndGrid.SetRowCount(static_cast<int>(m_pBlock->m_arrItems.size()));
    UpdateTotals();
    UpdateDateState();
}

void SageDeliveryBlockPanel::ApplyColumns(int nTableWidth) {
    if (nTableWidth == m_nColumnsWidth)
        return;
    m_nColumnsWidth = nTableWidth;
    int nItemNameWidth = nTableWidth - GetFixedColumnsWidth();
    if (nItemNameWidth < SAGE_DELIVERY_COL_ITEM_NAME_MIN_WIDTH)
        nItemNameWidth = SAGE_DELIVERY_COL_ITEM_NAME_MIN_WIDTH;

    std::vector<SageGridColumnSpec> arrColumns(SAGE_DELIVERY_BLOCK_COL_COUNT);
    arrColumns[SAGE_DELIVERY_BLOCK_COL_NUMBER] = MakeColumn(SAGE_UI_DELIVERY_COL_NUMBER, SAGE_DELIVERY_COL_NUMBER_WIDTH, DT_CENTER);
    arrColumns[SAGE_DELIVERY_BLOCK_COL_ORDER_NO] = MakeColumn(SAGE_UI_DELIVERY_COL_ORDER_NO, SAGE_DELIVERY_COL_ORDER_NO_WIDTH, DT_CENTER);
    arrColumns[SAGE_DELIVERY_BLOCK_COL_ITEM_NAME] = MakeColumn(SAGE_UI_DELIVERY_COL_ITEM_NAME, nItemNameWidth, DT_LEFT);
    arrColumns[SAGE_DELIVERY_BLOCK_COL_QUANTITY] = MakeColumn(SAGE_UI_DELIVERY_COL_QUANTITY, SAGE_DELIVERY_COL_QUANTITY_WIDTH, DT_RIGHT);
    arrColumns[SAGE_DELIVERY_BLOCK_COL_UNIT] = MakeColumn(SAGE_UI_DELIVERY_COL_UNIT, SAGE_DELIVERY_COL_UNIT_WIDTH, DT_CENTER);
    arrColumns[SAGE_DELIVERY_BLOCK_COL_UNIT_PRICE] = MakeColumn(SAGE_UI_DELIVERY_COL_UNIT_PRICE, SAGE_DELIVERY_COL_UNIT_PRICE_WIDTH, DT_RIGHT);
    arrColumns[SAGE_DELIVERY_BLOCK_COL_SUPPLY] = MakeColumn(SAGE_UI_DELIVERY_COL_SUPPLY, SAGE_DELIVERY_COL_SUPPLY_WIDTH, DT_RIGHT);
    m_wndGrid.SetColumns(arrColumns, std::vector<CString>(), 0);
    m_wndGrid.SetRowCount(static_cast<int>(m_pBlock->m_arrItems.size()));
}

void SageDeliveryBlockPanel::UpdateTotals() {
    std::vector<SageSummaryBarItem> arrItems(SAGE_DELIVERY_TOTAL_ITEM_COUNT);
    arrItems[SAGE_DELIVERY_TOTAL_ITEM_SUPPLY].strLabel = SAGE_UI_DELIVERY_TOTAL_SUPPLY;
    arrItems[SAGE_DELIVERY_TOTAL_ITEM_SUPPLY].strValue = SageLedgerFormatter::FormatMoney(SageDeliveryPlanner::CalcBlockSupply(*m_pBlock));
    arrItems[SAGE_DELIVERY_TOTAL_ITEM_TAX].strLabel = SAGE_UI_DELIVERY_TOTAL_TAX;
    arrItems[SAGE_DELIVERY_TOTAL_ITEM_TAX].strValue = SageLedgerFormatter::FormatMoney(SageDeliveryPlanner::CalcBlockTax(*m_pBlock));
    arrItems[SAGE_DELIVERY_TOTAL_ITEM_SUM].strLabel = SAGE_UI_DELIVERY_TOTAL_SUM;
    arrItems[SAGE_DELIVERY_TOTAL_ITEM_SUM].strValue = SageLedgerFormatter::FormatMoney(SageDeliveryPlanner::CalcBlockTotal(*m_pBlock));
    arrItems[SAGE_DELIVERY_TOTAL_ITEM_SUM].strUnit = SAGE_UI_DELIVERY_WON_UNIT;
    arrItems[SAGE_DELIVERY_TOTAL_ITEM_SUM].bHighlight = TRUE;
    m_wndTotal.SetItems(arrItems);
}

int SageDeliveryBlockPanel::CalcHeight() const {
    return SAGE_DELIVERY_BLOCK_HEADER_HEIGHT
        + m_wndGrid.CalcHeightForRows(static_cast<int>(m_pBlock->m_arrItems.size()))
        + SAGE_DELIVERY_BLOCK_PAD + SAGE_DELIVERY_BLOCK_TOTAL_HEIGHT + SAGE_DELIVERY_BLOCK_PAD;
}

int SageDeliveryBlockPanel::MeasureText(const CString& strText, SageFontRole nRole) {
    CClientDC dc(this);
    CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(nRole));
    int nWidth = dc.GetTextExtent(strText).cx;
    dc.SelectObject(pOldFont);
    return nWidth;
}

void SageDeliveryBlockPanel::Layout(const CRect& rectPanel) {
    MoveWindow(rectPanel);
    if (!::IsWindow(m_wndGrid.GetSafeHwnd()))
        return;
    int nWidth = rectPanel.Width();
    int nPad = SAGE_DELIVERY_BLOCK_PAD;
    int nHeaderTop = (SAGE_DELIVERY_BLOCK_HEADER_HEIGHT - SAGE_EDIT_HEIGHT) / 2;

    m_rectDateBox.SetRect(nWidth - nPad - SAGE_DELIVERY_BLOCK_DATE_WIDTH, nHeaderTop,
                          nWidth - nPad, nHeaderTop + SAGE_EDIT_HEIGHT);
    CClientDC dc(this);
    CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    TEXTMETRIC tm = {};
    dc.GetTextMetrics(&tm);
    dc.SelectObject(pOldFont);
    CRect rectInner(m_rectDateBox);
    rectInner.DeflateRect(SAGE_EDIT_BORDER_WIDTH, SAGE_EDIT_BORDER_WIDTH);
    m_wndDate.MoveWindow(rectInner.left, rectInner.top + (rectInner.Height() - tm.tmHeight) / 2,
                         rectInner.Width(), tm.tmHeight);

    int nDateLabelWidth = MeasureText(SAGE_UI_DELIVERY_BLOCK_DATE_LABEL, SAGE_FONT_CONTENT);
    int nDateLabelLeft = m_rectDateBox.left - SAGE_DELIVERY_CONTROL_GAP - nDateLabelWidth;
    m_wndDateLabel.MoveWindow(nDateLabelLeft, nHeaderTop, nDateLabelWidth, SAGE_EDIT_HEIGHT);
    int nChangedWidth = MeasureText(SAGE_UI_DELIVERY_BLOCK_DATE_CHANGED, SAGE_FONT_CAPTION);
    m_wndChanged.MoveWindow(nDateLabelLeft - SAGE_DELIVERY_CONTROL_GAP - nChangedWidth, nHeaderTop,
                            nChangedWidth, SAGE_EDIT_HEIGHT);

    CString strTitle;
    m_wndTitle.GetWindowText(strTitle);
    CString strCount;
    m_wndCount.GetWindowText(strCount);
    int nCountWidth = MeasureText(strCount, SAGE_FONT_CAPTION);
    int nTitleMax = nDateLabelLeft - SAGE_DELIVERY_CONTROL_GAP * 2 - nChangedWidth - nCountWidth - nPad * 2;
    int nTitleWidth = MeasureText(strTitle, SAGE_FONT_HEADER);
    if (nTitleWidth > nTitleMax)
        nTitleWidth = (nTitleMax > 0) ? nTitleMax : 0;
    int nHeaderHeight = SAGE_DELIVERY_BLOCK_HEADER_HEIGHT - SAGE_BORDER_THICKNESS * 2;
    m_wndTitle.MoveWindow(nPad, SAGE_BORDER_THICKNESS, nTitleWidth, nHeaderHeight);
    m_wndCount.MoveWindow(nPad + nTitleWidth + SAGE_DELIVERY_CONTROL_GAP, SAGE_BORDER_THICKNESS, nCountWidth, nHeaderHeight);

    int nTableWidth = nWidth - SAGE_BORDER_THICKNESS * 2;
    ApplyColumns(nTableWidth);
    int nGridHeight = m_wndGrid.CalcHeightForRows(static_cast<int>(m_pBlock->m_arrItems.size()));
    m_wndGrid.MoveWindow(SAGE_BORDER_THICKNESS, SAGE_DELIVERY_BLOCK_HEADER_HEIGHT, nTableWidth, nGridHeight);
    int nTotalTop = SAGE_DELIVERY_BLOCK_HEADER_HEIGHT + nGridHeight + nPad;
    m_wndTotal.MoveWindow(nPad, nTotalTop, nWidth - nPad * 2, SAGE_DELIVERY_BLOCK_TOTAL_HEIGHT);
    Invalidate();
}

BOOL SageDeliveryBlockPanel::OnEraseBkgnd(CDC* pDC) {
    CRect rectClient;
    GetClientRect(&rectClient);
    pDC->FillSolidRect(rectClient, SAGE_COLOR_PANEL);
    CBrush brushBorder(SAGE_COLOR_BORDER);
    pDC->FrameRect(rectClient, &brushBorder);
    pDC->FillSolidRect(SAGE_BORDER_THICKNESS, SAGE_DELIVERY_BLOCK_HEADER_HEIGHT - SAGE_BORDER_THICKNESS,
                       rectClient.Width() - SAGE_BORDER_THICKNESS * 2, SAGE_BORDER_THICKNESS, SAGE_COLOR_LIST_GRID);
    CBrush brushDate(m_bDateValid ? SAGE_COLOR_BORDER : SAGE_COLOR_ERROR);
    pDC->FrameRect(m_rectDateBox, &brushDate);
    return TRUE;
}

HBRUSH SageDeliveryBlockPanel::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    HBRUSH hBrush = CWnd::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)))
        return hBrush;
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    pDC->SetBkColor(SAGE_COLOR_PANEL);
    return SageUiResources::GetBrush(SAGE_BG_PANEL);
}

void SageDeliveryBlockPanel::OnDateChanged() {
    CString strDate;
    m_wndDate.GetWindowText(strDate);
    strDate.Trim();
    m_pBlock->m_strDate = strDate;
    UpdateDateState();
}

void SageDeliveryBlockPanel::UpdateDateState() {
    m_bDateValid = SageDeliveryPlanner::IsValidDate(m_pBlock->m_strDate);
    m_wndChanged.ShowWindow((m_pBlock->m_strDate != m_strDefaultDate) ? SW_SHOW : SW_HIDE);
    if (!m_rectDateBox.IsRectEmpty())
        InvalidateRect(m_rectDateBox);
}

BOOL SageDeliveryBlockPanel::FindCell(int nRow, int nColumn, SageGridCell& cell) const {
    if (nRow < 0 || nRow >= static_cast<int>(m_pBlock->m_arrItems.size()))
        return FALSE;
    const SageDeliveryItemDto& item = m_pBlock->m_arrItems[nRow];
    switch (nColumn) {
    case SAGE_DELIVERY_BLOCK_COL_NUMBER:
        cell.strText = SageLedgerFormatter::FormatInteger(nRow + 1);
        return TRUE;
    case SAGE_DELIVERY_BLOCK_COL_ORDER_NO:
        cell.strText = item.m_strOrderNo;
        return TRUE;
    case SAGE_DELIVERY_BLOCK_COL_ITEM_NAME:
        cell.strText = item.m_strItemName;
        return TRUE;
    case SAGE_DELIVERY_BLOCK_COL_QUANTITY:
        cell.strText = SageLedgerFormatter::FormatInteger(item.m_nQuantity);
        return TRUE;
    case SAGE_DELIVERY_BLOCK_COL_UNIT:
        cell.strText = item.m_strUnit;
        return TRUE;
    case SAGE_DELIVERY_BLOCK_COL_UNIT_PRICE:
    case SAGE_DELIVERY_BLOCK_COL_SUPPLY:
        if (!item.m_bHasUnitPrice) {
            cell.nStyle = SAGE_GRID_CELL_EMPTY_MARK;
            return TRUE;
        }
        cell.strText = SageLedgerFormatter::FormatMoney((nColumn == SAGE_DELIVERY_BLOCK_COL_UNIT_PRICE)
            ? item.m_nUnitPrice : SageDeliveryPlanner::CalcLineSupply(item));
        return TRUE;
    default:
        return FALSE;
    }
}
