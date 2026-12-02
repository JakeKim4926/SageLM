#include "pch.h"
#include "app/ui/panels/SageStatementSheetCardPanel.h"
#include "app/ui/statement/SageStatementViewDefine.h"
#include "app/ui/drawing/SageUiResources.h"
#include "app/core/statement/SageStatementAmount.h"
#include "app/core/ledger/SageLedgerFormatter.h"

namespace {

enum SageStatementCardColumn
{
    SAGE_STATEMENT_CARD_COL_ITEM_NAME,
    SAGE_STATEMENT_CARD_COL_QUANTITY,
    SAGE_STATEMENT_CARD_COL_SUPPLY,
    SAGE_STATEMENT_CARD_COL_MOVE,
    SAGE_STATEMENT_CARD_COL_COUNT
};

int CountVisibleRows(const SageStatementBoardSheetDto& sheet) {
    int nLines = static_cast<int>(sheet.m_arrLines.size());
    return (nLines > SAGE_STATEMENT_MAX_LINES_PER_SHEET) ? SAGE_STATEMENT_MAX_LINES_PER_SHEET : nLines;
}

BOOL HasMoreLinesThanSheet(const SageStatementBoardSheetDto& sheet) {
    return (static_cast<int>(sheet.m_arrLines.size()) > SAGE_STATEMENT_MAX_LINES_PER_SHEET) ? TRUE : FALSE;
}

SageGridColumnSpec MakeColumn(LPCWSTR pszLabel, int nWidth, UINT nAlign) {
    SageGridColumnSpec column;
    column.pszLabel = pszLabel;
    column.nWidth = nWidth;
    column.nAlign = nAlign;
    return column;
}

}

BEGIN_MESSAGE_MAP(SageStatementSheetCardPanel, CWnd)
    ON_WM_CREATE()
    ON_WM_ERASEBKGND()
    ON_WM_CTLCOLOR()
    ON_EN_CHANGE(ID_SAGE_STATEMENT_CARD_DATE, &SageStatementSheetCardPanel::OnDateChanged)
    ON_BN_CLICKED(ID_SAGE_STATEMENT_CARD_DELETE, &SageStatementSheetCardPanel::OnDeleteClicked)
    ON_MESSAGE(WM_SAGE_GRID_CELL_CLICKED, &SageStatementSheetCardPanel::OnGridCellClicked)
END_MESSAGE_MAP()

SageStatementSheetCardPanel::SageStatementSheetCardPanel(int nSheetIndex, HWND hNotifyWnd)
    : m_nSheetIndex(nSheetIndex)
    , m_hNotifyWnd(hNotifyWnd)
    , m_bEditable(TRUE)
    , m_nColumnsWidth(0)
    , m_bApplyingDate(FALSE) {
}

BOOL SageStatementSheetCardPanel::Create(CWnd* pParent, UINT nId) {
    CRect rectEmpty(0, 0, 0, 0);
    return CWnd::CreateEx(0, AfxRegisterWndClass(0), NULL, WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, rectEmpty, pParent, nId);
}

int SageStatementSheetCardPanel::OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;
    CreateControls();
    return 0;
}

