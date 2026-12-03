#include "pch.h"
#include "app/ui/drawing/SageGridCtrl.h"
#include "app/ui/drawing/SageUiResources.h"
#include "app/ui/drawing/SageUiStyle.h"
#include "SageDefine.h"

BEGIN_MESSAGE_MAP(CSageGridCtrl, CWnd)
	ON_WM_ERASEBKGND()
	ON_WM_PAINT()
	ON_WM_SIZE()
	ON_WM_VSCROLL()
	ON_WM_HSCROLL()
	ON_WM_MOUSEWHEEL()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_NCCALCSIZE()
	ON_WM_NCPAINT()
	ON_WM_KEYDOWN()
	ON_WM_GETDLGCODE()
END_MESSAGE_MAP()

CSageGridCtrl::CSageGridCtrl()
	: m_pDataSource(NULL)
	, m_nRowCount(0)
	, m_nTopRow(0)
	, m_nScrollOffset(0)
	, m_nFocusRow(SAGE_GRID_NO_ROW)
	, m_nSortColumn(SAGE_GRID_NO_COLUMN)
	, m_bSortAscending(TRUE)
	, m_bGroupRowVisible(TRUE)
	, m_bScrollBarsVisible(TRUE)
	, m_bToggleOnClick(FALSE)
	, m_bOutlineVisible(FALSE)
	, m_bSelectionVisible(TRUE)
	, m_bHeaderChecked(FALSE) {
}

BOOL CSageGridCtrl::Create(CWnd* pParent, UINT nId) {
	CRect rectEmpty(0, 0, 0, 0);
	if (!CWnd::CreateEx(0, AfxRegisterWndClass(CS_DBLCLKS, ::LoadCursor(NULL, IDC_ARROW)), NULL,
			WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_TABSTOP, rectEmpty, pParent, nId))
		return FALSE;
	m_wndVScroll.Create(this, SAGE_SCROLLBAR_VERTICAL);
	m_wndHScroll.Create(this, SAGE_SCROLLBAR_HORIZONTAL);
	return TRUE;
}

void CSageGridCtrl::SetDataSource(const ISageGridDataSource* pDataSource) {
	m_pDataSource = pDataSource;
	if (::IsWindow(GetSafeHwnd()))
		Invalidate(FALSE);
}

void CSageGridCtrl::SetColumns(const std::vector<SageGridColumnSpec>& arrColumns,
							   const std::vector<CString>& arrGroupLabels, int nFrozenCount) {
	m_arrColumns = arrColumns;
	m_arrGroupLabels = arrGroupLabels;

	std::vector<int> arrWidths;
	std::vector<int> arrGroups;
	for (size_t i = 0; i < m_arrColumns.size(); ++i) {
		arrWidths.push_back(m_arrColumns[i].nWidth);
		arrGroups.push_back(m_arrColumns[i].nGroup);
	}
	m_layout.SetColumns(arrWidths, arrGroups, nFrozenCount);
	m_nScrollOffset = 0;
	m_nSortColumn = SAGE_GRID_NO_COLUMN;
	if (::IsWindow(GetSafeHwnd())) {
		LayoutScrollBars();
		Invalidate(FALSE);
	}
}

void CSageGridCtrl::SetBadgeStyle(int nBadge, const SageGridBadgeStyle& style) {
	if (nBadge < 0)
		return;
	if (nBadge >= static_cast<int>(m_arrBadgeStyles.size()))
		m_arrBadgeStyles.resize(nBadge + 1);
	m_arrBadgeStyles[nBadge] = style;
}

void CSageGridCtrl::SetGroupVisible(int nGroup, BOOL bVisible) {
	m_layout.SetGroupVisible(nGroup, bVisible);
	m_nScrollOffset = m_layout.ClampScrollOffset(m_nScrollOffset, GetBodyRect().right - GetScrollViewLeft());
	if (::IsWindow(GetSafeHwnd())) {
		LayoutScrollBars();
		Invalidate(FALSE);
	}
}

void CSageGridCtrl::SetRowCount(int nRowCount) {
	m_nRowCount = (nRowCount < 0) ? 0 : nRowCount;
	m_selection.Reset(m_nRowCount);
	m_nTopRow = 0;
	m_nFocusRow = SAGE_GRID_NO_ROW;
	m_lastNotifiedRows = SageGridRowRange();
	if (!::IsWindow(GetSafeHwnd()))
		return;
	UpdateScrollBars();
	Invalidate(FALSE);
	NotifyParent(WM_SAGE_GRID_SELECTION_CHANGED, 0, 0);
	NotifyVisibleRowsIfChanged();
}

void CSageGridCtrl::SetSortState(int nColumn, BOOL bAscending) {
	m_nSortColumn = nColumn;
	m_bSortAscending = bAscending;
	if (::IsWindow(GetSafeHwnd()))
		Invalidate(FALSE);
}

void CSageGridCtrl::InvalidateRows(int nFirstRow, int nLastRow) {
	if (!::IsWindow(GetSafeHwnd()))
		return;
	SageGridRowRange visible = GetVisibleRows();
	if (visible.nFirst == SAGE_GRID_NO_ROW || nLastRow < visible.nFirst || nFirstRow > visible.nLast)
		return;
	CRect rectBody = GetBodyRect();
	int nFirst = (nFirstRow < visible.nFirst) ? visible.nFirst : nFirstRow;
	int nLast = (nLastRow > visible.nLast) ? visible.nLast : nLastRow;
	CRect rectRows(0, rectBody.top + (nFirst - m_nTopRow) * SAGE_LIST_ROW_HEIGHT,
		rectBody.right, rectBody.top + (nLast - m_nTopRow + 1) * SAGE_LIST_ROW_HEIGHT);
	rectRows.IntersectRect(rectRows, rectBody);
	InvalidateRect(rectRows, FALSE);
}

void CSageGridCtrl::ClearSelection() {
	m_selection.Clear();
	if (::IsWindow(GetSafeHwnd()))
		Invalidate(FALSE);
	NotifyParent(WM_SAGE_GRID_SELECTION_CHANGED, 0, 0);
}

void CSageGridCtrl::SelectAll() {
	m_selection.SelectAll();
	if (::IsWindow(GetSafeHwnd()))
		Invalidate(FALSE);
	NotifyParent(WM_SAGE_GRID_SELECTION_CHANGED, 0, 0);
}

int CSageGridCtrl::GetRowCount() const {
	return m_nRowCount;
}

const SageGridSelection& CSageGridCtrl::GetSelection() const {
	return m_selection;
}

SageGridRowRange CSageGridCtrl::GetVisibleRows() const {
	return SageGridLayout::CalcVisibleRows(m_nTopRow, GetVisibleRowCount(), m_nRowCount);
}

