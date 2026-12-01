#include "pch.h"
#include "app/ui/drawing/SageSelectionBar.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"

BEGIN_MESSAGE_MAP(CSageSelectionBar, CStatic)
	ON_WM_CREATE()
	ON_WM_SIZE()
	ON_WM_CTLCOLOR()
	ON_BN_CLICKED(ID_SAGE_SELECTION_CHECK, &CSageSelectionBar::OnSelectAllClicked)
	ON_BN_CLICKED(ID_SAGE_SELECTION_CLEAR, &CSageSelectionBar::OnClearClicked)
	ON_BN_CLICKED(ID_SAGE_SELECTION_ACTION, &CSageSelectionBar::OnActionClicked)
END_MESSAGE_MAP()

CSageSelectionBar::CSageSelectionBar()
	: m_nSelectAllCommandId(0)
	, m_nClearCommandId(0)
	, m_nActionCommandId(0)
	, m_bControlsEnabled(TRUE)
	, m_nTotalCount(0)
	, m_nSelectedCount(0) {
}

int CSageSelectionBar::OnCreate(LPCREATESTRUCT lpCreateStruct) {
	if (CStatic::OnCreate(lpCreateStruct) == -1)
		return -1;

	CRect rectEmpty(0, 0, 0, 0);
	m_wndSelectAll.Create(SAGE_UI_SELECT_ALL_BUTTON, WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
		rectEmpty, this, ID_SAGE_SELECTION_CHECK);
	m_wndSelectAll.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));

	m_wndClearBtn.Create(SAGE_UI_SELECTION_CLEAR_BUTTON, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
		rectEmpty, this, ID_SAGE_SELECTION_CLEAR);
	m_wndClearBtn.SetVariant(SAGE_BUTTON_GHOST);
	m_wndClearBtn.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
	return 0;
}

void CSageSelectionBar::SetCommands(UINT nSelectAllCommandId, UINT nClearCommandId) {
	m_nSelectAllCommandId = nSelectAllCommandId;
	m_nClearCommandId = nClearCommandId;
}

void CSageSelectionBar::SetAction(const CString& strLabel, UINT nCommandId) {
	m_strActionLabel = strLabel;
	m_nActionCommandId = nCommandId;
	if (!::IsWindow(GetSafeHwnd()) || ::IsWindow(m_wndActionBtn.GetSafeHwnd()))
		return;
	CRect rectEmpty(0, 0, 0, 0);
	m_wndActionBtn.Create(m_strActionLabel, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
		rectEmpty, this, ID_SAGE_SELECTION_ACTION);
	m_wndActionBtn.SetVariant(SAGE_BUTTON_SECONDARY);
	m_wndActionBtn.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
	UpdateActionState();
	LayoutChildren();
}

void CSageSelectionBar::UpdateActionState() {
	if (::IsWindow(m_wndActionBtn.GetSafeHwnd()))
		m_wndActionBtn.EnableWindow((m_bControlsEnabled && m_nSelectedCount > 0) ? TRUE : FALSE);
}

void CSageSelectionBar::SetCounts(int nTotalCount, int nSelectedCount) {
	m_nTotalCount = nTotalCount;
	m_nSelectedCount = nSelectedCount;
	if (!::IsWindow(GetSafeHwnd()))
		return;
	UpdateActionState();
	LayoutChildren();
	Invalidate();
}

void CSageSelectionBar::SetAllChecked(BOOL bChecked) {
	if (::IsWindow(m_wndSelectAll.GetSafeHwnd()))
		m_wndSelectAll.SetCheck(bChecked ? BST_CHECKED : BST_UNCHECKED);
}

void CSageSelectionBar::EnableControls(BOOL bEnable) {
	m_bControlsEnabled = bEnable;
	UpdateActionState();
	if (::IsWindow(m_wndSelectAll.GetSafeHwnd()))
		m_wndSelectAll.EnableWindow(bEnable);
	if (::IsWindow(m_wndClearBtn.GetSafeHwnd()))
		m_wndClearBtn.EnableWindow(bEnable);
}

void CSageSelectionBar::OnSelectAllClicked() {
	if (m_nSelectAllCommandId == 0)
		return;
	GetParent()->SendMessage(WM_COMMAND, MAKEWPARAM(m_nSelectAllCommandId, BN_CLICKED), 0);
}

void CSageSelectionBar::OnClearClicked() {
	if (m_nClearCommandId == 0)
		return;
	GetParent()->SendMessage(WM_COMMAND, MAKEWPARAM(m_nClearCommandId, BN_CLICKED), 0);
}

void CSageSelectionBar::OnActionClicked() {
	if (m_nActionCommandId == 0)
		return;
	GetParent()->SendMessage(WM_COMMAND, MAKEWPARAM(m_nActionCommandId, BN_CLICKED), 0);
}

HBRUSH CSageSelectionBar::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
	CStatic::OnCtlColor(pDC, pWnd, nCtlColor);
	pDC->SetTextColor(SAGE_COLOR_TEXT);
	pDC->SetBkColor(SAGE_COLOR_APP_BACKGROUND);
	return SageUiResources::GetBrush(SAGE_BG_APP);
}

void CSageSelectionBar::OnSize(UINT nType, int cx, int cy) {
	CStatic::OnSize(nType, cx, cy);
	LayoutChildren();
}

int CSageSelectionBar::MeasureTextWidth(CDC* pDC, const CString& strText, SageFontRole nRole) const {
	if (strText.IsEmpty())
		return 0;
	CFont* pOldFont = pDC->SelectObject(SageUiResources::GetFont(nRole));
	CSize size = pDC->GetTextExtent(strText);
	pDC->SelectObject(pOldFont);
	return size.cx;
}