void SageStatementSheetCardPanel::CreateControls() {
    CRect r(0, 0, 0, 0);
    CString strTitle;
    strTitle.Format(SAGE_UI_STATEMENT_SHEET_TITLE_FORMAT, m_nSheetIndex + 1);
    m_wndTitle.Create(strTitle, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndTitle.SetFontRole(SAGE_FONT_HEADER);
    m_wndTitle.SetBackgroundRole(SAGE_BG_PANEL);
    m_wndDate.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, r, this, ID_SAGE_STATEMENT_CARD_DATE);
    m_wndDate.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    m_wndBadge.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this, ID_SAGE_STATEMENT_CARD_BADGE);
    m_wndBadge.SetCornerRadius(SAGE_BADGE_RADIUS * 2);
    m_wndLines.Create(L"", WS_CHILD | WS_VISIBLE | SS_RIGHT | SS_CENTERIMAGE, r, this);
    m_wndLines.SetFontRole(SAGE_FONT_CAPTION);
    m_wndLines.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndLines.SetBackgroundRole(SAGE_BG_PANEL);
    m_wndGrid.Create(this, ID_SAGE_STATEMENT_CARD_GRID);
    m_wndGrid.SetGroupRowVisible(FALSE);
    m_wndGrid.SetScrollBarsVisible(FALSE);
    m_wndGrid.SetDataSource(this);
    m_wndAmount.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this, ID_SAGE_STATEMENT_CARD_AMOUNT);
    m_wndDelete.Create(SAGE_UI_STATEMENT_DELETE_SHEET, WS_CHILD | BS_OWNERDRAW, r, this, ID_SAGE_STATEMENT_CARD_DELETE);
    m_wndDelete.SetFont(SageUiResources::GetFont(SAGE_FONT_LIST));
    m_wndDelete.SetVariant(SAGE_BUTTON_GHOST);
    m_wndDelete.SetIcon(SAGE_BUTTON_ICON_DELETE);
    CString strEmpty;
    strEmpty.Format(SAGE_UI_STATEMENT_EMPTY_CARD_FORMAT, m_nSheetIndex + 1);
    m_wndEmptyNote.Create(strEmpty, WS_CHILD | SS_CENTER | SS_NOPREFIX, r, this, ID_SAGE_STATEMENT_CARD_EMPTY_NOTE);
    m_wndEmptyNote.SetFontRole(SAGE_FONT_LIST);
    m_wndEmptyNote.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndEmptyNote.SetBackgroundRole(SAGE_BG_PANEL);
}

void SageStatementSheetCardPanel::ShowSheet(const SageStatementBoardSheetDto& sheet, const SageStatementSheetStateDto& state,
                                            const std::vector<int>& arrTargetQuantities) {
    m_arrTargetQuantities = arrTargetQuantities;
    if (HasMoreLinesThanSheet(sheet) != HasMoreLinesThanSheet(m_sheet))
        m_nColumnsWidth = 0;
    m_sheet = sheet;
    m_state = state;
    CString strCurrent;
    m_wndDate.GetWindowText(strCurrent);
    if (strCurrent != sheet.m_strDate) {
        m_bApplyingDate = TRUE;
        m_wndDate.SetWindowText(sheet.m_strDate);
        m_bApplyingDate = FALSE;
    }
    m_wndDate.SetState(state.m_bDateValid ? SAGE_EDIT_NORMAL : SAGE_EDIT_ERROR);
    CString strLines;
    strLines.Format(SAGE_UI_STATEMENT_SHEET_LINES_FORMAT, static_cast<int>(sheet.m_arrLines.size()), SAGE_STATEMENT_MAX_LINES_PER_SHEET);
    m_wndLines.SetWindowText(strLines);
    m_wndLines.Invalidate();
    m_wndGrid.SetScrollBarsVisible(HasMoreLinesThanSheet(sheet));
    m_wndGrid.SetRowCount(static_cast<int>(sheet.m_arrLines.size()));
    m_wndGrid.Invalidate();
    ApplyBadge();
    ApplyAmounts();
    BOOL bEmpty = IsEmptySheet();
    m_wndGrid.ShowWindow(bEmpty ? SW_HIDE : SW_SHOW);
    m_wndAmount.ShowWindow(bEmpty ? SW_HIDE : SW_SHOW);
    m_wndLines.ShowWindow(bEmpty ? SW_HIDE : SW_SHOW);
    m_wndEmptyNote.ShowWindow(bEmpty ? SW_SHOW : SW_HIDE);
    m_wndDelete.ShowWindow(bEmpty ? SW_SHOW : SW_HIDE);
    Invalidate();
}

