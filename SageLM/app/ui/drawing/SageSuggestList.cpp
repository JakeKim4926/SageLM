#include "pch.h"
#include "app/ui/drawing/SageSuggestList.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"

namespace {

constexpr UINT SAGE_SUGGEST_TEXT_FORMAT = DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX;

BOOL IsBoldAt(const std::vector<BOOL>& arrBold, int nIndex) {
    return (nIndex >= 0 && nIndex < static_cast<int>(arrBold.size())) ? arrBold[nIndex] : FALSE;
}

}

BEGIN_MESSAGE_MAP(CSageSuggestList, CWnd)
    ON_WM_ERASEBKGND()
    ON_WM_PAINT()
    ON_WM_SIZE()
    ON_WM_LBUTTONDOWN()
    ON_WM_MOUSEWHEEL()
    ON_WM_VSCROLL()
END_MESSAGE_MAP()

CSageSuggestList::CSageSuggestList()
    : m_pDataSource(NULL)
    , m_nRowCount(0)
    , m_nSelected(0)
    , m_nTopRow(0) {
}

BOOL CSageSuggestList::Create(CWnd* pParent, UINT nId) {
    CRect rectEmpty(0, 0, 0, 0);
    if (!CWnd::CreateEx(0, AfxRegisterWndClass(0, ::LoadCursor(NULL, IDC_ARROW)), NULL,
                        WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, rectEmpty, pParent, nId))
        return FALSE;
    return m_wndVScroll.Create(this, SAGE_SCROLLBAR_VERTICAL);
}

void CSageSuggestList::SetDataSource(ISageSuggestDataSource* pDataSource) {
    m_pDataSource = pDataSource;
}

void CSageSuggestList::SetHeader(const CString& strCaption, const CString& strFirstLabel, const CString& strSecondLabel) {
    m_strCaption = strCaption;
    m_strFirstLabel = strFirstLabel;
    m_strSecondLabel = strSecondLabel;
    Invalidate(FALSE);
}

void CSageSuggestList::SetRowCount(int nRowCount) {
    m_nRowCount = (nRowCount > 0) ? nRowCount : 0;
    m_nSelected = 0;
    m_nTopRow = 0;
    UpdateScrollBar();
    Invalidate(FALSE);
}

int CSageSuggestList::GetRowCount() const {
    return m_nRowCount;
}

int CSageSuggestList::GetSelectedIndex() const {
    return (m_nSelected >= 0 && m_nSelected < m_nRowCount) ? m_nSelected : -1;
}

int CSageSuggestList::CalcHeight(int nRowCount) {
    int nVisible = (nRowCount < SAGE_SUGGEST_MAX_VISIBLE_ROWS) ? nRowCount : SAGE_SUGGEST_MAX_VISIBLE_ROWS;
    return SAGE_BORDER_THICKNESS * 2 + SAGE_SUGGEST_HEADER_HEIGHT + nVisible * SAGE_SUGGEST_ROW_HEIGHT;
}

void CSageSuggestList::MoveSelection(int nDelta) {
    if (m_nRowCount == 0)
        return;
    int nSelected = m_nSelected + nDelta;
    if (nSelected < 0)
        nSelected = 0;
    if (nSelected >= m_nRowCount)
        nSelected = m_nRowCount - 1;
    m_nSelected = nSelected;
    EnsureSelectionVisible();
    Invalidate(FALSE);
}

CRect CSageSuggestList::GetRowsRect() const {
    CRect rectClient;
    GetClientRect(&rectClient);
    rectClient.DeflateRect(SAGE_BORDER_THICKNESS, SAGE_BORDER_THICKNESS);
    rectClient.top += SAGE_SUGGEST_HEADER_HEIGHT;
    if (IsScrollable())
        rectClient.right -= SAGE_SCROLLBAR_THICKNESS;
    return rectClient;
}