void CSageGridCtrl::SetGroupRowVisible(BOOL bVisible) {
	m_bGroupRowVisible = bVisible;
	if (::IsWindow(GetSafeHwnd())) {
		LayoutScrollBars();
		Invalidate(FALSE);
	}
}

void CSageGridCtrl::SetScrollBarsVisible(BOOL bVisible) {
	m_bScrollBarsVisible = bVisible;
	if (::IsWindow(GetSafeHwnd())) {
		LayoutScrollBars();
		Invalidate(FALSE);
	}
}

BOOL CSageGridCtrl::FindCellRect(int nRow, int nColumn, CRect& rectCell) const {
	CRect rectBody = GetBodyRect();
	if (nRow < m_nTopRow || nRow >= m_nRowCount)
		return FALSE;
	int nTop = rectBody.top + (nRow - m_nTopRow) * SAGE_LIST_ROW_HEIGHT;
	if (nTop + SAGE_LIST_ROW_HEIGHT > rectBody.bottom)
		return FALSE;
	return FindColumnRect(nColumn, nTop, nTop + SAGE_LIST_ROW_HEIGHT, rectCell);
}

void CSageGridCtrl::ScrollRowIntoView(int nRow) {
	EnsureRowVisible(nRow);
}

void CSageGridCtrl::SelectRows(const std::vector<int>& arrRows) {
	m_selection.Clear();
	for (int nRow : arrRows) {
		if (nRow >= 0 && nRow < m_nRowCount && !m_selection.IsSelected(nRow))
			m_selection.Toggle(nRow);
	}
	Invalidate(FALSE);
}

void CSageGridCtrl::SelectOnlyRow(int nRow) {
	if (nRow < 0 || nRow >= m_nRowCount)
		return;
	m_selection.SelectOnly(nRow);
	m_nFocusRow = nRow;
	Invalidate(FALSE);
}

