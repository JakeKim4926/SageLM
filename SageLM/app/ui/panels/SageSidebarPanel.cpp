#include "pch.h"
#include "app/ui/panels/SageSidebarPanel.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"
#include "app/core/import/SageImportDefine.h"
#include "app/ui/statement/SageStatementViewDefine.h"
#include "app/ui/prepayment/SagePrepaymentViewDefine.h"
#include <uxtheme.h>

BEGIN_MESSAGE_MAP(SageSidebarPanel, CWnd)
	ON_WM_CREATE()
	ON_WM_ERASEBKGND()
	ON_NOTIFY(TVN_SELCHANGED, ID_SAGE_SIDEBAR_TREE, &SageSidebarPanel::OnSelectionChanged)
	ON_NOTIFY(TVN_SELCHANGING, ID_SAGE_SIDEBAR_TREE, &SageSidebarPanel::OnSelectionChanging)
END_MESSAGE_MAP()

SageSidebarPanel::SageSidebarPanel()
	: m_hLastWorkflowItem(NULL)
	, m_nSelectedWorkflow(SAGE_WORKFLOW_NONE) {
}

BOOL SageSidebarPanel::Create(CWnd* pParent, UINT nId) {
	CRect rectEmpty(0, 0, 0, 0);
	return CWnd::CreateEx(0, AfxRegisterWndClass(0), NULL, WS_CHILD | WS_CLIPCHILDREN, rectEmpty, pParent, nId);
}

int SageSidebarPanel::OnCreate(LPCREATESTRUCT lpCreateStruct) {
	if (CWnd::OnCreate(lpCreateStruct) == -1)
		return -1;

	CreateControls();
	return 0;
}

void SageSidebarPanel::CreateControls() {
	CRect rectEmpty(0, 0, 0, 0);
	m_wndTitle.Create(SAGE_UI_APP_TITLE, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, rectEmpty, this);
	m_wndTree.Create(
		WS_CHILD | WS_VISIBLE | TVS_FULLROWSELECT | TVS_SHOWSELALWAYS
		| TVS_DISABLEDRAGDROP | TVS_NOSCROLL,
		rectEmpty, this, ID_SAGE_SIDEBAR_TREE);
	SetWindowTheme(m_wndTree.GetSafeHwnd(), L"", L"");
	m_wndTree.SetBkColor(SAGE_COLOR_SIDEBAR);
	m_wndTree.SetTextColor(SAGE_COLOR_SIDEBAR_TEXT);
	m_wndTree.SetItemHeight(SAGE_SIDEBAR_ITEM_HEIGHT);
	m_wndTree.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTROL));

	m_wndTitle.SetTextColorRole(SAGE_TEXT_SIDEBAR);
	m_wndTitle.SetBackgroundRole(SAGE_BG_SIDEBAR);
	m_wndTitle.SetFontRole(SAGE_FONT_LOGO);
}

