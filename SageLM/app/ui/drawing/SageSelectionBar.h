#pragma once

#include "app/ui/drawing/SageButton.h"
#include "app/ui/drawing/SageOptionCheck.h"
#include "app/ui/drawing/SageUiResources.h"

enum SageSelectionActionEnable
{
	SAGE_SELECTION_ENABLE_ANY,
	SAGE_SELECTION_ENABLE_SINGLE,
	SAGE_SELECTION_ENABLE_ALWAYS
};

struct SageSelectionAction
{
	SageSelectionAction() {
		nCommandId = 0;
		nVariant = SAGE_BUTTON_SECONDARY;
		nEnable = SAGE_SELECTION_ENABLE_ANY;
	}

	CString strLabel;
	UINT nCommandId;
	SageButtonVariant nVariant;
	SageSelectionActionEnable nEnable;
};

class CSageSelectionBar : public CStatic
{
	DECLARE_MESSAGE_MAP()

public:
	CSageSelectionBar();
	virtual ~CSageSelectionBar();

	void SetCommands(UINT nSelectAllCommandId, UINT nClearCommandId);
	void AddAction(const CString& strLabel, UINT nCommandId, SageButtonVariant nVariant, SageSelectionActionEnable nEnable);
	void SetCounts(int nTotalCount, int nSelectedCount);
	void SetAllChecked(BOOL bChecked);
	void SetSelectAllVisible(BOOL bVisible);
	void SetCountVisible(BOOL bVisible);
	void SetActionsVisible(BOOL bVisible);
	void EnableControls(BOOL bEnable);
	int  GetContentWidth() const;
	int  GetAllSelectedContentWidth() const;

	virtual void DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct);

protected:
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnSelectAllClicked();
	afx_msg void OnClearClicked();
	afx_msg void OnActionClicked(UINT nId);
	afx_msg void OnDestroy();
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);

private:
	void LayoutChildren();
	int  MeasureTextWidth(CDC* pDC, const CString& strText, SageFontRole nRole) const;
	int  GetCheckWidth(CDC* pDC) const;
	int  GetCountLeft(CDC* pDC) const;
	int  GetCountWidth(CDC* pDC, int nSelectedCount) const;
	int  GetActionLeft(CDC* pDC, int nSelectedCount) const;
	int  MeasureContentWidth(int nSelectedCount) const;
	int  GetClearWidth(CDC* pDC) const;
	int  GetActionWidth(CDC* pDC, size_t nIndex) const;
	int  GetActionsWidth(CDC* pDC) const;
	void DestroyActionButtons();
	void UpdateActionState();
	int  DrawTextSegment(CDC* pDC, int nLeft, const CRect& rectClient, const CString& strText, SageFontRole nRole, COLORREF color);

private:
	CSageOptionCheck m_wndSelectAll;
	CSageButton m_wndClearBtn;
	std::vector<SageSelectionAction> m_arrActions;
	std::vector<CSageButton*> m_arrActionButtons;
	BOOL m_bControlsEnabled;
	BOOL m_bSelectAllVisible;
	BOOL m_bCountVisible;
	BOOL m_bActionsVisible;
	UINT m_nSelectAllCommandId;
	UINT m_nClearCommandId;
	int m_nTotalCount;
	int m_nSelectedCount;
};