void CSageGridCtrl::SetOutlineVisible(BOOL bVisible) {
	m_bOutlineVisible = bVisible;
	if (::IsWindow(GetSafeHwnd()))
		SetWindowPos(NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

void CSageGridCtrl::SetSelectionVisible(BOOL bVisible) {
	m_bSelectionVisible = bVisible;
	if (::IsWindow(GetSafeHwnd()))
		Invalidate(FALSE);
}

void CSageGridCtrl::SetHeaderChecked(BOOL bChecked) {
	if (m_bHeaderChecked == bChecked)
		return;
	m_bHeaderChecked = bChecked;
	if (::IsWindow(GetSafeHwnd()))
		Invalidate(FALSE);
}

void CSageGridCtrl::SetGroupRowCheckLabel(const CString& strLabel) {
	m_strGroupRowCheckLabel = strLabel;
	if (::IsWindow(GetSafeHwnd()))
		Invalidate(FALSE);
}

void CSageGridCtrl::OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp) {
	CWnd::OnNcCalcSize(bCalcValidRects, lpncsp);
	if (m_bOutlineVisible)
		::InflateRect(&lpncsp->rgrc[0], -SAGE_BORDER_THICKNESS, -SAGE_BORDER_THICKNESS);
}

void CSageGridCtrl::OnNcPaint() {
	CWnd::OnNcPaint();
	if (!m_bOutlineVisible)
		return;
	CRect rectFrame;
	GetWindowRect(&rectFrame);
	rectFrame.OffsetRect(-rectFrame.left, -rectFrame.top);
	CWindowDC dc(this);
	CBrush brushFrame(SAGE_COLOR_LIST_GRID);
	dc.FrameRect(rectFrame, &brushFrame);
}

void CSageGridCtrl::SetToggleOnClick(BOOL bToggle) {
	m_bToggleOnClick = bToggle;
}

int CSageGridCtrl::CalcHeightForRows(int nRowCount) const {
	int nHeight = GetHeaderBottom() + nRowCount * SAGE_LIST_ROW_HEIGHT;
	if (m_bOutlineVisible)
		nHeight += SAGE_BORDER_THICKNESS * 2;
	if (m_bScrollBarsVisible)
		nHeight += SAGE_SCROLLBAR_THICKNESS;
	return nHeight;
}

int CSageGridCtrl::GetGroupRowHeight() const {
	return m_bGroupRowVisible ? SAGE_GRID_GROUP_HEADER_HEIGHT : 0;
}

int CSageGridCtrl::GetHeaderBottom() const {
	return GetGroupRowHeight() + SAGE_LIST_HEADER_HEIGHT;
}

CRect CSageGridCtrl::GetBodyRect() const {
	CRect rectClient;
	if (::IsWindow(GetSafeHwnd()))
		GetClientRect(&rectClient);
	CRect rectBody(rectClient);
	rectBody.top = GetHeaderBottom();
	if (m_bScrollBarsVisible) {
		rectBody.right -= SAGE_SCROLLBAR_THICKNESS;
		rectBody.bottom -= SAGE_SCROLLBAR_THICKNESS;
	}
	if (rectBody.bottom < rectBody.top)
		rectBody.bottom = rectBody.top;
	if (rectBody.right < rectBody.left)
		rectBody.right = rectBody.left;
	return rectBody;
}

int CSageGridCtrl::GetScrollViewLeft() const {
	return m_layout.GetFrozenWidth();
}

int CSageGridCtrl::GetVisibleRowCount() const {
	return SageGridLayout::CalcVisibleRowCount(GetBodyRect().Height(), SAGE_LIST_ROW_HEIGHT);
}

void CSageGridCtrl::LayoutScrollBars() {
	if (!::IsWindow(m_wndVScroll.GetSafeHwnd()))
		return;
	m_wndVScroll.ShowWindow(m_bScrollBarsVisible ? SW_SHOW : SW_HIDE);
	m_wndHScroll.ShowWindow(m_bScrollBarsVisible ? SW_SHOW : SW_HIDE);
	CRect rectClient;
	GetClientRect(&rectClient);
	CRect rectBody = GetBodyRect();
	m_wndVScroll.MoveWindow(rectBody.right, rectBody.top, rectClient.right - rectBody.right, rectBody.Height());
	int nScrollLeft = GetScrollViewLeft();
	if (nScrollLeft > rectBody.right)
		nScrollLeft = rectBody.right;
	m_wndHScroll.MoveWindow(nScrollLeft, rectBody.bottom, rectBody.right - nScrollLeft, rectClient.bottom - rectBody.bottom);
	UpdateScrollBars();
}

void CSageGridCtrl::UpdateScrollBars() {
	if (!::IsWindow(m_wndVScroll.GetSafeHwnd()))
		return;
	int nVisibleRows = SageGridLayout::CalcVisibleRowCount(GetBodyRect().Height(), SAGE_LIST_ROW_HEIGHT);
	int nFullRows = GetBodyRect().Height() / SAGE_LIST_ROW_HEIGHT;
	m_nTopRow = SageGridLayout::ClampTopRow(m_nTopRow, m_nRowCount, nFullRows);

	m_wndVScroll.SetScrollRange(0, (m_nRowCount > 0) ? m_nRowCount - 1 : 0,
		(nFullRows > 0) ? nFullRows : nVisibleRows, m_nTopRow);

	int nScrollViewWidth = GetBodyRect().right - GetScrollViewLeft();
	m_nScrollOffset = m_layout.ClampScrollOffset(m_nScrollOffset, nScrollViewWidth);
	int nContentWidth = m_layout.GetScrollContentWidth();
	m_wndHScroll.SetScrollRange(0, (nContentWidth > 0) ? nContentWidth - 1 : 0,
		(nScrollViewWidth > 0) ? nScrollViewWidth : 0, m_nScrollOffset);
}

void CSageGridCtrl::ScrollToTopRow(int nTopRow) {
	int nFullRows = GetBodyRect().Height() / SAGE_LIST_ROW_HEIGHT;
	int nClamped = SageGridLayout::ClampTopRow(nTopRow, m_nRowCount, nFullRows);
	if (nClamped == m_nTopRow)
		return;
	m_nTopRow = nClamped;
	UpdateScrollBars();
	Invalidate(FALSE);
	NotifyVisibleRowsIfChanged();
}

void CSageGridCtrl::ScrollHorizontally(int nOffset) {
	int nClamped = m_layout.ClampScrollOffset(nOffset, GetBodyRect().right - GetScrollViewLeft());
	if (nClamped == m_nScrollOffset)
		return;
	m_nScrollOffset = nClamped;
	UpdateScrollBars();
	Invalidate(FALSE);
}

void CSageGridCtrl::EnsureRowVisible(int nRow) {
	int nFullRows = GetBodyRect().Height() / SAGE_LIST_ROW_HEIGHT;
	if (nFullRows <= 0)
		return;
	if (nRow < m_nTopRow)
		ScrollToTopRow(nRow);
	else if (nRow >= m_nTopRow + nFullRows)
		ScrollToTopRow(nRow - nFullRows + 1);
}

void CSageGridCtrl::MoveFocusRow(int nRow, BOOL bExtend) {
	if (m_nRowCount <= 0)
		return;
	if (nRow < 0)
		nRow = 0;
	if (nRow >= m_nRowCount)
		nRow = m_nRowCount - 1;
	if (bExtend)
		m_selection.SelectRange(m_selection.GetAnchorRow(), nRow);
	else
		m_selection.SelectOnly(nRow);
	m_nFocusRow = nRow;
	EnsureRowVisible(nRow);
	Invalidate(FALSE);
	NotifyParent(WM_SAGE_GRID_SELECTION_CHANGED, 0, 0);
}

void CSageGridCtrl::NotifyParent(UINT nMessage, WPARAM wParam, LPARAM lParam) {
	CWnd* pParent = GetParent();
	if (pParent == NULL || !::IsWindow(pParent->GetSafeHwnd()))
		return;
	pParent->SendMessage(nMessage, wParam, lParam);
}

void CSageGridCtrl::NotifyVisibleRowsIfChanged() {
	SageGridRowRange visible = GetVisibleRows();
	if (visible.nFirst == m_lastNotifiedRows.nFirst && visible.nLast == m_lastNotifiedRows.nLast)
		return;
	m_lastNotifiedRows = visible;
	if (visible.nFirst == SAGE_GRID_NO_ROW)
		return;
	NotifyParent(WM_SAGE_GRID_VISIBLE_ROWS_CHANGED, static_cast<WPARAM>(visible.nFirst), static_cast<LPARAM>(visible.nLast));
}

int CSageGridCtrl::FindSelectionCheckColumn() const {
	for (size_t i = 0; i < m_arrColumns.size(); ++i) {
		if (m_arrColumns[i].bSelectionCheck)
			return static_cast<int>(i);
	}
	return SAGE_GRID_NO_COLUMN;
}

BOOL CSageGridCtrl::OnEraseBkgnd(CDC* pDC) {
	UNREFERENCED_PARAMETER(pDC);
	return TRUE;
}

void CSageGridCtrl::OnSize(UINT nType, int cx, int cy) {
	CWnd::OnSize(nType, cx, cy);
	LayoutScrollBars();
	Invalidate(FALSE);
	NotifyVisibleRowsIfChanged();
}

void CSageGridCtrl::OnPaint() {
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
	CRect rectBody = GetBodyRect();
	int nSideWidth = rectClient.right - rectBody.right;
	dc.FillSolidRect(rectBody.right, GetGroupRowHeight(), nSideWidth, SAGE_LIST_HEADER_HEIGHT, SAGE_COLOR_LIST_HEADER);
	dc.FillSolidRect(rectBody.right, GetHeaderBottom() - SAGE_LIST_GRID_THICKNESS, nSideWidth,
		SAGE_LIST_GRID_THICKNESS, SAGE_COLOR_LIST_HEADER_BORDER);

	DrawGroupRow(dc);
	DrawHeaderRow(dc);
	DrawBody(dc);
	DrawFrozenBorder(dc, rectBody);

	dcPaint.BitBlt(0, 0, rectClient.Width(), rectClient.Height(), &dc, 0, 0, SRCCOPY);
	dc.SetBkMode(nOldBkMode);
	dc.SelectObject(pOldBitmap);
}

BOOL CSageGridCtrl::FindColumnRect(int nColumn, int nTop, int nBottom, CRect& rectColumn) const {
	int nLeft = 0;
	if (!m_layout.FindColumnLeft(nColumn, m_nScrollOffset, nLeft))
		return FALSE;
	rectColumn.SetRect(nLeft, nTop, nLeft + m_layout.GetColumnWidth(nColumn), nBottom);
	return TRUE;
}

void CSageGridCtrl::DrawGroupRow(CDC& dc) {
	if (!m_bGroupRowVisible)
		return;
	int nGroupCount = static_cast<int>(m_arrGroupLabels.size());
	CRect rectBody = GetBodyRect();
	for (int nGroup = 0; nGroup < nGroupCount; ++nGroup) {
		int nLeft = INT_MAX;
		int nRight = INT_MIN;
		BOOL bFrozenGroup = FALSE;
		for (int nColumn = 0; nColumn < m_layout.GetColumnCount(); ++nColumn) {
			CRect rectColumn;
			if (m_layout.GetColumnGroup(nColumn) != nGroup || !FindColumnRect(nColumn, 0, 0, rectColumn))
				continue;
			bFrozenGroup = m_layout.IsFrozenColumn(nColumn);
			if (rectColumn.left < nLeft)
				nLeft = rectColumn.left;
			if (rectColumn.right > nRight)
				nRight = rectColumn.right;
		}
		if (nLeft >= nRight)
			continue;

		int nSaved = dc.SaveDC();
		if (!bFrozenGroup)
			dc.IntersectClipRect(GetScrollViewLeft(), 0, rectBody.right, SAGE_GRID_GROUP_HEADER_HEIGHT);
		DrawGroupLabel(dc, nGroup, nLeft, nRight);
		dc.RestoreDC(nSaved);
	}
	DrawGroupRowCheck(dc);
}

BOOL CSageGridCtrl::FindGroupRowCheckRect(CRect& rectCheck) const {
	if (m_strGroupRowCheckLabel.IsEmpty() || !m_bGroupRowVisible)
		return FALSE;
	int nRight = 0;
	for (int nColumn = 0; nColumn < m_layout.GetColumnCount(); ++nColumn) {
		if (!m_layout.IsFrozenColumn(nColumn) || m_layout.GetColumnGroup(nColumn) != SAGE_GRID_NO_GROUP)
			break;
		CRect rectColumn;
		if (FindColumnRect(nColumn, 0, 0, rectColumn))
			nRight = rectColumn.right;
	}
	rectCheck.SetRect(SAGE_GRID_GROUP_INSET_X, SAGE_GRID_GROUP_HEADER_HEIGHT - SAGE_GRID_GROUP_LABEL_HEIGHT,
		nRight - SAGE_GRID_GROUP_INSET_X, SAGE_GRID_GROUP_HEADER_HEIGHT - SAGE_LIST_GRID_THICKNESS);
	return (rectCheck.Width() > SAGE_LIST_CHECK_BOX_SIZE) ? TRUE : FALSE;
}

void CSageGridCtrl::DrawGroupRowCheck(CDC& dc) {
	CRect rectCheck;
	if (!FindGroupRowCheckRect(rectCheck))
		return;
	CRect rectBox(0, 0, SAGE_LIST_CHECK_BOX_SIZE, SAGE_LIST_CHECK_BOX_SIZE);
	rectBox.OffsetRect(rectCheck.left, rectCheck.top + (rectCheck.Height() - SAGE_LIST_CHECK_BOX_SIZE) / 2);
	SageUiStyle::DrawCheckBox(dc, rectBox, m_bHeaderChecked);

	CRect rectText(rectBox.right + SAGE_ICON_TEXT_GAP, rectCheck.top, rectCheck.right, rectCheck.bottom);
	CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CAPTION));
	COLORREF clrOld = dc.SetTextColor(SAGE_COLOR_TEXT);
	dc.DrawText(m_strGroupRowCheckLabel, rectText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
	dc.SetTextColor(clrOld);
	dc.SelectObject(pOldFont);
}

