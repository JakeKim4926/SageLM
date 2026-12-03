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
	ON_CONTROL_RANGE(BN_CLICKED, ID_SAGE_SELECTION_ACTION_FIRST, ID_SAGE_SELECTION_ACTION_LAST, &CSageSelectionBar::OnActionClicked)
	ON_WM_DESTROY()
END_MESSAGE_MAP()

CSageSelectionBar::CSageSelectionBar()
	: m_nSelectAllCommandId(0)
	, m_nClearCommandId(0)
	, m_bControlsEnabled(TRUE)
	, m_bSelectAllVisible(TRUE)
	, m_bCountVisible(TRUE)
	, m_bActionsVisible(TRUE)
	, m_nTotalCount(0)
	, m_nSelectedCount(0) {
}

int CSageSelectionBar::OnCreate(LPCREATESTRUCT lpCreateStruct) {
	if (CStatic::OnCreate(lpCreateStruct) == -1)
		return -1;

	CRect rectEmpty(0, 0, 0, 0);
	m_wndSelectAll.Create(SAGE_UI_SELECT_ALL_BUTTON, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
		rectEmpty, this, ID_SAGE_SELECTION_CHECK);
	m_wndSelectAll.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
	m_wndSelectAll.SetFrameVisible(FALSE);
	m_wndSelectAll.SetSurfaceColor(SAGE_COLOR_APP_BACKGROUND);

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

CSageSelectionBar::~CSageSelectionBar() {
	DestroyActionButtons();
}

void CSageSelectionBar::OnDestroy() {
	DestroyActionButtons();
	CStatic::OnDestroy();
}

void CSageSelectionBar::DestroyActionButtons() {
	for (CSageButton* pButton : m_arrActionButtons) {
		if (::IsWindow(pButton->GetSafeHwnd()))
			pButton->DestroyWindow();
		delete pButton;
	}
	m_arrActionButtons.clear();
}

void CSageSelectionBar::AddAction(const CString& strLabel, UINT nCommandId, SageButtonVariant nVariant,
	SageSelectionActionEnable nEnable) {
	UINT nButtonId = ID_SAGE_SELECTION_ACTION_FIRST + static_cast<UINT>(m_arrActionButtons.size());
	if (!::IsWindow(GetSafeHwnd()) || nButtonId > ID_SAGE_SELECTION_ACTION_LAST)
		return;
	CSageButton* pButton = new CSageButton();
	CRect rectEmpty(0, 0, 0, 0);
	if (!pButton->Create(strLabel, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, rectEmpty, this, nButtonId)) {
		delete pButton;
		return;
	}
	pButton->SetVariant(nVariant);
	pButton->SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
	SageSelectionAction action;
	action.strLabel = strLabel;
	action.nCommandId = nCommandId;
	action.nVariant = nVariant;
	action.nEnable = nEnable;
	m_arrActions.push_back(action);
	m_arrActionButtons.push_back(pButton);
	UpdateActionState();
	LayoutChildren();
}

void CSageSelectionBar::UpdateActionState() {
	for (size_t i = 0; i < m_arrActionButtons.size(); ++i) {
		BOOL bEnabled = m_bControlsEnabled;
		if (m_arrActions[i].nEnable == SAGE_SELECTION_ENABLE_ANY)
			bEnabled = bEnabled && m_nSelectedCount > 0;
		else if (m_arrActions[i].nEnable == SAGE_SELECTION_ENABLE_SINGLE)
			bEnabled = bEnabled && m_nSelectedCount == 1;
		m_arrActionButtons[i]->EnableWindow(bEnabled ? TRUE : FALSE);
	}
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
		m_wndSelectAll.SetChecked(bChecked);
}

void CSageSelectionBar::SetSelectAllVisible(BOOL bVisible) {
	m_bSelectAllVisible = bVisible;
	if (!::IsWindow(GetSafeHwnd()))
		return;
	m_wndSelectAll.ShowWindow(bVisible ? SW_SHOW : SW_HIDE);
	LayoutChildren();
	Invalidate();
}

void CSageSelectionBar::SetCountVisible(BOOL bVisible) {
	m_bCountVisible = bVisible;
	if (!::IsWindow(GetSafeHwnd()))
		return;
	LayoutChildren();
	Invalidate();
}

void CSageSelectionBar::SetActionsVisible(BOOL bVisible) {
	m_bActionsVisible = bVisible;
	if (!::IsWindow(GetSafeHwnd()))
		return;
	int nShow = bVisible ? SW_SHOW : SW_HIDE;
	for (CSageButton* pButton : m_arrActionButtons)
		pButton->ShowWindow(nShow);
	m_wndClearBtn.ShowWindow(nShow);
	LayoutChildren();
	Invalidate();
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

void CSageSelectionBar::OnActionClicked(UINT nId) {
	size_t nIndex = static_cast<size_t>(nId - ID_SAGE_SELECTION_ACTION_FIRST);
	if (nIndex >= m_arrActions.size())
		return;
	GetParent()->SendMessage(WM_COMMAND, MAKEWPARAM(m_arrActions[nIndex].nCommandId, BN_CLICKED), 0);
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

int CSageSelectionBar::GetCountLeft(CDC* pDC) const {
	if (!m_bSelectAllVisible)
		return 0;
	return GetCheckWidth(pDC) + SAGE_SELECTION_BAR_GAP;
}

int CSageSelectionBar::GetActionLeft(CDC* pDC, int nSelectedCount) const {
	int nLeft = GetCountLeft(pDC);
	if (m_bCountVisible)
		nLeft += GetCountWidth(pDC, nSelectedCount) + SAGE_SELECTION_BAR_GAP;
	return nLeft;
}

int CSageSelectionBar::GetCountWidth(CDC* pDC, int nSelectedCount) const {
	if (!m_bCountVisible)
		return 0;
	CString strTotal;
	strTotal.Format(SAGE_UI_SELECTION_TOTAL_FORMAT, m_nTotalCount);
	CString strSelected;
	strSelected.Format(SAGE_UI_SELECTION_SELECTED_FORMAT, nSelectedCount);

	return MeasureTextWidth(pDC, strTotal, SAGE_FONT_CONTENT)
		+ SAGE_ICON_TEXT_GAP + MeasureTextWidth(pDC, strSelected, SAGE_FONT_CONTENT_SEMIBOLD)
		+ SAGE_ICON_TEXT_GAP + MeasureTextWidth(pDC, SAGE_UI_SELECTION_SUFFIX, SAGE_FONT_CONTENT);
}

int CSageSelectionBar::GetClearWidth(CDC* pDC) const {
	return MeasureTextWidth(pDC, SAGE_UI_SELECTION_CLEAR_BUTTON, SAGE_FONT_CONTENT)
		+ SAGE_SELECTION_CLEAR_PAD * 2;
}

int CSageSelectionBar::GetActionWidth(CDC* pDC, size_t nIndex) const {
	return MeasureTextWidth(pDC, m_arrActions[nIndex].strLabel, SAGE_FONT_CONTENT) + SAGE_SELECTION_ACTION_PAD * 2;
}

int CSageSelectionBar::GetActionsWidth(CDC* pDC) const {
	int nWidth = 0;
	for (size_t i = 0; i < m_arrActions.size(); ++i)
		nWidth += GetActionWidth(pDC, i) + SAGE_SELECTION_ACTION_GAP;
	return nWidth;
}

int CSageSelectionBar::GetContentWidth() const {
	return MeasureContentWidth(m_nSelectedCount);
}

int CSageSelectionBar::GetAllSelectedContentWidth() const {
	return MeasureContentWidth(m_nTotalCount);
}

int CSageSelectionBar::MeasureContentWidth(int nSelectedCount) const {
	if (!::IsWindow(GetSafeHwnd()))
		return 0;
	CClientDC dc(const_cast<CSageSelectionBar*>(this));
	if (!m_bActionsVisible)
		return GetCountLeft(&dc) + GetCountWidth(&dc, nSelectedCount);
	return GetActionLeft(&dc, nSelectedCount) + GetActionsWidth(&dc) + GetClearWidth(&dc);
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

	int nActionLeft = GetActionLeft(&dc, m_nSelectedCount);
	for (size_t i = 0; i < m_arrActionButtons.size(); ++i) {
		int nActionWidth = GetActionWidth(&dc, i);
		m_arrActionButtons[i]->MoveWindow(nActionLeft, 0, nActionWidth, rectClient.Height());
		nActionLeft += nActionWidth + SAGE_SELECTION_ACTION_GAP;
	}
	m_wndClearBtn.MoveWindow(nActionLeft, 0, GetClearWidth(&dc), rectClient.Height());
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
	if (!m_bCountVisible)
		return;

	CString strTotal;
	strTotal.Format(SAGE_UI_SELECTION_TOTAL_FORMAT, m_nTotalCount);
	CString strSelected;
	strSelected.Format(SAGE_UI_SELECTION_SELECTED_FORMAT, m_nSelectedCount);

	int nLeft = GetCountLeft(pDC);
	nLeft = DrawTextSegment(pDC, nLeft, rectClient, strTotal, SAGE_FONT_CONTENT, SAGE_COLOR_SECONDARY_TEXT);
	nLeft += SAGE_ICON_TEXT_GAP;
	nLeft = DrawTextSegment(pDC, nLeft, rectClient, strSelected, SAGE_FONT_CONTENT_SEMIBOLD, SAGE_COLOR_PRIMARY);
	nLeft += SAGE_ICON_TEXT_GAP;
	DrawTextSegment(pDC, nLeft, rectClient, SAGE_UI_SELECTION_SUFFIX, SAGE_FONT_CONTENT, SAGE_COLOR_SECONDARY_TEXT);
}
