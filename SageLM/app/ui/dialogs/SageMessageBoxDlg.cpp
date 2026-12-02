#include "pch.h"
#include "app/ui/dialogs/SageMessageBoxDlg.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"

BEGIN_MESSAGE_MAP(SageMessageBoxDlg, SageFramelessDialog)
	ON_WM_CTLCOLOR()
	ON_BN_CLICKED(IDYES, &SageMessageBoxDlg::OnYesClicked)
	ON_BN_CLICKED(IDNO, &SageMessageBoxDlg::OnNoClicked)
END_MESSAGE_MAP()

SageMessageBoxDlg::SageMessageBoxDlg(const CString& strMessage, UINT nType, CWnd* pParent)
	: SageFramelessDialog(pParent), m_strMessage(strMessage), m_nType(nType) {
}

INT_PTR SageMessageBoxDlg::DoModal() {
	BYTE* pTemplate = BuildFramelessTemplate(GetCaptionTitle(),
		SAGE_MSGBOX_TEMPLATE_CX, SAGE_MSGBOX_TEMPLATE_CY);
	InitModalIndirect((DLGTEMPLATE*)pTemplate, m_pDlgParent);
	INT_PTR nResult = CDialog::DoModal();
	delete[] pTemplate;
	return nResult;
}

void SageMessageBoxDlg::SetChoiceLabels(const CString& strAcceptLabel, const CString& strRejectLabel) {
	m_strAcceptLabel = strAcceptLabel;
	m_strRejectLabel = strRejectLabel;
}

BOOL SageMessageBoxDlg::IsConfirm() const {
	UINT nButtons = m_nType & MB_TYPEMASK;
	return (nButtons == MB_YESNO || nButtons == MB_OKCANCEL || nButtons == MB_YESNOCANCEL) ? TRUE : FALSE;
}

BOOL SageMessageBoxDlg::IsChoice() const {
	return ((m_nType & MB_TYPEMASK) == MB_YESNOCANCEL) ? TRUE : FALSE;
}

int SageMessageBoxDlg::GetClientWidth() const {
	return IsChoice() ? SAGE_MSGBOX_CHOICE_WIDTH : SAGE_MSGBOX_WIDTH;
}

BOOL SageMessageBoxDlg::IsOkCancel() const {
	return ((m_nType & MB_TYPEMASK) == MB_OKCANCEL) ? TRUE : FALSE;
}

int SageMessageBoxDlg::GetAcceptResult() const {
	return IsOkCancel() ? IDOK : IDYES;
}

int SageMessageBoxDlg::GetRejectResult() const {
	return IsOkCancel() ? IDCANCEL : IDNO;
}

BOOL SageMessageBoxDlg::IsDefaultReject() const {
	if (!IsConfirm())
		return FALSE;
	return ((m_nType & MB_DEFBUTTON2) == MB_DEFBUTTON2) ? TRUE : FALSE;
}

SageMessageIcon SageMessageBoxDlg::GetMessageIcon() const {
	UINT nIconType = m_nType & MB_ICONMASK;
	if (nIconType == MB_ICONERROR)
		return SAGE_MESSAGE_ICON_ERROR;
	if (nIconType == MB_ICONWARNING || nIconType == MB_ICONQUESTION)
		return SAGE_MESSAGE_ICON_WARNING;
	if (nIconType == MB_ICONINFORMATION)
		return SAGE_MESSAGE_ICON_INFO;
	return SAGE_MESSAGE_ICON_NONE;
}

LPCWSTR SageMessageBoxDlg::GetCaptionTitle() const {
	if (IsConfirm())
		return SAGE_UI_MSGBOX_TITLE_CONFIRM;

	SageMessageIcon nIcon = GetMessageIcon();
	if (nIcon == SAGE_MESSAGE_ICON_ERROR)
		return SAGE_UI_MSGBOX_TITLE_ERROR;
	if (nIcon == SAGE_MESSAGE_ICON_WARNING)
		return SAGE_UI_MSGBOX_TITLE_WARNING;
	return SAGE_UI_MSGBOX_TITLE_INFO;
}

BOOL SageMessageBoxDlg::OnInitDialog() {
	CDialog::OnInitDialog();

	SetWindowText(GetCaptionTitle());
	m_brushBackground.CreateSolidBrush(SAGE_COLOR_PANEL);

	CreateCaptionBar(GetCaptionTitle());
	CreateControls();
	ApplyStyle();
	SizeFramelessClient(GetClientWidth(), LayoutControls());

	if (IsDefaultReject())
		m_wndRejectBtn.SetFocus();
	else
		m_wndAcceptBtn.SetFocus();

	return FALSE;
}