void CSageGridCtrl::DrawGroupLabel(CDC& dc, int nGroup, int nLeft, int nRight) {
	CRect rectLabel(nLeft + SAGE_GRID_GROUP_INSET_X,
		SAGE_GRID_GROUP_HEADER_HEIGHT - SAGE_GRID_GROUP_LABEL_HEIGHT,
		nRight - SAGE_GRID_GROUP_INSET_X, SAGE_GRID_GROUP_HEADER_HEIGHT);
	if (rectLabel.Width() <= 0)
		return;
	dc.FillSolidRect(rectLabel.left, rectLabel.bottom - SAGE_LIST_GRID_THICKNESS,
		rectLabel.Width(), SAGE_LIST_GRID_THICKNESS, SAGE_COLOR_GRID_GROUP_LINE);

	CRect rectText(rectLabel);
	rectText.left += SAGE_GRID_GROUP_LABEL_PAD_X;
	rectText.bottom -= SAGE_LIST_GRID_THICKNESS;
	CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CAPTION_BOLD));
	COLORREF clrOld = dc.SetTextColor(SAGE_COLOR_TEXT_MUTED);
	dc.DrawText(m_arrGroupLabels[nGroup], rectText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
	dc.SetTextColor(clrOld);
	dc.SelectObject(pOldFont);
}

void CSageGridCtrl::DrawHeaderRow(CDC& dc) {
	CRect rectBody = GetBodyRect();
	int nTop = GetGroupRowHeight();
	int nBottom = GetHeaderBottom();
	dc.FillSolidRect(0, nTop, rectBody.right, nBottom - nTop, SAGE_COLOR_LIST_HEADER);
	dc.FillSolidRect(0, nBottom - SAGE_LIST_GRID_THICKNESS, rectBody.right, SAGE_LIST_GRID_THICKNESS, SAGE_COLOR_LIST_HEADER_BORDER);

	for (int nPass = 0; nPass < 2; ++nPass) {
		BOOL bFrozenPass = (nPass == 0) ? TRUE : FALSE;
		int nSaved = dc.SaveDC();
		if (!bFrozenPass)
			dc.IntersectClipRect(GetScrollViewLeft(), nTop, rectBody.right, nBottom);
		for (int nColumn = 0; nColumn < m_layout.GetColumnCount(); ++nColumn) {
			if (m_layout.IsFrozenColumn(nColumn) != bFrozenPass)
				continue;
			CRect rectCell;
			if (FindColumnRect(nColumn, nTop, nBottom - SAGE_LIST_GRID_THICKNESS, rectCell))
				DrawHeaderCell(dc, nColumn, rectCell);
		}
		dc.RestoreDC(nSaved);
	}
}

