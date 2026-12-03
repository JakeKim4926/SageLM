#pragma once

class CSageFilterPillBar : public CStatic
{
	DECLARE_MESSAGE_MAP()

public:
	CSageFilterPillBar();

	void SetCommand(UINT nCommandId);
	void SetLabels(const std::vector<CString>& arrLabels);
	void SetSelectedIndex(int nIndex);
	int  GetSelectedIndex() const;
	void SetSurfaceColor(COLORREF clrSurface);

protected:
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	virtual void DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct);

private:
	void BuildPillRects(CDC* pDC, const CRect& rectClient, std::vector<CRect>& outRects) const;
	int  FindPillAt(CPoint point) const;
	void DrawPill(CDC* pDC, const CRect& rectPill, const CString& strLabel, BOOL bSelected);
	void DrawPillShape(CDC* pDC, const CRect& rectPill, COLORREF clrFill, COLORREF clrBorder);

private:
	std::vector<CString> m_arrLabels;
	int m_nSelectedIndex;
	UINT m_nCommandId;
	COLORREF m_clrSurface;
};