void SageSidebarPanel::BuildTree() {
	HTREEITEM hLedger = m_wndTree.InsertItem(SAGE_UI_SIDEBAR_GROUP_LEDGER, TVI_ROOT, TVI_LAST);
	m_wndTree.SetItemData(hLedger, SAGE_SIDEBAR_ACTION_NONE);
	HTREEITEM hLedgerScreen = m_wndTree.InsertItem(SAGE_UI_LEDGER_SCREEN_TITLE, hLedger, TVI_LAST);
	m_wndTree.SetItemData(hLedgerScreen, SAGE_SIDEBAR_SCREEN_LEDGER);
	HTREEITEM hPrepaymentScreen = m_wndTree.InsertItem(SAGE_UI_PREPAYMENT_SCREEN_TITLE, hLedger, TVI_LAST);
	m_wndTree.SetItemData(hPrepaymentScreen, SAGE_SIDEBAR_SCREEN_PREPAYMENT);
	HTREEITEM hOrderScreen = m_wndTree.InsertItem(SAGE_UI_ORDER_SCREEN_TITLE, hLedger, TVI_LAST);
	m_wndTree.SetItemData(hOrderScreen, SAGE_SIDEBAR_SCREEN_ORDER);
	HTREEITEM hPriceScreen = m_wndTree.InsertItem(SAGE_UI_PRICE_SCREEN_TITLE, hLedger, TVI_LAST);
	m_wndTree.SetItemData(hPriceScreen, SAGE_SIDEBAR_SCREEN_PRICE);

	HTREEITEM hDocument = m_wndTree.InsertItem(SAGE_UI_SIDEBAR_GROUP_DOCUMENT, TVI_ROOT, TVI_LAST);
	m_wndTree.SetItemData(hDocument, SAGE_SIDEBAR_ACTION_NONE);
	HTREEITEM hDeliveryScreen = m_wndTree.InsertItem(SAGE_UI_DELIVERY_SCREEN_TITLE, hDocument, TVI_LAST);
	m_wndTree.SetItemData(hDeliveryScreen, SAGE_SIDEBAR_SCREEN_DELIVERY);
	HTREEITEM hStatementScreen = m_wndTree.InsertItem(SAGE_UI_STATEMENT_SCREEN_TITLE, hDocument, TVI_LAST);
	m_wndTree.SetItemData(hStatementScreen, SAGE_SIDEBAR_SCREEN_STATEMENT);

	HTREEITEM hSettings = m_wndTree.InsertItem(SAGE_UI_SIDEBAR_GROUP_SETTINGS, TVI_ROOT, TVI_LAST);
	m_wndTree.SetItemData(hSettings, SAGE_SIDEBAR_ACTION_NONE);
	HTREEITEM hCustomerScreen = m_wndTree.InsertItem(SAGE_UI_CUSTOMER_SCREEN_TITLE, hSettings, TVI_LAST);
	m_wndTree.SetItemData(hCustomerScreen, SAGE_SIDEBAR_SCREEN_CUSTOMER);
	HTREEITEM hLedgerImport = m_wndTree.InsertItem(SAGE_UI_LEDGER_IMPORT_NAME, hSettings, TVI_LAST);
	m_wndTree.SetItemData(hLedgerImport, SAGE_WORKFLOW_LEDGER_IMPORT);

	m_wndTree.Expand(hLedger, TVE_EXPAND);
	m_wndTree.Expand(hDocument, TVE_EXPAND);
	m_wndTree.Expand(hSettings, TVE_EXPAND);

	m_wndTree.SelectItem(hLedgerScreen);
}

int SageSidebarPanel::GetSelectedWorkflow() const {
	return m_nSelectedWorkflow;
}

CString SageSidebarPanel::GetSelectedCategory() const {
	CString strCategory;
	if (m_hLastWorkflowItem == NULL)
		return strCategory;

	HTREEITEM hParent = m_wndTree.GetParentItem(m_hLastWorkflowItem);
	if (hParent == NULL)
		return strCategory;
	return m_wndTree.GetItemText(hParent);
}

BOOL SageSidebarPanel::IsScreenItem(DWORD_PTR nItemData) const {
	return (nItemData == SAGE_SIDEBAR_SCREEN_LEDGER || nItemData == SAGE_SIDEBAR_SCREEN_ORDER
		|| nItemData == SAGE_SIDEBAR_SCREEN_PRICE || nItemData == SAGE_SIDEBAR_SCREEN_DELIVERY
		|| nItemData == SAGE_SIDEBAR_SCREEN_CUSTOMER || nItemData == SAGE_SIDEBAR_SCREEN_STATEMENT
		|| nItemData == SAGE_SIDEBAR_SCREEN_PREPAYMENT) ? TRUE : FALSE;
}

HTREEITEM SageSidebarPanel::FindScreenItem(DWORD_PTR nScreen) const {
	for (HTREEITEM hGroup = m_wndTree.GetRootItem(); hGroup != NULL; hGroup = m_wndTree.GetNextSiblingItem(hGroup)) {
		for (HTREEITEM hItem = m_wndTree.GetChildItem(hGroup); hItem != NULL; hItem = m_wndTree.GetNextSiblingItem(hItem)) {
			if (m_wndTree.GetItemData(hItem) == nScreen)
				return hItem;
		}
	}
	return NULL;
}