void CSageGridCtrl::DrawHeaderCell(CDC& dc, int nColumn, const CRect& rectCell) {
	const SageGridColumnSpec& column = m_arrColumns[nColumn];
	if (column.bHeaderCheck) {
		CRect rectBox(0, 0, SAGE_LIST_CHECK_BOX_SIZE, SAGE_LIST_CHECK_BOX_SIZE);
		rectBox.OffsetRect(rectCell.left + (rectCell.Width() - SAGE_LIST_CHECK_BOX_SIZE) / 2,
			rectCell.top + (rectCell.Height() - SAGE_LIST_CHECK_BOX_SIZE) / 2);
		SageUiStyle::DrawCheckBox(dc, rectBox, m_bHeaderChecked);
		return;
	}
	CString strLetter = column.pszLetter;
	CString strLabel = column.pszLabel;

	CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CAPTION));
	int nLetterWidth = strLetter.IsEmpty() ? 0 : dc.GetTextExtent(strLetter).cx + SAGE_GRID_HEADER_LETTER_GAP;
	dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_LIST_BOLD));
	int nLabelWidth = dc.GetTextExtent(strLabel).cx;
	BOOL bSorted = (nColumn == m_nSortColumn) ? TRUE : FALSE;
	int nArrowWidth = bSorted ? SAGE_GRID_SORT_ARROW_GAP + SAGE_GRID_SORT_ARROW_WIDTH : 0;
	int nContentWidth = nLetterWidth + nLabelWidth + nArrowWidth;

	CRect rectInner(rectCell);
	rectInner.DeflateRect(SAGE_LIST_CELL_LEFT_PAD, 0, SAGE_LIST_CELL_RIGHT_PAD, 0);
	int nX = rectInner.left;
	if (column.nAlign == DT_CENTER)
		nX = rectInner.left + (rectInner.Width() - nContentWidth) / 2;
	else if (column.nAlign == DT_RIGHT)
		nX = rectInner.right - nContentWidth;
	if (nX < rectInner.left)
		nX = rectInner.left;

	int nSaved = dc.SaveDC();
	dc.IntersectClipRect(rectInner);
	if (nLetterWidth > 0) {
		dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CAPTION));
		dc.SetTextColor(SAGE_COLOR_SECONDARY_TEXT);
		CRect rectLetter(nX, rectCell.top, rectInner.right, rectCell.bottom);
		dc.DrawText(strLetter, rectLetter, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		nX += nLetterWidth;
	}
	dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_LIST_BOLD));
	dc.SetTextColor(SAGE_COLOR_TEXT_MUTED);
	CRect rectLabel(nX, rectCell.top, rectInner.right, rectCell.bottom);
	dc.DrawText(strLabel, rectLabel, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
	if (bSorted)
		DrawSortArrow(dc, nX + nLabelWidth + SAGE_GRID_SORT_ARROW_GAP, rectCell.CenterPoint().y, m_bSortAscending);
	dc.RestoreDC(nSaved);
	dc.SelectObject(pOldFont);
}

void CSageGridCtrl::DrawSortArrow(CDC& dc, int nX, int nCenterY, BOOL bAscending) {
	int nHalfHeight = SAGE_GRID_SORT_ARROW_HEIGHT / 2;
	POINT arrPoints[3];
	if (bAscending) {
		arrPoints[0] = { nX, nCenterY + nHalfHeight };
		arrPoints[1] = { nX + SAGE_GRID_SORT_ARROW_WIDTH, nCenterY + nHalfHeight };
		arrPoints[2] = { nX + SAGE_GRID_SORT_ARROW_WIDTH / 2, nCenterY - nHalfHeight };
	} else {
		arrPoints[0] = { nX, nCenterY - nHalfHeight };
		arrPoints[1] = { nX + SAGE_GRID_SORT_ARROW_WIDTH, nCenterY - nHalfHeight };
		arrPoints[2] = { nX + SAGE_GRID_SORT_ARROW_WIDTH / 2, nCenterY + nHalfHeight };
	}
	CBrush brush(SAGE_COLOR_TEXT_MUTED);
	CPen pen(PS_SOLID, SAGE_LIST_GRID_THICKNESS, SAGE_COLOR_TEXT_MUTED);
	CBrush* pOldBrush = dc.SelectObject(&brush);
	CPen* pOldPen = dc.SelectObject(&pen);
	dc.Polygon(arrPoints, 3);
	dc.SelectObject(pOldPen);
	dc.SelectObject(pOldBrush);
}

void CSageGridCtrl::DrawBody(CDC& dc) {
	CRect rectBody = GetBodyRect();
	SageGridRowRange visible = GetVisibleRows();
	if (visible.nFirst == SAGE_GRID_NO_ROW)
		return;

	int nSaved = dc.SaveDC();
	dc.IntersectClipRect(rectBody);
	for (int nRow = visible.nFirst; nRow <= visible.nLast; ++nRow) {
		int nTop = rectBody.top + (nRow - m_nTopRow) * SAGE_LIST_ROW_HEIGHT;
		CRect rectRow(rectBody.left, nTop, rectBody.right, nTop + SAGE_LIST_ROW_HEIGHT);
		DrawRow(dc, nRow, rectRow);
	}
	dc.RestoreDC(nSaved);
}

void CSageGridCtrl::DrawRow(CDC& dc, int nRow, const CRect& rectRow) {
	BOOL bSelected = (m_bSelectionVisible && m_selection.IsSelected(nRow)) ? TRUE : FALSE;
	COLORREF clrRow = SAGE_COLOR_PANEL;
	if (bSelected)
		clrRow = SAGE_COLOR_LIST_ROW_SELECTED;
	else if ((nRow % 2) == SAGE_GRID_ROW_ALT_PARITY)
		clrRow = SAGE_COLOR_LIST_ROW_ALT;
	dc.FillSolidRect(rectRow, clrRow);
	dc.FillSolidRect(rectRow.left, rectRow.bottom - SAGE_LIST_GRID_THICKNESS, rectRow.Width(),
		SAGE_LIST_GRID_THICKNESS, SAGE_COLOR_LIST_GRID);

	int nCellBottom = rectRow.bottom - SAGE_LIST_GRID_THICKNESS;
	for (int nPass = 0; nPass < 2; ++nPass) {
		BOOL bFrozenPass = (nPass == 0) ? TRUE : FALSE;
		int nSaved = dc.SaveDC();
		if (!bFrozenPass)
			dc.IntersectClipRect(GetScrollViewLeft(), rectRow.top, rectRow.right, rectRow.bottom);
		for (int nColumn = 0; nColumn < m_layout.GetColumnCount(); ++nColumn) {
			if (m_layout.IsFrozenColumn(nColumn) != bFrozenPass)
				continue;
			CRect rectCell;
			if (FindColumnRect(nColumn, rectRow.top, nCellBottom, rectCell))
				DrawCell(dc, nRow, nColumn, rectCell);
		}
		dc.RestoreDC(nSaved);
	}

	if (bSelected)
		dc.FillSolidRect(rectRow.left, rectRow.top, SAGE_LIST_SELECTION_ACCENT_WIDTH, rectRow.Height(), SAGE_COLOR_PRIMARY);
}

