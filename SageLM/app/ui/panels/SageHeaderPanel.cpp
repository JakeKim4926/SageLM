#include "pch.h"
#include "app/ui/panels/SageHeaderPanel.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"

BEGIN_MESSAGE_MAP(SageHeaderPanel, CWnd)
	ON_WM_CREATE()
	ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

BOOL SageHeaderPanel::Create(CWnd* pParent, UINT nId) {
	CRect rectEmpty(0, 0, 0, 0);
	return CWnd::CreateEx(0, AfxRegisterWndClass(0), NULL, WS_CHILD | WS_CLIPCHILDREN, rectEmpty, pParent, nId);
}

int SageHeaderPanel::OnCreate(LPCREATESTRUCT lpCreateStruct) {
	if (CWnd::OnCreate(lpCreateStruct) == -1)
		return -1;

	CreateControls();
	return 0;
}

void SageHeaderPanel::CreateControls() {
	CRect r(0, 0, 0, 0);
	m_wndTitle.Create(SAGE_UI_RECEIVABLES_NAME, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
	m_wndCategory.Create(L"", WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);

	m_wndTitle.SetTextColorRole(SAGE_TEXT_DEFAULT);
	m_wndTitle.SetBackgroundRole(SAGE_BG_PANEL);
	m_wndTitle.SetFontRole(SAGE_FONT_TITLE);

	m_wndCategory.SetTextColorRole(SAGE_TEXT_SECONDARY);
	m_wndCategory.SetBackgroundRole(SAGE_BG_PANEL);
	m_wndCategory.SetFontRole(SAGE_FONT_CAPTION);
}

void SageHeaderPanel::SetTitle(LPCWSTR pszTitle) {
	m_wndTitle.SetWindowTextW(pszTitle);
}

void SageHeaderPanel::SetCategory(const CString& strCategory) {
	m_wndCategory.SetWindowTextW(strCategory);
	LayoutChildren();
}

int SageHeaderPanel::GetTitleWidth() {
	CString strTitle;
	m_wndTitle.GetWindowTextW(strTitle);
	if (strTitle.IsEmpty())
		return 0;

	CClientDC dc(this);
	CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_TITLE));
	CSize sizeText = dc.GetTextExtent(strTitle);
	dc.SelectObject(pOldFont);
	return sizeText.cx;
}

void SageHeaderPanel::Layout(const CRect& rectPanel) {
	MoveWindow(rectPanel);
	LayoutChildren();
}

void SageHeaderPanel::LayoutChildren() {
	if (!::IsWindow(m_wndTitle.GetSafeHwnd()))
		return;

	CRect rectClient;
	GetClientRect(&rectClient);
	if (rectClient.IsRectEmpty())
		return;

	int nRowTop = (rectClient.Height() - SAGE_BUTTON_HEIGHT) / 2;
	int nRight = rectClient.right - SAGE_CONTENT_PAD_X;

	int nTitleLeft = rectClient.left + SAGE_CONTENT_PAD_X;
	int nTitleWidth = GetTitleWidth();
	if (nTitleLeft + nTitleWidth > nRight)
		nTitleWidth = nRight - nTitleLeft;
	if (nTitleWidth < 0)
		nTitleWidth = 0;

	m_wndTitle.MoveWindow(nTitleLeft, nRowTop, nTitleWidth, SAGE_BUTTON_HEIGHT);
	m_wndCategory.MoveWindow(
		nTitleLeft + nTitleWidth + SAGE_HEADER_TITLE_GAP, nRowTop,
		SAGE_HEADER_CATEGORY_WIDTH, SAGE_BUTTON_HEIGHT);
}

BOOL SageHeaderPanel::OnEraseBkgnd(CDC* pDC) {
	CRect rectClient;
	GetClientRect(&rectClient);
	pDC->FillSolidRect(rectClient, SAGE_COLOR_PANEL);
	pDC->FillSolidRect(
		0, rectClient.bottom - SAGE_BORDER_THICKNESS, rectClient.Width(),
		SAGE_BORDER_THICKNESS, SAGE_COLOR_BORDER);
	return TRUE;
}
