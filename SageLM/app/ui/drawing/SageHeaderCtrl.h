#pragma once

class CSageHeaderCtrl : public CHeaderCtrl
{
public:
	CSageHeaderCtrl();
	void SetFirstColumnFormat(int nHeaderFormat);

	DECLARE_MESSAGE_MAP()
protected:
	afx_msg void OnPaint();
	afx_msg LRESULT OnHeaderLayout(WPARAM wParam, LPARAM lParam);

private:
	UINT ResolveTextAlign(int nItem, CRect& rcText) const;

private:
	int m_nFirstColumnFormat;
};