void CSageGridCtrl::DrawCell(CDC& dc, int nRow, int nColumn, const CRect& rectCell) {
	const SageGridColumnSpec& column = m_arrColumns[nColumn];
	if (column.bSelectionCheck) {
		CRect rectBox(0, 0, SAGE_LIST_CHECK_BOX_SIZE, SAGE_LIST_CHECK_BOX_SIZE);
		rectBox.OffsetRect(rectCell.left + (rectCell.Width() - SAGE_LIST_CHECK_BOX_SIZE) / 2,
			rectCell.top + (rectCell.Height() - SAGE_LIST_CHECK_BOX_SIZE) / 2);
		SageUiStyle::DrawCheckBox(dc, rectBox, m_selection.IsSelected(nRow));
		return;
	}

	SageGridCell cell;
	if (m_pDataSource == NULL || !m_pDataSource->FindCell(nRow, nColumn, cell))
		return;

	CRect rectText(rectCell);
	rectText.DeflateRect(SAGE_LIST_CELL_LEFT_PAD, 0, SAGE_LIST_CELL_RIGHT_PAD, 0);
	switch (cell.nStyle) {
	case SAGE_GRID_CELL_BADGE:
		DrawBadge(dc, cell, rectText, column.nAlign);
		return;
	case SAGE_GRID_CELL_CHECK_MARK:
		DrawCheckMark(dc, rectCell);
		return;
	case SAGE_GRID_CELL_TOGGLE:
		DrawToggle(dc, cell, rectText);
		return;
	case SAGE_GRID_CELL_MENU_BUTTON:
		DrawMenuButton(dc, cell, rectCell);
		return;
	case SAGE_GRID_CELL_TAG_TEXT:
		DrawTagText(dc, cell, rectText);
		return;
	case SAGE_GRID_CELL_RADIO:
		DrawRadio(dc, cell, rectCell);
		return;
	case SAGE_GRID_CELL_CHECK_BOX: {
		CRect rectBox(0, 0, SAGE_LIST_CHECK_BOX_SIZE, SAGE_LIST_CHECK_BOX_SIZE);
		rectBox.OffsetRect(rectCell.left + (rectCell.Width() - SAGE_LIST_CHECK_BOX_SIZE) / 2,
			rectCell.top + (rectCell.Height() - SAGE_LIST_CHECK_BOX_SIZE) / 2);
		SageUiStyle::DrawCheckBox(dc, rectBox, cell.bChecked);
		return;
	}
	case SAGE_GRID_CELL_NOTE:
		dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CAPTION));
		dc.SetTextColor(SAGE_COLOR_PRIMARY);
		dc.DrawText(cell.strText, rectText, column.nAlign | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
		return;
	case SAGE_GRID_CELL_EMPTY_MARK:
		dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_LIST));
		dc.SetTextColor(SAGE_COLOR_TEXT_PLACEHOLDER);
		dc.DrawText(SAGE_UI_AMOUNT_EMPTY_MARK, -1, rectText, column.nAlign | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		return;
	default:
		dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_LIST));
		dc.SetTextColor(SAGE_COLOR_TEXT);
		dc.DrawText(cell.strText, rectText, column.nAlign | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
		return;
	}
}

void CSageGridCtrl::DrawBadge(CDC& dc, const SageGridCell& cell, const CRect& rectCell, UINT nAlign) {
	if (cell.nBadge < 0 || cell.nBadge >= static_cast<int>(m_arrBadgeStyles.size()))
		return;
	const SageGridBadgeStyle& style = m_arrBadgeStyles[cell.nBadge];
	dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CAPTION));
	int nWidth = dc.GetTextExtent(cell.strText).cx + SAGE_LIST_BADGE_PAD_X * 2;
	int nLeft = rectCell.left;
	if (nAlign == DT_CENTER)
		nLeft = rectCell.left + (rectCell.Width() - nWidth) / 2;
	else if (nAlign == DT_RIGHT)
		nLeft = rectCell.right - nWidth;
	int nTop = rectCell.top + (rectCell.Height() - SAGE_LIST_BADGE_HEIGHT) / 2;
	CRect rectBadge(nLeft, nTop, nLeft + nWidth, nTop + SAGE_LIST_BADGE_HEIGHT);

	CBrush brush(style.clrBackground);
	CPen pen(PS_SOLID, SAGE_LIST_GRID_THICKNESS, style.clrBorder);
	CBrush* pOldBrush = dc.SelectObject(&brush);
	CPen* pOldPen = dc.SelectObject(&pen);
	dc.RoundRect(rectBadge, CPoint(SAGE_LIST_BADGE_RADIUS * 2, SAGE_LIST_BADGE_RADIUS * 2));
	dc.SelectObject(pOldPen);
	dc.SelectObject(pOldBrush);

	dc.SetTextColor(style.clrText);
	dc.DrawText(cell.strText, rectBadge, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
}

void CSageGridCtrl::DrawMenuButton(CDC& dc, const SageGridCell& cell, const CRect& rectCell) {
	dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_LIST));
	int nTextWidth = dc.GetTextExtent(cell.strText).cx;
	int nContentWidth = nTextWidth + SAGE_GRID_MENU_CHEVRON_GAP + SAGE_GRID_MENU_CHEVRON_HALF * 2;
	int nLeft = rectCell.left + (rectCell.Width() - nContentWidth) / 2;
	dc.SetTextColor(SAGE_COLOR_TEXT_MUTED);
	CRect rectLabel(nLeft, rectCell.top, nLeft + nTextWidth, rectCell.bottom);
	dc.DrawText(cell.strText, rectLabel, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
	int nCenterX = rectLabel.right + SAGE_GRID_MENU_CHEVRON_GAP + SAGE_GRID_MENU_CHEVRON_HALF;
	int nCenterY = rectCell.top + rectCell.Height() / 2;
	CPen pen(PS_SOLID, SAGE_ICON_STROKE, SAGE_COLOR_TEXT_MUTED);
	CPen* pOldPen = dc.SelectObject(&pen);
	dc.MoveTo(nCenterX - SAGE_GRID_MENU_CHEVRON_HALF, nCenterY - SAGE_GRID_MENU_CHEVRON_HALF / 2);
	dc.LineTo(nCenterX, nCenterY + SAGE_GRID_MENU_CHEVRON_HALF / 2);
	dc.LineTo(nCenterX + SAGE_GRID_MENU_CHEVRON_HALF, nCenterY - SAGE_GRID_MENU_CHEVRON_HALF / 2);
	dc.SelectObject(pOldPen);
}