void SageStatementSheetCardPanel::SetEditable(BOOL bEditable) {
    m_bEditable = bEditable;
    m_wndDate.EnableWindow(bEditable);
    m_wndDelete.EnableWindow(bEditable);
}

BOOL SageStatementSheetCardPanel::IsEmptySheet() const {
    return m_sheet.m_arrLines.empty() ? TRUE : FALSE;
}

BOOL SageStatementSheetCardPanel::HasViolation() const {
    return (m_state.m_bOverLimit || m_state.m_nSameTotalSheet != SAGE_STATEMENT_NO_INDEX || m_state.m_bUnitPriceOver ||
            m_state.m_bLinesOver) ? TRUE : FALSE;
}

void SageStatementSheetCardPanel::ApplyBadge() {
    CString strBadge;
    if (m_state.m_bOverLimit) {
        strBadge = SAGE_UI_STATEMENT_BADGE_OVER_LIMIT;
    } else if (m_state.m_nSameTotalSheet != SAGE_STATEMENT_NO_INDEX) {
        strBadge.Format(SAGE_UI_STATEMENT_BADGE_SAME_TOTAL_FORMAT, m_state.m_nSameTotalSheet + 1);
    } else if (m_state.m_bUnitPriceOver) {
        strBadge = SAGE_UI_STATEMENT_BADGE_UNIT_PRICE;
    } else if (m_state.m_bLinesOver) {
        strBadge = SAGE_UI_STATEMENT_BADGE_LINES;
    }
    if (!strBadge.IsEmpty()) {
        m_wndBadge.SetBadge(strBadge, SAGE_COLOR_STATUS_BG_ERROR, SAGE_COLOR_DANGER_BORDER, SAGE_COLOR_INLINE_ERROR_TEXT);
        return;
    }
    switch (m_state.m_nBadge) {
    case SAGE_STATEMENT_BADGE_TARGET:
        m_wndBadge.SetBadge(SAGE_UI_STATEMENT_BADGE_TARGET, SAGE_COLOR_BADGE_BG_SUCCESS, SAGE_COLOR_STATUS_CARD_BORDER_SUCCESS,
                            SAGE_COLOR_STATUS_CARD_TEXT_SUCCESS);
        return;
    case SAGE_STATEMENT_BADGE_OUTSIDE:
        strBadge = SAGE_UI_STATEMENT_BADGE_OUTSIDE;
        break;
    case SAGE_STATEMENT_BADGE_REMAINDER:
        strBadge = SAGE_UI_STATEMENT_BADGE_REMAINDER;
        break;
    case SAGE_STATEMENT_BADGE_EMPTY:
        strBadge = SAGE_UI_STATEMENT_BADGE_EMPTY;
        break;
    default:
        break;
    }
    m_wndBadge.SetBadge(strBadge, SAGE_COLOR_LIST_HEADER, SAGE_COLOR_LIST_HEADER_BORDER, SAGE_COLOR_TEXT_MUTED);
}

void SageStatementSheetCardPanel::ApplyAmounts() {
    SageAmountBoxContent content;
    content.strFirstLabel = SAGE_UI_STATEMENT_AMOUNT_SUPPLY;
    content.strFirstValue = SageLedgerFormatter::FormatMoney(m_state.m_nSupply);
    content.strSecondLabel = SAGE_UI_STATEMENT_AMOUNT_TAX;
    content.strSecondValue = SageLedgerFormatter::FormatMoney(m_state.m_nTax);
    content.strTotalLabel = SAGE_UI_STATEMENT_AMOUNT_TOTAL;
    content.strTotalValue = SageLedgerFormatter::FormatMoney(m_state.m_nTotal);
    content.strUnit = SAGE_UI_STATEMENT_WON_UNIT;
    m_wndAmount.SetContent(content);
}