int CSageSelectionBar::GetCheckWidth(CDC* pDC) const {
	return SAGE_SELECTION_CHECK_GLYPH_WIDTH
		+ MeasureTextWidth(pDC, SAGE_UI_SELECT_ALL_BUTTON, SAGE_FONT_CONTENT);
}

int CSageSelectionBar::GetCountWidth(CDC* pDC) const {
	CString strTotal;
	strTotal.Format(SAGE_UI_SELECTION_TOTAL_FORMAT, m_nTotalCount);
	CString strSelected;
	strSelected.Format(SAGE_UI_SELECTION_SELECTED_FORMAT, m_nSelectedCount);

	return MeasureTextWidth(pDC, strTotal, SAGE_FONT_CONTENT)
		+ SAGE_ICON_TEXT_GAP + MeasureTextWidth(pDC, strSelected, SAGE_FONT_CONTENT_SEMIBOLD)
		+ SAGE_ICON_TEXT_GAP + MeasureTextWidth(pDC, SAGE_UI_SELECTION_SUFFIX, SAGE_FONT_CONTENT);
}

int CSageSelectionBar::GetClearWidth(CDC* pDC) const {
	return MeasureTextWidth(pDC, SAGE_UI_SELECTION_CLEAR_BUTTON, SAGE_FONT_CONTENT)
		+ SAGE_SELECTION_CLEAR_PAD * 2;
}

int CSageSelectionBar::GetActionWidth(CDC* pDC) const {
	if (!::IsWindow(m_wndActionBtn.GetSafeHwnd()))
		return 0;
	return MeasureTextWidth(pDC, m_strActionLabel, SAGE_FONT_CONTENT) + SAGE_SELECTION_ACTION_PAD * 2;
}

int CSageSelectionBar::GetContentWidth() const {
	if (!::IsWindow(GetSafeHwnd()))
		return 0;
	CClientDC dc(const_cast<CSageSelectionBar*>(this));
	int nActionWidth = GetActionWidth(&dc);
	int nActionSpan = (nActionWidth > 0) ? nActionWidth + SAGE_SELECTION_ACTION_GAP : 0;
	return GetCheckWidth(&dc) + SAGE_SELECTION_BAR_GAP + GetCountWidth(&dc)
		+ SAGE_SELECTION_BAR_GAP + nActionSpan + GetClearWidth(&dc);
}

void CSageSelectionBar::LayoutChildren() {
	if (!::IsWindow(m_wndSelectAll.GetSafeHwnd()) || !::IsWindow(m_wndClearBtn.GetSafeHwnd()))
		return;

	CRect rectClient;
	GetClientRect(&rectClient);
	if (rectClient.Width() <= 0)
		return;

	CClientDC dc(this);
	int nCheckWidth = GetCheckWidth(&dc);
	m_wndSelectAll.MoveWindow(0, 0, nCheckWidth, rectClient.Height());

	int nActionLeft = nCheckWidth + SAGE_SELECTION_BAR_GAP + GetCountWidth(&dc) + SAGE_SELECTION_BAR_GAP;
	int nClearLeft = nActionLeft;
	int nActionWidth = GetActionWidth(&dc);
	if (nActionWidth > 0) {
		m_wndActionBtn.MoveWindow(nActionLeft, 0, nActionWidth, rectClient.Height());
		nClearLeft = nActionLeft + nActionWidth + SAGE_SELECTION_ACTION_GAP;
	}
	m_wndClearBtn.MoveWindow(nClearLeft, 0, GetClearWidth(&dc), rectClient.Height());
}

int CSageSelectionBar::DrawTextSegment(
	CDC* pDC, int nLeft, const CRect& rectClient, const CString& strText, SageFontRole nRole, COLORREF color) {
	if (strText.IsEmpty())
		return nLeft;

	CFont* pOldFont = pDC->SelectObject(SageUiResources::GetFont(nRole));
	pDC->SetTextColor(color);
	CSize size = pDC->GetTextExtent(strText);
	CRect rectText(nLeft, rectClient.top, nLeft + size.cx, rectClient.bottom);
	pDC->DrawText(strText, &rectText, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
	pDC->SelectObject(pOldFont);
	return nLeft + size.cx;
}

void CSageSelectionBar::DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct) {
	CDC* pDC = CDC::FromHandle(lpDrawItemStruct->hDC);
	CRect rectClient(lpDrawItemStruct->rcItem);

	pDC->FillSolidRect(rectClient, SAGE_COLOR_APP_BACKGROUND);
	pDC->SetBkMode(TRANSPARENT);

	CString strTotal;
	strTotal.Format(SAGE_UI_SELECTION_TOTAL_FORMAT, m_nTotalCount);
	CString strSelected;
	strSelected.Format(SAGE_UI_SELECTION_SELECTED_FORMAT, m_nSelectedCount);

	int nLeft = GetCheckWidth(pDC) + SAGE_SELECTION_BAR_GAP;
	nLeft = DrawTextSegment(pDC, nLeft, rectClient, strTotal, SAGE_FONT_CONTENT, SAGE_COLOR_SECONDARY_TEXT);
	nLeft += SAGE_ICON_TEXT_GAP;
	nLeft = DrawTextSegment(pDC, nLeft, rectClient, strSelected, SAGE_FONT_CONTENT_SEMIBOLD, SAGE_COLOR_PRIMARY);
	nLeft += SAGE_ICON_TEXT_GAP;
	DrawTextSegment(pDC, nLeft, rectClient, SAGE_UI_SELECTION_SUFFIX, SAGE_FONT_CONTENT, SAGE_COLOR_SECONDARY_TEXT);
}
