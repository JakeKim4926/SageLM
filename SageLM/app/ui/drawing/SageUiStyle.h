#pragma once

namespace SageUiStyle {
	void DrawComboArrow(CDC& dc, const CRect& rcButton);
	void DrawCheckBox(CDC& dc, const CRect& rectBox, BOOL bChecked);
	void DrawSearchIcon(CDC& dc, const CPoint& ptCenter, COLORREF clrIcon);
	void DrawRoundRect(CDC& dc, const CRect& rect, int nCornerDiameter, COLORREF clrFill, COLORREF clrBorder, int nBorderWidth);
	void DrawEllipse(CDC& dc, const CRect& rect, COLORREF clrFill, COLORREF clrBorder, int nBorderWidth);
}