void SageStatementSheetCardPanel::ApplyColumns(int nTableWidth) {
    if (nTableWidth == m_nColumnsWidth)
        return;
    m_nColumnsWidth = nTableWidth;
    int nScrollWidth = HasMoreLinesThanSheet(m_sheet) ? SAGE_SCROLLBAR_THICKNESS : 0;
    int nItemNameWidth = nTableWidth - nScrollWidth - SAGE_STATEMENT_COL_CARD_QUANTITY_WIDTH - SAGE_STATEMENT_COL_CARD_SUPPLY_WIDTH
        - SAGE_STATEMENT_COL_CARD_MOVE_WIDTH;
    if (nItemNameWidth < SAGE_STATEMENT_COL_ITEM_NAME_MIN_WIDTH)
        nItemNameWidth = SAGE_STATEMENT_COL_ITEM_NAME_MIN_WIDTH;
    std::vector<SageGridColumnSpec> arrColumns(SAGE_STATEMENT_CARD_COL_COUNT);
    arrColumns[SAGE_STATEMENT_CARD_COL_ITEM_NAME] = MakeColumn(SAGE_UI_STATEMENT_COL_ITEM_NAME, nItemNameWidth, DT_LEFT);
    arrColumns[SAGE_STATEMENT_CARD_COL_QUANTITY] = MakeColumn(SAGE_UI_STATEMENT_COL_QUANTITY, SAGE_STATEMENT_COL_CARD_QUANTITY_WIDTH, DT_RIGHT);
    arrColumns[SAGE_STATEMENT_CARD_COL_SUPPLY] = MakeColumn(SAGE_UI_STATEMENT_COL_SUPPLY, SAGE_STATEMENT_COL_CARD_SUPPLY_WIDTH, DT_RIGHT);
    arrColumns[SAGE_STATEMENT_CARD_COL_MOVE] = MakeColumn(L"", SAGE_STATEMENT_COL_CARD_MOVE_WIDTH, DT_CENTER);
    m_wndGrid.SetColumns(arrColumns, std::vector<CString>(), 0);
    m_wndGrid.SetRowCount(static_cast<int>(m_sheet.m_arrLines.size()));
}

int SageStatementSheetCardPanel::CalcHeight() const {
    if (IsEmptySheet())
        return SAGE_STATEMENT_CARD_HEADER_HEIGHT + SAGE_STATEMENT_CARD_EMPTY_HEIGHT;
    return SAGE_STATEMENT_CARD_HEADER_HEIGHT + m_wndGrid.CalcHeightForRows(CountVisibleRows(m_sheet))
        + SAGE_STATEMENT_CARD_AMOUNT_MARGIN * 2 + SAGE_STATEMENT_CARD_AMOUNT_HEIGHT;
}

int SageStatementSheetCardPanel::MeasureText(const CString& strText, SageFontRole nRole) {
    CClientDC dc(this);
    CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(nRole));
    int nWidth = dc.GetTextExtent(strText).cx;
    dc.SelectObject(pOldFont);
    return nWidth;
}