int CSageSuggestList::GetVisibleRowCount() const {
    CRect rectClient;
    GetClientRect(&rectClient);
    int nHeight = rectClient.Height() - SAGE_BORDER_THICKNESS * 2 - SAGE_SUGGEST_HEADER_HEIGHT;
    return (nHeight > 0) ? nHeight / SAGE_SUGGEST_ROW_HEIGHT : 0;
}

BOOL CSageSuggestList::IsScrollable() const {
    return (m_nRowCount > SAGE_SUGGEST_MAX_VISIBLE_ROWS) ? TRUE : FALSE;
}

void CSageSuggestList::ScrollToTopRow(int nTopRow) {
    int nMaxTop = m_nRowCount - GetVisibleRowCount();
    if (nTopRow > nMaxTop)
        nTopRow = nMaxTop;
    if (nTopRow < 0)
        nTopRow = 0;
    if (nTopRow == m_nTopRow)
        return;
    m_nTopRow = nTopRow;
    UpdateScrollBar();
    Invalidate(FALSE);
}

void CSageSuggestList::EnsureSelectionVisible() {
    int nVisible = GetVisibleRowCount();
    if (m_nSelected < m_nTopRow)
        ScrollToTopRow(m_nSelected);
    else if (nVisible > 0 && m_nSelected >= m_nTopRow + nVisible)
        ScrollToTopRow(m_nSelected - nVisible + 1);
}

void CSageSuggestList::UpdateScrollBar() {
    if (!::IsWindow(m_wndVScroll.GetSafeHwnd()))
        return;
    if (!IsScrollable()) {
        m_wndVScroll.ShowWindow(SW_HIDE);
        return;
    }
    CRect rectRows = GetRowsRect();
    m_wndVScroll.MoveWindow(rectRows.right, rectRows.top, SAGE_SCROLLBAR_THICKNESS, rectRows.Height());
    m_wndVScroll.SetScrollRange(0, m_nRowCount - 1, GetVisibleRowCount(), m_nTopRow);
    m_wndVScroll.ShowWindow(SW_SHOW);
}

void CSageSuggestList::OnSize(UINT nType, int cx, int cy) {
    CWnd::OnSize(nType, cx, cy);
    UpdateScrollBar();
}

BOOL CSageSuggestList::OnEraseBkgnd(CDC* pDC) {
    UNREFERENCED_PARAMETER(pDC);
    return TRUE;
}

void CSageSuggestList::OnPaint() {
    CPaintDC dcPaint(this);
    CRect rectClient;
    GetClientRect(&rectClient);
    CDC dc;
    CBitmap bmp;
    if (!dc.CreateCompatibleDC(&dcPaint) || !bmp.CreateCompatibleBitmap(&dcPaint, rectClient.Width(), rectClient.Height()))
        return;
    CBitmap* pOldBitmap = dc.SelectObject(&bmp);
    int nOldBkMode = dc.SetBkMode(TRANSPARENT);
    dc.FillSolidRect(rectClient, SAGE_COLOR_PANEL);
    CRect rectRows = GetRowsRect();
    DrawHeader(dc, CRect(rectRows.left, rectRows.top - SAGE_SUGGEST_HEADER_HEIGHT, rectRows.right, rectRows.top));
    int nVisible = GetVisibleRowCount();
    for (int i = 0; i < nVisible && m_nTopRow + i < m_nRowCount; ++i) {
        int nTop = rectRows.top + i * SAGE_SUGGEST_ROW_HEIGHT;
        DrawRow(dc, m_nTopRow + i, CRect(rectRows.left, nTop, rectRows.right, nTop + SAGE_SUGGEST_ROW_HEIGHT));
    }
    CBrush brushBorder(SAGE_COLOR_BUTTON_BORDER);
    dc.FrameRect(rectClient, &brushBorder);
    dcPaint.BitBlt(0, 0, rectClient.Width(), rectClient.Height(), &dc, 0, 0, SRCCOPY);
    dc.SetBkMode(nOldBkMode);
    dc.SelectObject(pOldBitmap);
}