void SageSidebarPanel::SelectScreen(DWORD_PTR nScreen) {
	HTREEITEM hItem = FindScreenItem(nScreen);
	if (hItem != NULL)
		m_wndTree.SelectItem(hItem);
}

void SageSidebarPanel::Layout(const CRect& rectPanel) {
	MoveWindow(rectPanel);
	if (!::IsWindow(m_wndTree.GetSafeHwnd()))
		return;

	CRect rectClient;
	GetClientRect(&rectClient);
	if (rectClient.IsRectEmpty())
		return;

	int nTreeTop = SAGE_HEADER_HEIGHT + SAGE_SIDEBAR_TREE_TOP_PAD;
	m_wndTitle.MoveWindow(
		SAGE_SIDEBAR_PAD_X, 0,
		rectClient.Width() - SAGE_SIDEBAR_PAD_X, SAGE_HEADER_HEIGHT);
	m_wndTree.MoveWindow(
		0, nTreeTop, rectClient.Width(), rectClient.Height() - nTreeTop - SAGE_MARGIN);
}

BOOL SageSidebarPanel::OnEraseBkgnd(CDC* pDC) {
	CRect rectClient;
	GetClientRect(&rectClient);
	pDC->FillSolidRect(rectClient, SAGE_COLOR_SIDEBAR);
	pDC->FillSolidRect(
		0, SAGE_HEADER_HEIGHT, rectClient.Width(), SAGE_BORDER_THICKNESS,
		SAGE_COLOR_SIDEBAR_DIVIDER);
	return TRUE;
}

void SageSidebarPanel::NotifyParent(UINT nMessage, WPARAM wParam) {
	CWnd* pParent = GetParent();
	if (pParent == NULL || !::IsWindow(pParent->GetSafeHwnd()))
		return;
	pParent->SendMessage(nMessage, wParam, 0);
}

void SageSidebarPanel::OnSelectionChanging(NMHDR* pNMHDR, LRESULT* pResult) {
	*pResult = 0;
	NMTREEVIEW* pTreeView = reinterpret_cast<NMTREEVIEW*>(pNMHDR);
	if (pTreeView == NULL || pTreeView->itemNew.hItem == NULL)
		return;
	DWORD_PTR nItemData = m_wndTree.GetItemData(pTreeView->itemNew.hItem);
	CWnd* pParent = GetParent();
	if (nItemData == SAGE_SIDEBAR_ACTION_NONE || pParent == NULL || !::IsWindow(pParent->GetSafeHwnd()))
		return;
	*pResult = pParent->SendMessage(WM_SAGE_SIDEBAR_SCREEN_CHANGING, static_cast<WPARAM>(nItemData), 0);
}

void SageSidebarPanel::OnSelectionChanged(NMHDR* pNMHDR, LRESULT* pResult) {
	UNREFERENCED_PARAMETER(pNMHDR);
	*pResult = 0;

	HTREEITEM hItem = m_wndTree.GetSelectedItem();
	if (hItem == NULL)
		return;

	DWORD_PTR nItemData = m_wndTree.GetItemData(hItem);
	if (nItemData == SAGE_SIDEBAR_ACTION_NONE)
		return;

	if (IsScreenItem(nItemData)) {
		m_hLastWorkflowItem = hItem;
		m_nSelectedWorkflow = SAGE_WORKFLOW_NONE;
		NotifyParent(WM_SAGE_SIDEBAR_SCREEN, static_cast<WPARAM>(nItemData));
		return;
	}

	int nWorkflowType = static_cast<int>(nItemData);
	m_hLastWorkflowItem = hItem;
	if (nWorkflowType == m_nSelectedWorkflow)
		return;

	m_nSelectedWorkflow = nWorkflowType;
	NotifyParent(WM_SAGE_SIDEBAR_WORKFLOW, static_cast<WPARAM>(nWorkflowType));
}