void SageStatementSheetCardPanel::Layout(const CRect& rectPanel) {
    MoveWindow(rectPanel);
    if (!::IsWindow(m_wndGrid.GetSafeHwnd()))
        return;
    int nWidth = rectPanel.Width();
    int nHeaderTop = (SAGE_STATEMENT_CARD_HEADER_HEIGHT - SAGE_EDIT_HEIGHT) / 2;
    int nX = SAGE_STATEMENT_CARD_PAD_X;
    m_wndTitle.MoveWindow(nX, nHeaderTop, SAGE_STATEMENT_CARD_TITLE_WIDTH, SAGE_EDIT_HEIGHT);
    nX += SAGE_STATEMENT_CARD_TITLE_WIDTH + SAGE_STATEMENT_CARD_GAP_X;
    m_wndDate.MoveWindow(nX, nHeaderTop, SAGE_STATEMENT_CARD_DATE_WIDTH, SAGE_EDIT_HEIGHT);
    m_wndDate.ApplyTextInset();
    nX += SAGE_STATEMENT_CARD_DATE_WIDTH + SAGE_STATEMENT_CARD_GAP_X;
    CString strLines;
    m_wndLines.GetWindowText(strLines);
    int nLinesWidth = MeasureText(strLines, SAGE_FONT_CAPTION);
    int nLinesLeft = nWidth - SAGE_STATEMENT_CARD_PAD_X - nLinesWidth;
    m_wndLines.MoveWindow(nLinesLeft, nHeaderTop, nLinesWidth, SAGE_EDIT_HEIGHT);
    int nBadgeWidth = m_wndBadge.GetContentWidth();
    if (nX + nBadgeWidth > nLinesLeft - SAGE_STATEMENT_CARD_GAP_X)
        nBadgeWidth = (nLinesLeft - SAGE_STATEMENT_CARD_GAP_X > nX) ? nLinesLeft - SAGE_STATEMENT_CARD_GAP_X - nX : 0;
    m_wndBadge.MoveWindow(nX, nHeaderTop, nBadgeWidth, SAGE_EDIT_HEIGHT);
    int nDeleteWidth = MeasureText(SAGE_UI_STATEMENT_DELETE_SHEET, SAGE_FONT_LIST) + SAGE_ICON_SIZE + SAGE_ICON_TEXT_GAP
        + SAGE_STATEMENT_CARD_DELETE_PAD * 2;
    m_wndDelete.MoveWindow(nWidth - SAGE_STATEMENT_CARD_PAD_X - nDeleteWidth,
                           (SAGE_STATEMENT_CARD_HEADER_HEIGHT - SAGE_STATEMENT_CARD_DELETE_HEIGHT) / 2, nDeleteWidth,
                           SAGE_STATEMENT_CARD_DELETE_HEIGHT);
    m_wndEmptyNote.MoveWindow(SAGE_STATEMENT_CARD_EMPTY_PAD_X, SAGE_STATEMENT_CARD_HEADER_HEIGHT + SAGE_STATEMENT_CARD_PAD_X,
                              nWidth - SAGE_STATEMENT_CARD_EMPTY_PAD_X * 2,
                              SAGE_STATEMENT_CARD_EMPTY_HEIGHT - SAGE_STATEMENT_CARD_PAD_X * 2);

    int nTableWidth = nWidth - SAGE_BORDER_THICKNESS * 2;
    ApplyColumns(nTableWidth);
    int nGridHeight = m_wndGrid.CalcHeightForRows(CountVisibleRows(m_sheet));
    m_wndGrid.MoveWindow(SAGE_BORDER_THICKNESS, SAGE_STATEMENT_CARD_HEADER_HEIGHT, nTableWidth, nGridHeight);
    int nAmountTop = SAGE_STATEMENT_CARD_HEADER_HEIGHT + nGridHeight + SAGE_STATEMENT_CARD_AMOUNT_MARGIN;
    m_wndAmount.MoveWindow(SAGE_STATEMENT_CARD_AMOUNT_MARGIN, nAmountTop, nWidth - SAGE_STATEMENT_CARD_AMOUNT_MARGIN * 2,
                           SAGE_STATEMENT_CARD_AMOUNT_HEIGHT);
    Invalidate();
}

BOOL SageStatementSheetCardPanel::OnEraseBkgnd(CDC* pDC) {
    CRect rectClient;
    GetClientRect(&rectClient);
    pDC->FillSolidRect(rectClient, SAGE_COLOR_PANEL);
    CBrush brushBorder(HasViolation() ? SAGE_COLOR_ERROR : SAGE_COLOR_BORDER);
    pDC->FrameRect(rectClient, &brushBorder);
    pDC->FillSolidRect(SAGE_BORDER_THICKNESS, SAGE_STATEMENT_CARD_HEADER_HEIGHT - SAGE_BORDER_THICKNESS,
                       rectClient.Width() - SAGE_BORDER_THICKNESS * 2, SAGE_BORDER_THICKNESS, SAGE_COLOR_LIST_GRID);
    return TRUE;
}