void CSageSuggestList::DrawHeader(CDC& dc, const CRect& rectHeader) {
    int nFillRight = rectHeader.right + (IsScrollable() ? SAGE_SCROLLBAR_THICKNESS : 0);
    dc.FillSolidRect(rectHeader.left, rectHeader.top, nFillRight - rectHeader.left, rectHeader.Height(), SAGE_COLOR_LIST_HEADER);
    CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CAPTION));
    dc.SetTextColor(SAGE_COLOR_TEXT_MUTED);
    int nSecondLeft = rectHeader.right - SAGE_SUGGEST_PAD_X - SAGE_SUGGEST_VALUE_WIDTH;
    int nFirstLeft = nSecondLeft - SAGE_SUGGEST_COLUMN_GAP - SAGE_SUGGEST_VALUE_WIDTH;
    CRect rectCaption(rectHeader.left + SAGE_SUGGEST_PAD_X, rectHeader.top, nFirstLeft - SAGE_SUGGEST_COLUMN_GAP, rectHeader.bottom);
    dc.DrawText(m_strCaption, rectCaption, SAGE_SUGGEST_TEXT_FORMAT | DT_LEFT | DT_END_ELLIPSIS);
    CRect rectFirst(nFirstLeft, rectHeader.top, nFirstLeft + SAGE_SUGGEST_VALUE_WIDTH, rectHeader.bottom);
    dc.DrawText(m_strFirstLabel, rectFirst, SAGE_SUGGEST_TEXT_FORMAT | DT_RIGHT);
    CRect rectSecond(nSecondLeft, rectHeader.top, nSecondLeft + SAGE_SUGGEST_VALUE_WIDTH, rectHeader.bottom);
    dc.DrawText(m_strSecondLabel, rectSecond, SAGE_SUGGEST_TEXT_FORMAT | DT_RIGHT);
    dc.SelectObject(pOldFont);
}

void CSageSuggestList::DrawRow(CDC& dc, int nIndex, const CRect& rectRow) {
    SageSuggestRow row;
    if (m_pDataSource == NULL || !m_pDataSource->FindSuggestRow(nIndex, row))
        return;
    BOOL bSelected = (nIndex == m_nSelected) ? TRUE : FALSE;
    if (bSelected) {
        dc.FillSolidRect(rectRow, SAGE_COLOR_LIST_ROW_SELECTED);
        dc.FillSolidRect(rectRow.left, rectRow.top, SAGE_LIST_SELECTION_ACCENT_WIDTH, rectRow.Height(), SAGE_COLOR_PRIMARY);
    }
    CFont* pBaseFont = SageUiResources::GetFont(bSelected ? SAGE_FONT_LIST_SEMIBOLD : SAGE_FONT_LIST);
    CFont* pBoldFont = SageUiResources::GetFont(SAGE_FONT_LIST_BOLD);
    CFont* pOldFont = dc.SelectObject(pBaseFont);
    COLORREF colorText = bSelected ? SAGE_COLOR_PRIMARY_PRESS : SAGE_COLOR_TEXT;
    int nSecondLeft = rectRow.right - SAGE_SUGGEST_PAD_X - SAGE_SUGGEST_VALUE_WIDTH;
    int nFirstLeft = nSecondLeft - SAGE_SUGGEST_COLUMN_GAP - SAGE_SUGGEST_VALUE_WIDTH;
    dc.SetTextColor(colorText);
    DrawMarkedText(dc, row, CRect(rectRow.left + SAGE_SUGGEST_PAD_X, rectRow.top, nFirstLeft - SAGE_SUGGEST_COLUMN_GAP, rectRow.bottom),
                   pBaseFont, pBoldFont);
    DrawValue(dc, row.strFirstValue, CRect(nFirstLeft, rectRow.top, nFirstLeft + SAGE_SUGGEST_VALUE_WIDTH, rectRow.bottom), colorText);
    DrawValue(dc, row.strSecondValue, CRect(nSecondLeft, rectRow.top, nSecondLeft + SAGE_SUGGEST_VALUE_WIDTH, rectRow.bottom),
              SAGE_COLOR_SECONDARY_TEXT);
    dc.SelectObject(pOldFont);
}

