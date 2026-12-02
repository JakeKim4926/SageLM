#pragma once

#include "app/ui/dialogs/SageFramelessDialog.h"
#include "app/ui/drawing/SageButton.h"
#include "app/ui/drawing/SageMessageBody.h"

class SageMessageBoxDlg : public SageFramelessDialog
{
	DECLARE_MESSAGE_MAP()

public:
	SageMessageBoxDlg(const CString& strMessage, UINT nType, CWnd* pParent);

	virtual INT_PTR DoModal();
	void SetChoiceLabels(const CString& strAcceptLabel, const CString& strRejectLabel);

protected:
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	virtual void OnCancel();
	afx_msg void OnYesClicked();
	afx_msg void OnNoClicked();
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);

private:
	void CreateControls();
	int LayoutControls();
	void ApplyStyle();
	void MoveButton(CSageButton& button, int nLeft, int nTop, int nWidth, BOOL bFocusRing);
	void LayoutChoiceButtons(int nTop, int nRight);
	int  MeasureButtonWidth(const CString& strLabel);
	int  GetClientWidth() const;
	BOOL IsConfirm() const;
	BOOL IsChoice() const;
	BOOL IsOkCancel() const;
	int  GetAcceptResult() const;
	int  GetRejectResult() const;
	BOOL IsDefaultReject() const;
	SageMessageIcon GetMessageIcon() const;
	LPCWSTR GetCaptionTitle() const;

private:
	CString m_strMessage;
	UINT m_nType;
	CSageMessageBody m_wndBody;
	CSageButton m_wndAcceptBtn;
	CSageButton m_wndRejectBtn;
	CSageButton m_wndCancelBtn;
	CString m_strAcceptLabel;
	CString m_strRejectLabel;
	CBrush m_brushBackground;
};

int ShowSageMessageBox(LPCWSTR pszText, UINT nType = MB_OK, CWnd* pParent = NULL);
int ShowSageChoiceBox(LPCWSTR pszText, LPCWSTR pszAcceptLabel, LPCWSTR pszRejectLabel, CWnd* pParent = NULL);
BOOL ShowSageConfirmBox(LPCWSTR pszText, LPCWSTR pszAcceptLabel, LPCWSTR pszRejectLabel, CWnd* pParent = NULL);