HBRUSH SageStatementSheetCardPanel::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    HBRUSH hBrush = CWnd::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)) || pWnd->IsKindOf(RUNTIME_CLASS(CSageEdit)))
        return hBrush;
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    pDC->SetBkColor(SAGE_COLOR_PANEL);
    return SageUiResources::GetBrush(SAGE_BG_PANEL);
}

void SageStatementSheetCardPanel::OnDateChanged() {
    if (m_bApplyingDate || !::IsWindow(m_hNotifyWnd))
        return;
    CString strDate;
    m_wndDate.GetWindowText(strDate);
    strDate.Trim();
    ::SendMessage(m_hNotifyWnd, WM_SAGE_STATEMENT_SHEET_DATE_CHANGED, static_cast<WPARAM>(m_nSheetIndex),
                  reinterpret_cast<LPARAM>(strDate.GetString()));
}

BOOL SageStatementSheetCardPanel::FindCell(int nRow, int nColumn, SageGridCell& cell) const {
    if (nRow < 0 || nRow >= static_cast<int>(m_sheet.m_arrLines.size()))
        return FALSE;
    const SageStatementItemDto& line = m_sheet.m_arrLines[nRow];
    switch (nColumn) {
    case SAGE_STATEMENT_CARD_COL_ITEM_NAME:
        cell.nStyle = SAGE_GRID_CELL_TAG_TEXT;
        cell.strText = line.m_strItemName;
        if (nRow < static_cast<int>(m_arrTargetQuantities.size()) && line.m_nQuantity < m_arrTargetQuantities[nRow])
            cell.strTag.Format(SAGE_UI_STATEMENT_SPLIT_TAG_FORMAT, line.m_nQuantity, m_arrTargetQuantities[nRow]);
        return TRUE;
    case SAGE_STATEMENT_CARD_COL_QUANTITY:
        cell.strText.Format(SAGE_UI_STATEMENT_QUANTITY_FORMAT, SageLedgerFormatter::FormatInteger(line.m_nQuantity).GetString(),
                            line.m_strUnit.GetString());
        return TRUE;
    case SAGE_STATEMENT_CARD_COL_SUPPLY:
        cell.strText = SageLedgerFormatter::FormatMoney(CalcLineSupply(line));
        return TRUE;
    case SAGE_STATEMENT_CARD_COL_MOVE:
        if (!m_bEditable)
            return FALSE;
        cell.nStyle = SAGE_GRID_CELL_MENU_BUTTON;
        cell.strText = SAGE_UI_STATEMENT_MOVE;
        return TRUE;
    default:
        return FALSE;
    }
}

void SageStatementSheetCardPanel::OnDeleteClicked() {
    if (m_bEditable && ::IsWindow(m_hNotifyWnd))
        ::SendMessage(m_hNotifyWnd, WM_SAGE_STATEMENT_SHEET_DELETE_REQUESTED, static_cast<WPARAM>(m_nSheetIndex), 0);
}

LRESULT SageStatementSheetCardPanel::OnGridCellClicked(WPARAM wParam, LPARAM lParam) {
    int nRow = static_cast<int>(wParam);
    if (!m_bEditable || static_cast<int>(lParam) != SAGE_STATEMENT_CARD_COL_MOVE || !::IsWindow(m_hNotifyWnd))
        return 0;
    CRect rectCell;
    if (!m_wndGrid.FindCellRect(nRow, SAGE_STATEMENT_CARD_COL_MOVE, rectCell))
        return 0;
    m_wndGrid.ClientToScreen(&rectCell);
    SageStatementMoveRequest request;
    request.nSheet = m_nSheetIndex;
    request.nLine = nRow;
    request.ptAnchor = CPoint(rectCell.right, rectCell.bottom);
    ::SendMessage(m_hNotifyWnd, WM_SAGE_STATEMENT_MOVE_REQUESTED, 0, reinterpret_cast<LPARAM>(&request));
    return 0;
}
