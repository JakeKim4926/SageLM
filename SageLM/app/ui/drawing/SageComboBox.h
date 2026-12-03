#pragma once

class CSageComboBox : public CComboBox
{
	DECLARE_MESSAGE_MAP()

public:
	CSageComboBox();

	void ApplyFieldHeight();
	void ApplyTextRect();
	void SetFrameVisible(BOOL bVisible);

protected:
	virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg LRESULT OnSetFontMessage(WPARAM wParam, LPARAM lParam);
	afx_msg BOOL OnNativeStateChanged();
	afx_msg BOOL OnDropDown();

private:
	BOOL m_bFittingField;
	BOOL m_bFrameVisible;

	void DrawSelectedText(CDC& dc, const CRect& rectField);
	static BOOL IsNativeDrawMessage(UINT message);
	void ApplyDroppedHeight();
};
