#include "pch.h"
#include "app/ui/drawing/SageComboBox.h"
#include "app/ui/drawing/SageUiStyle.h"
#include "SageDefine.h"

BEGIN_MESSAGE_MAP(CSageComboBox, CComboBox)
	ON_WM_PAINT()
	ON_WM_SIZE()
	ON_MESSAGE(WM_SETFONT, &CSageComboBox::OnSetFontMessage)
	ON_CONTROL_REFLECT_EX(CBN_SELCHANGE, &CSageComboBox::OnNativeStateChanged)
	ON_CONTROL_REFLECT_EX(CBN_CLOSEUP, &CSageComboBox::OnNativeStateChanged)
	ON_CONTROL_REFLECT_EX(CBN_DROPDOWN, &CSageComboBox::OnDropDown)
END_MESSAGE_MAP()

CSageComboBox::CSageComboBox()
	: m_bFittingField(FALSE)
	, m_bFrameVisible(FALSE) {
}

void CSageComboBox::SetFrameVisible(BOOL bVisible) {
	m_bFrameVisible = bVisible;
	if (!::IsWindow(GetSafeHwnd()))
		return;
	ApplyTextRect();
	Invalidate();
}

void CSageComboBox::DrawSelectedText(CDC& dc, const CRect& rectField) {
	if ((GetStyle() & CBS_DROPDOWNLIST) != CBS_DROPDOWNLIST)
		return;
	int nSelected = GetCurSel();
	if (nSelected == CB_ERR)
		return;
	CString strText;
	GetLBText(nSelected, strText);
	CFont* pOldFont = dc.SelectObject(GetFont());
	int nOldMode = dc.SetBkMode(TRANSPARENT);
	COLORREF clrOld = dc.SetTextColor(IsWindowEnabled() ? SAGE_COLOR_TEXT : SAGE_COLOR_TEXT_PLACEHOLDER);
	CRect rectText(rectField);
	if (m_bFrameVisible)
		rectText.left = SAGE_BORDER_THICKNESS + SAGE_LEDGER_EDIT_TEXT_PAD_X;
	else
		rectText.left += SAGE_COMBO_FIELD_INSET;
	dc.DrawText(strText, rectText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
	dc.SetTextColor(clrOld);
	dc.SetBkMode(nOldMode);
	dc.SelectObject(pOldFont);
}

void CSageComboBox::ApplyFieldHeight() {
	if (!::IsWindow(GetSafeHwnd()) || m_bFittingField)
		return;

	m_bFittingField = TRUE;

	for (int nPass = 0; nPass < SAGE_COMBO_FIT_MAX_PASS; ++nPass) {
		COMBOBOXINFO info = {};
		info.cbSize = sizeof(COMBOBOXINFO);
		if (!GetComboBoxInfo(&info))
			break;

		int nFieldHeight = info.rcItem.bottom - info.rcItem.top;
		if (nFieldHeight <= 0)
			break;

		int nClosedHeight = info.rcItem.bottom + info.rcItem.top;
		int nDelta = nClosedHeight - SAGE_EDIT_HEIGHT;
		if (nDelta == 0)
			break;

		int nItemHeight = GetItemHeight(-1) - nDelta;
		if (nItemHeight <= 0)
			break;

		SetItemHeight(-1, nItemHeight);
	}

	m_bFittingField = FALSE;
}

void CSageComboBox::ApplyTextRect() {
	COMBOBOXINFO info = {};
	info.cbSize = sizeof(COMBOBOXINFO);
	if (!GetComboBoxInfo(&info) || !::IsWindow(info.hwndItem))
		return;

	int nFieldHeight = info.rcItem.bottom - info.rcItem.top;
	if (nFieldHeight <= 0)
		return;

	CClientDC dc(this);
	CFont* pFont = GetFont();
	CFont* pOldFont = (pFont != NULL) ? dc.SelectObject(pFont) : NULL;
	TEXTMETRIC metric = {};
	dc.GetTextMetrics(&metric);
	if (pOldFont != NULL)
		dc.SelectObject(pOldFont);

	if (metric.tmHeight <= 0 || metric.tmHeight > nFieldHeight)
		return;

	int nTextLeft = m_bFrameVisible ? SAGE_BORDER_THICKNESS + SAGE_LEDGER_EDIT_TEXT_PAD_X : info.rcItem.left;
	::SetWindowPos(info.hwndItem, NULL,
		nTextLeft, info.rcItem.top + (nFieldHeight - metric.tmHeight) / 2,
		info.rcItem.right - nTextLeft, metric.tmHeight,
		SWP_NOZORDER | SWP_NOACTIVATE);
}

void CSageComboBox::OnSize(UINT nType, int cx, int cy) {
	BOOL bHasEdit = ((GetStyle() & CBS_DROPDOWNLIST) == CBS_DROPDOWN) ? TRUE : FALSE;
	CString strTextBefore;
	DWORD dwEditSel = 0;
	if (bHasEdit) {
		GetWindowText(strTextBefore);
		dwEditSel = GetEditSel();
	}
	CComboBox::OnSize(nType, cx, cy);
	ApplyFieldHeight();
	ApplyTextRect();
	if (!bHasEdit)
		return;
	CString strTextAfter;
	GetWindowText(strTextAfter);
	if (strTextAfter == strTextBefore)
		return;
	SetWindowText(strTextBefore);
	SetEditSel(LOWORD(dwEditSel), HIWORD(dwEditSel));
}

LRESULT CSageComboBox::OnSetFontMessage(WPARAM wParam, LPARAM lParam) {
	LRESULT lResult = Default();
	ApplyFieldHeight();
	ApplyTextRect();
	return lResult;
}

BOOL CSageComboBox::IsNativeDrawMessage(UINT message) {
	switch (message) {
	case CB_SETCURSEL:
	case CB_SELECTSTRING:
	case CB_RESETCONTENT:
	case CB_SHOWDROPDOWN:
	case WM_SETFOCUS:
	case WM_KILLFOCUS:
	case WM_ENABLE:
	case WM_MOUSEMOVE:
	case WM_MOUSELEAVE:
	case WM_LBUTTONDOWN:
	case WM_LBUTTONUP:
	case WM_CAPTURECHANGED:
	case WM_KEYDOWN:
	case WM_CHAR:
	case WM_MOUSEWHEEL:
	case WM_TIMER:
		return TRUE;
	default:
		return FALSE;
	}
}

LRESULT CSageComboBox::WindowProc(UINT message, WPARAM wParam, LPARAM lParam) {
	LRESULT lResult = CComboBox::WindowProc(message, wParam, lParam);
	if (IsNativeDrawMessage(message) && ::IsWindow(GetSafeHwnd()))
		Invalidate(FALSE);
	return lResult;
}

BOOL CSageComboBox::OnNativeStateChanged() {
	Invalidate(FALSE);
	return FALSE;
}

BOOL CSageComboBox::OnDropDown() {
	ApplyDroppedHeight();
	Invalidate(FALSE);
	return FALSE;
}

void CSageComboBox::ApplyDroppedHeight() {
	int nCount = GetCount();
	if (nCount <= 0)
		return;
	int nVisible = (nCount < SAGE_COMBO_MAX_VISIBLE_ITEMS) ? nCount : SAGE_COMBO_MAX_VISIBLE_ITEMS;
	int nListHeight = GetItemHeight(0) * nVisible + SAGE_BORDER_THICKNESS * 2;
	CRect rectWindow;
	GetWindowRect(&rectWindow);
	SetWindowPos(NULL, 0, 0, rectWindow.Width(), rectWindow.Height() + nListHeight,
		SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void CSageComboBox::OnPaint() {
	CPaintDC dc(this);
	COMBOBOXINFO cbi = {};
	cbi.cbSize = sizeof(COMBOBOXINFO);
	if (!GetComboBoxInfo(&cbi))
		return;

	CRect rcField = cbi.rcItem;
	if (m_bFrameVisible) {
		CRect rcClient;
		GetClientRect(&rcClient);
		dc.FillSolidRect(rcClient, SAGE_COLOR_PANEL);
		CBrush brushFrame(SAGE_COLOR_BORDER);
		dc.FrameRect(rcClient, &brushFrame);
	}
	if (!rcField.IsRectEmpty()) {
		dc.FillSolidRect(rcField, SAGE_COLOR_PANEL);
		DrawSelectedText(dc, rcField);
	}

	CRect rcButton = cbi.rcButton;
	if (rcButton.IsRectEmpty())
		return;
	dc.FillSolidRect(rcButton, SAGE_COLOR_APP_BACKGROUND);
	SageUiStyle::DrawComboArrow(dc, rcButton);
}