void SageMessageBoxDlg::CreateControls() {
	CRect rectEmpty(0, 0, 0, 0);

	m_wndBody.Create(NULL, WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, rectEmpty, this);

	if (IsChoice()) {
		m_wndAcceptBtn.Create(m_strAcceptLabel, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, rectEmpty, this, IDYES);
		m_wndRejectBtn.Create(m_strRejectLabel, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, rectEmpty, this, IDNO);
		m_wndCancelBtn.Create(SAGE_UI_MSGBOX_CANCEL, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, rectEmpty, this, IDCANCEL);
		return;
	}

	if (IsConfirm()) {
		CString strAccept = m_strAcceptLabel.IsEmpty() ? CString(IsOkCancel() ? SAGE_UI_MSGBOX_OK : SAGE_UI_MSGBOX_YES) : m_strAcceptLabel;
		CString strReject = m_strRejectLabel.IsEmpty() ? CString(IsOkCancel() ? SAGE_UI_MSGBOX_CANCEL : SAGE_UI_MSGBOX_NO) : m_strRejectLabel;
		m_wndAcceptBtn.Create(strAccept,
			WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, rectEmpty, this, IDYES);
		m_wndRejectBtn.Create(strReject,
			WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, rectEmpty, this, IDNO);
		return;
	}

	m_wndAcceptBtn.Create(SAGE_UI_MSGBOX_OK,
		WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, rectEmpty, this, IDOK);
}

void SageMessageBoxDlg::ApplyStyle() {
	m_wndBody.SetMessage(m_strMessage, GetMessageIcon());

	m_wndAcceptBtn.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTROL));
	m_wndAcceptBtn.SetVariant((IsConfirm() && !IsOkCancel()) ? SAGE_BUTTON_DANGER : SAGE_BUTTON_PRIMARY);

	if (!IsConfirm())
		return;

	m_wndRejectBtn.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTROL));
	m_wndRejectBtn.SetVariant(SAGE_BUTTON_SECONDARY);

	if (IsChoice()) {
		m_wndAcceptBtn.SetVariant(SAGE_BUTTON_PRIMARY);
		m_wndCancelBtn.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTROL));
		m_wndCancelBtn.SetVariant(SAGE_BUTTON_GHOST);
		m_wndAcceptBtn.SetFocusRing(TRUE);
		return;
	}

	if (IsDefaultReject())
		m_wndRejectBtn.SetFocusRing(TRUE);
	else
		m_wndAcceptBtn.SetFocusRing(TRUE);
}

void SageMessageBoxDlg::MoveButton(CSageButton& button, int nLeft, int nTop, int nWidth, BOOL bFocusRing) {
	int nHeight = SAGE_BUTTON_HEIGHT;
	if (!bFocusRing) {
		button.MoveWindow(nLeft, nTop, nWidth, nHeight);
		return;
	}

	button.MoveWindow(
		nLeft - SAGE_FOCUS_RING_WIDTH,
		nTop - SAGE_FOCUS_RING_WIDTH,
		nWidth + SAGE_FOCUS_RING_WIDTH * 2,
		nHeight + SAGE_FOCUS_RING_WIDTH * 2);
}

int SageMessageBoxDlg::LayoutControls() {
	int nM = SAGE_MARGIN;
	int nGap = SAGE_ROW_GAP;
	int nBtnW = SAGE_DIALOG_BTN_WIDTH;
	int nBtnH = SAGE_BUTTON_HEIGHT;
	int nClientW = GetClientWidth();
	int nBodyW = nClientW - nM * 2;

	int nBodyTop = GetContentTop() + nM;
	int nBodyHeight = m_wndBody.MeasureHeight(nBodyW);
	m_wndBody.MoveWindow(nM, nBodyTop, nBodyW, nBodyHeight);

	int nBtnTop = nBodyTop + nBodyHeight + nM;
	int nBtnRight = nClientW - nM;

	if (IsChoice()) {
		LayoutChoiceButtons(nBtnTop, nBtnRight);
	}
	else if (IsConfirm()) {
		MoveButton(m_wndRejectBtn, nBtnRight - nBtnW, nBtnTop, nBtnW, IsDefaultReject());
		MoveButton(m_wndAcceptBtn, nBtnRight - nBtnW * 2 - nGap, nBtnTop, nBtnW, IsDefaultReject() ? FALSE : TRUE);
	}
	else {
		MoveButton(m_wndAcceptBtn, nBtnRight - nBtnW, nBtnTop, nBtnW, FALSE);
	}

	int nContentBottom = nBtnTop + nBtnH;
	if (IsConfirm())
		nContentBottom += SAGE_FOCUS_RING_WIDTH;

	return nContentBottom + nM;
}