void CSageGridCtrl::DrawTagText(CDC& dc, const SageGridCell& cell, const CRect& rectText) {
	int nLeft = rectText.left;
	if (!cell.strTag.IsEmpty()) {
		dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CAPTION_BOLD));
		int nTagWidth = dc.GetTextExtent(cell.strTag).cx + SAGE_LIST_BADGE_PAD_X * 2;
		int nTop = rectText.top + (rectText.Height() - SAGE_LIST_BADGE_HEIGHT) / 2;
		CRect rectTag(nLeft, nTop, nLeft + nTagWidth, nTop + SAGE_LIST_BADGE_HEIGHT);
		CBrush brush(SAGE_COLOR_LIST_HEADER);
		CPen pen(PS_SOLID, SAGE_LIST_GRID_THICKNESS, SAGE_COLOR_LIST_HEADER_BORDER);
		CBrush* pOldBrush = dc.SelectObject(&brush);
		CPen* pOldPen = dc.SelectObject(&pen);
		dc.RoundRect(rectTag, CPoint(SAGE_LIST_BADGE_RADIUS * 2, SAGE_LIST_BADGE_RADIUS * 2));
		dc.SelectObject(pOldPen);
		dc.SelectObject(pOldBrush);
		dc.SetTextColor(SAGE_COLOR_TEXT_MUTED);
		dc.DrawText(cell.strTag, rectTag, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		nLeft = rectTag.right + SAGE_GRID_TAG_GAP;
	}
	dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_LIST));
	dc.SetTextColor(SAGE_COLOR_TEXT);
	CRect rectLabel(nLeft, rectText.top, rectText.right, rectText.bottom);
	dc.DrawText(cell.strText, rectLabel, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
}

void CSageGridCtrl::DrawRadio(CDC& dc, const SageGridCell& cell, const CRect& rectCell) {
	CRect rectCircle(0, 0, SAGE_GRID_RADIO_SIZE, SAGE_GRID_RADIO_SIZE);
	rectCircle.OffsetRect(rectCell.left + (rectCell.Width() - SAGE_GRID_RADIO_SIZE) / 2,
		rectCell.top + (rectCell.Height() - SAGE_GRID_RADIO_SIZE) / 2);
	CBrush brush(SAGE_COLOR_PANEL);
	CPen pen(PS_SOLID, SAGE_BORDER_THICKNESS, cell.bChecked ? SAGE_COLOR_PRIMARY : SAGE_COLOR_BUTTON_BORDER);
	CBrush* pOldBrush = dc.SelectObject(&brush);
	CPen* pOldPen = dc.SelectObject(&pen);
	dc.Ellipse(rectCircle);
	if (cell.bChecked) {
		CBrush brushDot(SAGE_COLOR_PRIMARY);
		CPen penDot(PS_SOLID, SAGE_BORDER_THICKNESS, SAGE_COLOR_PRIMARY);
		dc.SelectObject(&brushDot);
		dc.SelectObject(&penDot);
		CRect rectDot(rectCircle);
		rectDot.DeflateRect((SAGE_GRID_RADIO_SIZE - SAGE_GRID_RADIO_DOT) / 2, (SAGE_GRID_RADIO_SIZE - SAGE_GRID_RADIO_DOT) / 2);
		dc.Ellipse(rectDot);
		dc.SelectObject(&pen);
	}
	dc.SelectObject(pOldPen);
	dc.SelectObject(pOldBrush);
}

void CSageGridCtrl::DrawCheckMark(CDC& dc, const CRect& rectCell) {
	int nLeft = rectCell.left + (rectCell.Width() - SAGE_GRID_MARK_SIZE) / 2;
	int nTop = rectCell.top + (rectCell.Height() - SAGE_GRID_MARK_SIZE) / 2;
	CPen pen(PS_SOLID, SAGE_GRID_MARK_THICKNESS, SAGE_COLOR_SUCCESS);
	CPen* pOldPen = dc.SelectObject(&pen);
	dc.MoveTo(nLeft + SAGE_GRID_MARK_START_X, nTop + SAGE_GRID_MARK_START_Y);
	dc.LineTo(nLeft + SAGE_GRID_MARK_MID_X, nTop + SAGE_GRID_MARK_MID_Y);
	dc.LineTo(nLeft + SAGE_GRID_MARK_END_X, nTop + SAGE_GRID_MARK_END_Y);
	dc.SelectObject(pOldPen);
}

void CSageGridCtrl::DrawToggle(CDC& dc, const SageGridCell& cell, const CRect& rectCell) {
	dc.SelectObject(SageUiResources::GetFont(cell.bChecked ? SAGE_FONT_LIST_SEMIBOLD : SAGE_FONT_LIST));
	int nTextWidth = dc.GetTextExtent(cell.strText).cx;
	int nLeft = rectCell.left + (rectCell.Width() - SAGE_LIST_CHECK_BOX_SIZE - SAGE_GRID_TOGGLE_GAP - nTextWidth) / 2;
	CRect rectBox(0, 0, SAGE_LIST_CHECK_BOX_SIZE, SAGE_LIST_CHECK_BOX_SIZE);
	rectBox.OffsetRect(nLeft, rectCell.top + (rectCell.Height() - SAGE_LIST_CHECK_BOX_SIZE) / 2);
	SageUiStyle::DrawCheckBox(dc, rectBox, cell.bChecked);
	CRect rectText(rectBox.right + SAGE_GRID_TOGGLE_GAP, rectCell.top, rectCell.right, rectCell.bottom);
	dc.SetTextColor(SAGE_COLOR_TEXT);
	dc.DrawText(cell.strText, rectText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
}

void CSageGridCtrl::DrawFrozenBorder(CDC& dc, const CRect& rectBody) {
	int nFrozenWidth = GetScrollViewLeft();
	if (nFrozenWidth <= 0 || m_layout.GetFrozenCount() >= m_layout.GetColumnCount())
		return;
	CRect rectClient;
	GetClientRect(&rectClient);
	int nBottom = m_bScrollBarsVisible ? rectClient.bottom : rectBody.bottom;
	dc.FillSolidRect(nFrozenWidth - SAGE_LIST_GRID_THICKNESS, GetGroupRowHeight(),
		SAGE_LIST_GRID_THICKNESS, nBottom - GetGroupRowHeight(), SAGE_COLOR_BORDER);
}

void CSageGridCtrl::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar) {
	if (pScrollBar == NULL || pScrollBar->GetSafeHwnd() != m_wndVScroll.GetSafeHwnd()) {
		CWnd::OnVScroll(nSBCode, nPos, pScrollBar);
		return;
	}
	int nPage = GetBodyRect().Height() / SAGE_LIST_ROW_HEIGHT;
	switch (nSBCode) {
	case SB_LINEUP:        ScrollToTopRow(m_nTopRow - 1); break;
	case SB_LINEDOWN:      ScrollToTopRow(m_nTopRow + 1); break;
	case SB_PAGEUP:        ScrollToTopRow(m_nTopRow - nPage); break;
	case SB_PAGEDOWN:      ScrollToTopRow(m_nTopRow + nPage); break;
	case SB_TOP:           ScrollToTopRow(0); break;
	case SB_BOTTOM:        ScrollToTopRow(m_nRowCount); break;
	case SB_THUMBTRACK:
	case SB_THUMBPOSITION: ScrollToTopRow(m_wndVScroll.GetTrackPos()); break;
	default: break;
	}
}