void CSageSuggestList::DrawMarkedText(CDC& dc, const SageSuggestRow& row, const CRect& rectText, CFont* pBaseFont, CFont* pBoldFont) {
    int nX = rectText.left;
    int nLength = row.strText.GetLength();
    int nStart = 0;
    while (nStart < nLength && nX < rectText.right) {
        BOOL bBold = IsBoldAt(row.arrBold, nStart);
        int nEnd = nStart + 1;
        while (nEnd < nLength && IsBoldAt(row.arrBold, nEnd) == bBold)
            ++nEnd;
        CString strRun = row.strText.Mid(nStart, nEnd - nStart);
        dc.SelectObject(bBold ? pBoldFont : pBaseFont);
        int nWidth = dc.GetTextExtent(strRun).cx;
        CRect rectRun(nX, rectText.top, rectText.right, rectText.bottom);
        if (nX + nWidth > rectText.right) {
            dc.DrawText(row.strText.Mid(nStart), rectRun, SAGE_SUGGEST_TEXT_FORMAT | DT_LEFT | DT_END_ELLIPSIS);
            break;
        }
        dc.DrawText(strRun, rectRun, SAGE_SUGGEST_TEXT_FORMAT | DT_LEFT);
        nX += nWidth;
        nStart = nEnd;
    }
    dc.SelectObject(pBaseFont);
}

void CSageSuggestList::DrawValue(CDC& dc, const CString& strValue, const CRect& rectValue, COLORREF colorText) {
    BOOL bEmpty = strValue.IsEmpty() ? TRUE : FALSE;
    CString strText = bEmpty ? CString(SAGE_UI_AMOUNT_EMPTY_MARK) : strValue;
    CRect rectText = rectValue;
    dc.SetTextColor(bEmpty ? SAGE_COLOR_TEXT_PLACEHOLDER : colorText);
    dc.DrawText(strText, rectText, SAGE_SUGGEST_TEXT_FORMAT | DT_RIGHT);
}

void CSageSuggestList::OnLButtonDown(UINT nFlags, CPoint point) {
    UNREFERENCED_PARAMETER(nFlags);
    CRect rectRows = GetRowsRect();
    if (!rectRows.PtInRect(point))
        return;
    int nIndex = m_nTopRow + (point.y - rectRows.top) / SAGE_SUGGEST_ROW_HEIGHT;
    if (nIndex < 0 || nIndex >= m_nRowCount)
        return;
    m_nSelected = nIndex;
    Invalidate(FALSE);
    CWnd* pParent = GetParent();
    if (pParent != NULL)
        pParent->SendMessage(WM_SAGE_SUGGEST_CHOSEN, static_cast<WPARAM>(nIndex), 0);
}

BOOL CSageSuggestList::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt) {
    UNREFERENCED_PARAMETER(nFlags);
    UNREFERENCED_PARAMETER(pt);
    UINT nLines = SAGE_GRID_DEFAULT_WHEEL_LINES;
    ::SystemParametersInfo(SPI_GETWHEELSCROLLLINES, 0, &nLines, 0);
    ScrollToTopRow(m_nTopRow - (zDelta / WHEEL_DELTA) * static_cast<int>(nLines));
    return TRUE;
}

void CSageSuggestList::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar) {
    UNREFERENCED_PARAMETER(nPos);
    UNREFERENCED_PARAMETER(pScrollBar);
    int nVisible = GetVisibleRowCount();
    switch (nSBCode) {
    case SB_LINEUP:        ScrollToTopRow(m_nTopRow - 1); break;
    case SB_LINEDOWN:      ScrollToTopRow(m_nTopRow + 1); break;
    case SB_PAGEUP:        ScrollToTopRow(m_nTopRow - nVisible); break;
    case SB_PAGEDOWN:      ScrollToTopRow(m_nTopRow + nVisible); break;
    case SB_THUMBTRACK:
    case SB_THUMBPOSITION: ScrollToTopRow(m_wndVScroll.GetTrackPos()); break;
    default: break;
    }
}