int SageMessageBoxDlg::MeasureButtonWidth(const CString& strLabel) {
	CClientDC dc(this);
	CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CONTROL));
	int nWidth = dc.GetTextExtent(strLabel).cx + SAGE_MSGBOX_CHOICE_BUTTON_PAD_X * 2;
	dc.SelectObject(pOldFont);
	return nWidth;
}

void SageMessageBoxDlg::LayoutChoiceButtons(int nTop, int nRight) {
	int nAcceptLeft = nRight - SAGE_MSGBOX_CHOICE_ACCEPT_WIDTH;
	MoveButton(m_wndAcceptBtn, nAcceptLeft, nTop, SAGE_MSGBOX_CHOICE_ACCEPT_WIDTH, TRUE);
	int nRejectWidth = MeasureButtonWidth(m_strRejectLabel);
	int nRejectLeft = nAcceptLeft - SAGE_MSGBOX_CHOICE_BUTTON_GAP - nRejectWidth;
	MoveButton(m_wndRejectBtn, nRejectLeft, nTop, nRejectWidth, FALSE);
	int nCancelLeft = nRejectLeft - SAGE_MSGBOX_CHOICE_BUTTON_GAP - SAGE_MSGBOX_CHOICE_CANCEL_WIDTH;
	MoveButton(m_wndCancelBtn, nCancelLeft, nTop, SAGE_MSGBOX_CHOICE_CANCEL_WIDTH, FALSE);
}

void SageMessageBoxDlg::OnYesClicked() {
	EndDialog(GetAcceptResult());
}

void SageMessageBoxDlg::OnNoClicked() {
	EndDialog(GetRejectResult());
}

void SageMessageBoxDlg::OnOK() {
	if (IsConfirm()) {
		EndDialog(IsDefaultReject() ? GetRejectResult() : GetAcceptResult());
		return;
	}

	CDialog::OnOK();
}

void SageMessageBoxDlg::OnCancel() {
	if (IsChoice()) {
		EndDialog(IDCANCEL);
		return;
	}

	if (IsConfirm()) {
		EndDialog(GetRejectResult());
		return;
	}

	CDialog::OnCancel();
}

HBRUSH SageMessageBoxDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
	CDialog::OnCtlColor(pDC, pWnd, nCtlColor);

	pDC->SetTextColor(SAGE_COLOR_TEXT);
	pDC->SetBkColor(SAGE_COLOR_PANEL);
	return m_brushBackground;
}

int ShowSageMessageBox(LPCWSTR pszText, UINT nType, CWnd* pParent) {
	CWnd* pOwner = (pParent != NULL) ? pParent : AfxGetMainWnd();
	SageMessageBoxDlg dlg(pszText, nType, pOwner);
	return (int)dlg.DoModal();
}

BOOL ShowSageConfirmBox(LPCWSTR pszText, LPCWSTR pszAcceptLabel, LPCWSTR pszRejectLabel, CWnd* pParent) {
	CWnd* pOwner = (pParent != NULL) ? pParent : AfxGetMainWnd();
	SageMessageBoxDlg dlg(pszText, MB_OKCANCEL | MB_ICONWARNING | MB_DEFBUTTON2, pOwner);
	dlg.SetChoiceLabels(pszAcceptLabel, pszRejectLabel);
	return (dlg.DoModal() == IDOK) ? TRUE : FALSE;
}

int ShowSageChoiceBox(LPCWSTR pszText, LPCWSTR pszAcceptLabel, LPCWSTR pszRejectLabel, CWnd* pParent) {
	CWnd* pOwner = (pParent != NULL) ? pParent : AfxGetMainWnd();
	SageMessageBoxDlg dlg(pszText, MB_YESNOCANCEL | MB_ICONWARNING, pOwner);
	dlg.SetChoiceLabels(pszAcceptLabel, pszRejectLabel);
	return (int)dlg.DoModal();
}