void CSageGridCtrl::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar) {
	if (pScrollBar == NULL || pScrollBar->GetSafeHwnd() != m_wndHScroll.GetSafeHwnd()) {
		CWnd::OnHScroll(nSBCode, nPos, pScrollBar);
		return;
	}
	int nPage = GetBodyRect().right - GetScrollViewLeft();
	switch (nSBCode) {
	case SB_LINELEFT:      ScrollHorizontally(m_nScrollOffset - SAGE_LIST_ROW_HEIGHT); break;
	case SB_LINERIGHT:     ScrollHorizontally(m_nScrollOffset + SAGE_LIST_ROW_HEIGHT); break;
	case SB_PAGELEFT:      ScrollHorizontally(m_nScrollOffset - nPage); break;
	case SB_PAGERIGHT:     ScrollHorizontally(m_nScrollOffset + nPage); break;
	case SB_LEFT:          ScrollHorizontally(0); break;
	case SB_RIGHT:         ScrollHorizontally(m_layout.GetScrollContentWidth()); break;
	case SB_THUMBTRACK:
	case SB_THUMBPOSITION: ScrollHorizontally(m_wndHScroll.GetTrackPos()); break;
	default: break;
	}
}

BOOL CSageGridCtrl::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt) {
	if (!m_bScrollBarsVisible) {
		CWnd* pParent = GetParent();
		if (pParent != NULL)
			pParent->SendMessage(WM_MOUSEWHEEL, MAKEWPARAM(nFlags, zDelta), MAKELPARAM(pt.x, pt.y));
		return TRUE;
	}
	UINT nLines = SAGE_GRID_DEFAULT_WHEEL_LINES;
	::SystemParametersInfo(SPI_GETWHEELSCROLLLINES, 0, &nLines, 0);
	int nSteps = zDelta / WHEEL_DELTA;
	if ((nFlags & MK_SHIFT) != 0)
		ScrollHorizontally(m_nScrollOffset - nSteps * static_cast<int>(nLines) * SAGE_LIST_ROW_HEIGHT);
	else
		ScrollToTopRow(m_nTopRow - nSteps * static_cast<int>(nLines));
	return TRUE;
}

void CSageGridCtrl::OnLButtonDown(UINT nFlags, CPoint point) {
	SetFocus();
	CRect rectBody = GetBodyRect();
	if (point.x >= rectBody.right)
		return;

	CRect rectGroupCheck;
	if (FindGroupRowCheckRect(rectGroupCheck) && rectGroupCheck.PtInRect(point)) {
		NotifyParent(WM_SAGE_GRID_GROUP_CHECK_CLICKED, 0, 0);
		return;
	}

	int nColumn = m_layout.HitTestColumn(point.x, m_nScrollOffset);
	if (point.y >= GetGroupRowHeight() && point.y < GetHeaderBottom()) {
		if (nColumn != SAGE_GRID_NO_COLUMN && !m_arrColumns[nColumn].bSelectionCheck)
			NotifyParent(WM_SAGE_GRID_SORT_REQUESTED, static_cast<WPARAM>(nColumn), 0);
		return;
	}
	if (point.y < rectBody.top || point.y >= rectBody.bottom)
		return;

	int nRow = SageGridLayout::HitTestRow(point.y - rectBody.top, m_nTopRow, SAGE_LIST_ROW_HEIGHT, m_nRowCount);
	if (nRow == SAGE_GRID_NO_ROW)
		return;

	if (m_bToggleOnClick || nColumn == FindSelectionCheckColumn() || (nFlags & MK_CONTROL) != 0)
		m_selection.Toggle(nRow);
	else if ((nFlags & MK_SHIFT) != 0)
		m_selection.SelectRange(m_selection.GetAnchorRow(), nRow);
	else
		m_selection.SelectOnly(nRow);
	m_nFocusRow = nRow;
	Invalidate(FALSE);
	NotifyParent(WM_SAGE_GRID_SELECTION_CHANGED, 0, 0);
	if (nColumn != SAGE_GRID_NO_COLUMN)
		NotifyParent(WM_SAGE_GRID_CELL_CLICKED, static_cast<WPARAM>(nRow), static_cast<LPARAM>(nColumn));
}

void CSageGridCtrl::OnLButtonDblClk(UINT nFlags, CPoint point) {
	UNREFERENCED_PARAMETER(nFlags);
	CRect rectBody = GetBodyRect();
	if (!rectBody.PtInRect(point))
		return;
	int nRow = SageGridLayout::HitTestRow(point.y - rectBody.top, m_nTopRow, SAGE_LIST_ROW_HEIGHT, m_nRowCount);
	if (nRow == SAGE_GRID_NO_ROW)
		return;
	NotifyParent(WM_SAGE_GRID_ROW_ACTIVATED, static_cast<WPARAM>(nRow), 0);
}

void CSageGridCtrl::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags) {
	BOOL bShift = (::GetKeyState(VK_SHIFT) < 0) ? TRUE : FALSE;
	BOOL bControl = (::GetKeyState(VK_CONTROL) < 0) ? TRUE : FALSE;
	int nPage = GetBodyRect().Height() / SAGE_LIST_ROW_HEIGHT;
	int nCurrent = (m_nFocusRow == SAGE_GRID_NO_ROW) ? m_nTopRow : m_nFocusRow;
	switch (nChar) {
	case VK_UP:    MoveFocusRow(nCurrent - 1, bShift); return;
	case VK_DOWN:  MoveFocusRow(nCurrent + 1, bShift); return;
	case VK_PRIOR: MoveFocusRow(nCurrent - nPage, bShift); return;
	case VK_NEXT:  MoveFocusRow(nCurrent + nPage, bShift); return;
	case VK_HOME:  MoveFocusRow(0, bShift); return;
	case VK_END:   MoveFocusRow(m_nRowCount - 1, bShift); return;
	case VK_SPACE:
		if (m_nFocusRow != SAGE_GRID_NO_ROW) {
			m_selection.Toggle(m_nFocusRow);
			Invalidate(FALSE);
			NotifyParent(WM_SAGE_GRID_SELECTION_CHANGED, 0, 0);
		}
		return;
	default:
		break;
	}
	if (bControl && nChar == SAGE_KEY_SELECT_ALL) {
		SelectAll();
		return;
	}
	CWnd::OnKeyDown(nChar, nRepCnt, nFlags);
}

UINT CSageGridCtrl::OnGetDlgCode() {
	return DLGC_WANTARROWS | DLGC_WANTCHARS;
}
