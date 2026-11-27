#include "pch.h"
#include "app/ui/drawing/SageHeaderCtrl.h"
#include "SageDefine.h"

BEGIN_MESSAGE_MAP(CSageHeaderCtrl, CHeaderCtrl)
	ON_WM_PAINT()
	ON_MESSAGE(HDM_LAYOUT, &CSageHeaderCtrl::OnHeaderLayout)
END_MESSAGE_MAP()

CSageHeaderCtrl::CSageHeaderCtrl()
	: m_nFirstColumnFormat(HDF_LEFT) {
}

void CSageHeaderCtrl::SetFirstColumnFormat(int nHeaderFormat) {
	m_nFirstColumnFormat = nHeaderFormat;
	if (::IsWindow(GetSafeHwnd()))
		Invalidate();
}

UINT CSageHeaderCtrl::ResolveTextAlign(int nItem, CRect& rcText) const {
	int nFormat = m_nFirstColumnFormat;
	if (nItem != 0) {
		HDITEM hdItem = {};
		hdItem.mask = HDI_FORMAT;
		GetItem(nItem, &hdItem);
		nFormat = hdItem.fmt;
	}

	switch (nFormat & HDF_JUSTIFYMASK) {
	case HDF_RIGHT:
		rcText.right -= SAGE_LIST_CELL_RIGHT_PAD;
		return DT_RIGHT;
	case HDF_CENTER:
		return DT_CENTER;
	default:
		rcText.left += SAGE_LIST_CELL_LEFT_PAD;
		return DT_LEFT;
	}
}

LRESULT CSageHeaderCtrl::OnHeaderLayout(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(wParam);
	LRESULT lResult = Default();
	HD_LAYOUT* pLayout = reinterpret_cast<HD_LAYOUT*>(lParam);
	if (pLayout == NULL || pLayout->pwpos == NULL || pLayout->prc == NULL)
		return lResult;
	pLayout->pwpos->cy = SAGE_LIST_HEADER_HEIGHT;
	pLayout->prc->top = SAGE_LIST_HEADER_HEIGHT;
	return lResult;
}

void CSageHeaderCtrl::OnPaint() {
	CPaintDC dc(this);
	CRect rectClient;
	GetClientRect(&rectClient);
	dc.FillSolidRect(rectClient, SAGE_COLOR_LIST_HEADER);

	int nCount = GetItemCount();

	CFont* pFont = GetFont();
	CFont* pOldFont = pFont ? dc.SelectObject(pFont) : NULL;
	dc.SetBkMode(TRANSPARENT);
	dc.SetTextColor(SAGE_COLOR_TEXT_MUTED);

	for (int i = 0; i < nCount; ++i) {
		CRect rcItem;
		GetItemRect(i, &rcItem);

		dc.FillSolidRect(rcItem, SAGE_COLOR_LIST_HEADER);

		HDITEM hdItem = {};
		wchar_t szText[256] = {};
		hdItem.mask = HDI_TEXT;
		hdItem.pszText = szText;
		hdItem.cchTextMax = 255;
		GetItem(i, &hdItem);

		CRect rcText(rcItem);
		UINT nAlign = ResolveTextAlign(i, rcText);
		dc.DrawText(szText, rcText, nAlign | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
	}

	if (pOldFont)
		dc.SelectObject(pOldFont);
}
