#include "pch.h"
#include "app/ui/drawing/SageUiStyle.h"
#include "SageDefine.h"
#include <gdiplus.h>

namespace {

Gdiplus::Color ToGdiplusColor(COLORREF clr) {
	return Gdiplus::Color(GetRValue(clr), GetGValue(clr), GetBValue(clr));
}

Gdiplus::RectF BuildShapeRect(const CRect& rect, COLORREF clrBorder, int nBorderWidth) {
	if (clrBorder == CLR_NONE || nBorderWidth <= 0)
		return Gdiplus::RectF(static_cast<Gdiplus::REAL>(rect.left), static_cast<Gdiplus::REAL>(rect.top),
			static_cast<Gdiplus::REAL>(rect.Width()), static_cast<Gdiplus::REAL>(rect.Height()));
	Gdiplus::REAL fInset = nBorderWidth / 2.0f;
	return Gdiplus::RectF(rect.left + fInset, rect.top + fInset,
		static_cast<Gdiplus::REAL>(rect.Width() - nBorderWidth), static_cast<Gdiplus::REAL>(rect.Height() - nBorderWidth));
}

void PaintPath(CDC& dc, const Gdiplus::GraphicsPath& path, COLORREF clrFill, COLORREF clrBorder, int nBorderWidth) {
	Gdiplus::Graphics graphics(dc.GetSafeHdc());
	graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
	graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
	if (clrFill != CLR_NONE) {
		Gdiplus::SolidBrush brushFill(ToGdiplusColor(clrFill));
		graphics.FillPath(&brushFill, &path);
	}
	if (clrBorder != CLR_NONE && nBorderWidth > 0) {
		Gdiplus::Pen penBorder(ToGdiplusColor(clrBorder), static_cast<Gdiplus::REAL>(nBorderWidth));
		graphics.DrawPath(&penBorder, &path);
	}
}

}

namespace SageUiStyle {

void DrawComboArrow(CDC& dc, const CRect& rcButton) {
	int cx = (rcButton.left + rcButton.right) / 2;
	int cy = (rcButton.top + rcButton.bottom) / 2;
	POINT pts[3] = {
		{ cx - 4, cy - 2 },
		{ cx + 4, cy - 2 },
		{ cx,     cy + 3 }
	};
	CBrush br(SAGE_COLOR_PRIMARY);
	CPen pen(PS_NULL, 0, RGB(0, 0, 0));
	CBrush* pOldBr = dc.SelectObject(&br);
	CPen* pOldPen = dc.SelectObject(&pen);
	dc.Polygon(pts, 3);
	dc.SelectObject(pOldBr);
	dc.SelectObject(pOldPen);
}

void DrawCheckBox(CDC& dc, const CRect& rectBox, BOOL bChecked) {
	if (!bChecked) {
		dc.FillSolidRect(rectBox, SAGE_COLOR_PANEL);
		CBrush brushBorder(SAGE_COLOR_BUTTON_BORDER);
		dc.FrameRect(rectBox, &brushBorder);
		return;
	}

	dc.FillSolidRect(rectBox, SAGE_COLOR_PRIMARY);
	CPen penMark(PS_SOLID, SAGE_LIST_CHECK_MARK_THICKNESS, SAGE_COLOR_PANEL);
	CPen* pOldPen = dc.SelectObject(&penMark);
	int nInset = SAGE_LIST_CHECK_MARK_THICKNESS * 2;
	dc.MoveTo(rectBox.left + nInset, rectBox.top + rectBox.Height() / 2);
	dc.LineTo(rectBox.left + rectBox.Width() / 2, rectBox.bottom - nInset);
	dc.LineTo(rectBox.right - nInset, rectBox.top + nInset);
	dc.SelectObject(pOldPen);
}

void DrawSearchIcon(CDC& dc, const CPoint& ptCenter, COLORREF clrIcon) {
	int nLensCx = ptCenter.x - SAGE_ICON_SEARCH_HANDLE / 2;
	int nLensCy = ptCenter.y - SAGE_ICON_SEARCH_HANDLE / 2;
	DrawEllipse(dc, CRect(nLensCx - SAGE_ICON_SEARCH_RADIUS, nLensCy - SAGE_ICON_SEARCH_RADIUS,
		nLensCx + SAGE_ICON_SEARCH_RADIUS, nLensCy + SAGE_ICON_SEARCH_RADIUS), CLR_NONE, clrIcon, SAGE_ICON_STROKE);

	CPen pen(PS_SOLID, SAGE_ICON_STROKE, clrIcon);
	CPen* pOldPen = dc.SelectObject(&pen);
	dc.MoveTo(nLensCx + SAGE_ICON_SEARCH_RADIUS - 1, nLensCy + SAGE_ICON_SEARCH_RADIUS - 1);
	dc.LineTo(nLensCx + SAGE_ICON_SEARCH_RADIUS + SAGE_ICON_SEARCH_HANDLE,
		nLensCy + SAGE_ICON_SEARCH_RADIUS + SAGE_ICON_SEARCH_HANDLE);

	if (pOldPen)
		dc.SelectObject(pOldPen);
}

void DrawRoundRect(CDC& dc, const CRect& rect, int nCornerDiameter, COLORREF clrFill, COLORREF clrBorder, int nBorderWidth) {
	Gdiplus::RectF rectShape = BuildShapeRect(rect, clrBorder, nBorderWidth);
	Gdiplus::REAL fDiameter = static_cast<Gdiplus::REAL>(nCornerDiameter);
	if (fDiameter > rectShape.Height)
		fDiameter = rectShape.Height;
	if (fDiameter > rectShape.Width)
		fDiameter = rectShape.Width;
	Gdiplus::REAL fRight = rectShape.X + rectShape.Width - fDiameter;
	Gdiplus::REAL fBottom = rectShape.Y + rectShape.Height - fDiameter;

	Gdiplus::GraphicsPath path;
	path.AddArc(rectShape.X, rectShape.Y, fDiameter, fDiameter, SAGE_ARC_TOP_LEFT_START, SAGE_ARC_CORNER_SWEEP);
	path.AddArc(fRight, rectShape.Y, fDiameter, fDiameter, SAGE_ARC_TOP_RIGHT_START, SAGE_ARC_CORNER_SWEEP);
	path.AddArc(fRight, fBottom, fDiameter, fDiameter, SAGE_ARC_BOTTOM_RIGHT_START, SAGE_ARC_CORNER_SWEEP);
	path.AddArc(rectShape.X, fBottom, fDiameter, fDiameter, SAGE_ARC_BOTTOM_LEFT_START, SAGE_ARC_CORNER_SWEEP);
	path.CloseFigure();
	PaintPath(dc, path, clrFill, clrBorder, nBorderWidth);
}

void DrawEllipse(CDC& dc, const CRect& rect, COLORREF clrFill, COLORREF clrBorder, int nBorderWidth) {
	Gdiplus::GraphicsPath path;
	path.AddEllipse(BuildShapeRect(rect, clrBorder, nBorderWidth));
	PaintPath(dc, path, clrFill, clrBorder, nBorderWidth);
}

}
