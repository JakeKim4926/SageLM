#include "pch.h"
#include "app/ui/drawing/SageEdit.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"

#include <uxtheme.h>

IMPLEMENT_DYNAMIC(CSageEdit, CEdit)

BEGIN_MESSAGE_MAP(CSageEdit, CEdit)
	ON_WM_CREATE()
	ON_WM_NCCALCSIZE()
	ON_WM_NCPAINT()
	ON_WM_CTLCOLOR_REFLECT()
END_MESSAGE_MAP()

CSageEdit::CSageEdit()
	: m_nState(SAGE_EDIT_NORMAL)
	, m_nTextHeight(0) {
}

void CSageEdit::ApplyTextInset() {
	if (!::IsWindow(GetSafeHwnd()))
		return;
	CClientDC dc(this);
	CFont* pFont = GetFont();
	CFont* pOldFont = (pFont != NULL) ? dc.SelectObject(pFont) : NULL;
	TEXTMETRIC metric = {};
	dc.GetTextMetrics(&metric);
	if (pOldFont != NULL)
		dc.SelectObject(pOldFont);
	m_nTextHeight = metric.tmHeight;
	SetWindowPos(NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

COLORREF CSageEdit::GetFieldColor() const {
	if (!IsWindowEnabled())
		return SAGE_COLOR_LIST_HEADER;
	if ((GetStyle() & ES_READONLY) != 0)
		return SAGE_COLOR_APP_BACKGROUND;
	return SAGE_COLOR_PANEL;
}

BOOL CSageEdit::PreTranslateMessage(MSG* pMsg) {
	if (SageHandleEditSelectAll(pMsg))
		return TRUE;
	return CEdit::PreTranslateMessage(pMsg);
}

int CSageEdit::OnCreate(LPCREATESTRUCT lpCreateStruct) {
	if (CEdit::OnCreate(lpCreateStruct) == -1)
		return -1;
	SetWindowTheme(GetSafeHwnd(), L"", L"");
	ModifyStyle(WS_BORDER, 0, SWP_FRAMECHANGED);
	return 0;
}

void CSageEdit::OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp) {
	CEdit::OnNcCalcSize(bCalcValidRects, lpncsp);
	::InflateRect(&lpncsp->rgrc[0],
		-SAGE_BORDER_THICKNESS, -SAGE_BORDER_THICKNESS);
	if (m_nTextHeight <= 0)
		return;
	RECT& rectClient = lpncsp->rgrc[0];
	int nInsetY = SAGE_EDIT_MULTILINE_PAD_Y;
	if ((GetStyle() & ES_MULTILINE) == 0) {
		nInsetY = (rectClient.bottom - rectClient.top - m_nTextHeight) / 2;
		if (nInsetY < 0)
			nInsetY = 0;
	}
	::InflateRect(&rectClient, -SAGE_LEDGER_EDIT_TEXT_PAD_X, -nInsetY);
	if (rectClient.right < rectClient.left)
		rectClient.right = rectClient.left;
	if (rectClient.bottom < rectClient.top)
		rectClient.bottom = rectClient.top;
}

void CSageEdit::SetState(SageEditState nState) {
	if (m_nState == nState)
		return;
	m_nState = nState;
	if (::IsWindow(GetSafeHwnd()))
		SetWindowPos(NULL, 0, 0, 0, 0,
			SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

HBRUSH CSageEdit::CtlColor(CDC* pDC, UINT nCtlColor) {
	if (IsWindowEnabled() && (GetStyle() & ES_READONLY) != 0) {
		pDC->SetTextColor(SAGE_COLOR_TEXT);
		pDC->SetBkColor(SAGE_COLOR_APP_BACKGROUND);
		return SageUiResources::GetBrush(SAGE_BG_APP);
	}
	if (IsWindowEnabled()) {
		pDC->SetTextColor(SAGE_COLOR_TEXT);
		pDC->SetBkColor(SAGE_COLOR_PANEL);
		return SageUiResources::GetBrush(SAGE_BG_PANEL);
	}

	pDC->SetTextColor(SAGE_COLOR_TEXT_PLACEHOLDER);
	pDC->SetBkColor(SAGE_COLOR_LIST_HEADER);
	return SageUiResources::GetBrush(SAGE_BG_LIST_HEADER);
}

void CSageEdit::OnNcPaint() {
	CRect rectFrame;
	GetWindowRect(&rectFrame);
	rectFrame.OffsetRect(-rectFrame.left, -rectFrame.top);

	CWindowDC dc(this);
	CRect rectClient;
	GetClientRect(&rectClient);
	ClientToScreen(&rectClient);
	CRect rectWindow;
	GetWindowRect(&rectWindow);
	rectClient.OffsetRect(-rectWindow.left, -rectWindow.top);
	int nSaved = dc.SaveDC();
	dc.ExcludeClipRect(rectClient);
	dc.FillSolidRect(rectFrame, GetFieldColor());
	dc.RestoreDC(nSaved);
	COLORREF clrFrame = SAGE_COLOR_BORDER;
	if (m_nState == SAGE_EDIT_ERROR)
		clrFrame = SAGE_COLOR_ERROR;
	else if (m_nState == SAGE_EDIT_ACTIVE)
		clrFrame = SAGE_COLOR_PRIMARY;
	CBrush brushFrame(clrFrame);
	dc.FrameRect(rectFrame, &brushFrame);
}

BOOL SageHandleEditSelectAll(MSG* pMsg) {
	if (pMsg == NULL || pMsg->message != WM_KEYDOWN)
		return FALSE;
	if (pMsg->wParam != SAGE_KEY_SELECT_ALL || ::GetKeyState(VK_CONTROL) >= 0)
		return FALSE;

	CWnd* pWnd = CWnd::FromHandlePermanent(pMsg->hwnd);
	if (pWnd == NULL || !pWnd->IsKindOf(RUNTIME_CLASS(CEdit)))
		return FALSE;

	static_cast<CEdit*>(pWnd)->SetSel(0, -1);
	return TRUE;
}
