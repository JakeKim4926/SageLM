
#include "pch.h"
#include "framework.h"
#ifndef SHARED_HANDLERS
#include "SageLM.h"
#endif

#include "app/ui/frame/SageLMDoc.h"
#include "app/ui/view/SageLMView.h"
#include "app/ui/drawing/SageEdit.h"
#include "app/ui/statement/SageStatementViewDefine.h"
#include "app/ui/prepayment/SagePrepaymentViewDefine.h"
#include "app/ui/drawing/SageUiResources.h"
#include "app/core/workflow/ISageWorkflowHandler.h"
#include "app/core/workflow/SageWorkflowRegistry.h"
#include <uxtheme.h>
#pragma comment(lib, "uxtheme.lib")

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

static CString BuildDroppedPathList(HDROP hDropInfo) {
	CString strPaths;
	UINT nFileCount = DragQueryFileW(hDropInfo, 0xFFFFFFFF, NULL, 0);
	for (UINT i = 0; i < nFileCount; ++i) {
		UINT nLength = DragQueryFileW(hDropInfo, i, NULL, 0);
		if (nLength == 0)
			continue;
		CString strPath;
		LPWSTR pszPath = strPath.GetBuffer(static_cast<int>(nLength) + 1);
		DragQueryFileW(hDropInfo, i, pszPath, nLength + 1);
		strPath.ReleaseBuffer();
		if (!strPaths.IsEmpty())
			strPaths += L"\r\n";
		strPaths += strPath;
	}
	return strPaths;
}

void CSageLMView::EnableFileDropForWindow(CWnd& wnd) {
	HWND hWnd = wnd.GetSafeHwnd();
	if (hWnd == NULL || !::IsWindow(hWnd))
		return;

	::DragAcceptFiles(hWnd, TRUE);
	::ChangeWindowMessageFilterEx(hWnd, WM_DROPFILES, MSGFLT_ALLOW, NULL);
	::ChangeWindowMessageFilterEx(hWnd, WM_COPYDATA, MSGFLT_ALLOW, NULL);
	::ChangeWindowMessageFilterEx(hWnd, 0x0049, MSGFLT_ALLOW, NULL);
}

IMPLEMENT_DYNCREATE(CSageLMView, CView)

BEGIN_MESSAGE_MAP(CSageLMView, CView)
	ON_WM_CREATE()
	ON_WM_SIZE()
	ON_WM_ERASEBKGND()
	ON_WM_CTLCOLOR()
	ON_MESSAGE(WM_SAGE_SIDEBAR_WORKFLOW, &CSageLMView::OnSidebarWorkflow)
	ON_MESSAGE(WM_SAGE_SIDEBAR_SCREEN, &CSageLMView::OnSidebarScreen)
	ON_MESSAGE(WM_SAGE_DELIVERY_REQUESTED, &CSageLMView::OnDeliveryRequested)
	ON_MESSAGE(WM_SAGE_SCREEN_REQUESTED, &CSageLMView::OnScreenRequested)
	ON_MESSAGE(WM_SAGE_WORKSPACE_TAB_CHANGED, &CSageLMView::OnWorkspaceTabChanged)
	ON_MESSAGE(WM_SAGE_WORKSPACE_STATUS, &CSageLMView::OnWorkspaceStatus)
	ON_MESSAGE(WM_SAGE_WORKSPACE_STATE_CHANGED, &CSageLMView::OnWorkspaceStateChanged)
	ON_MESSAGE(WM_SAGE_LEDGER_DATA_CHANGED, &CSageLMView::OnLedgerDataChanged)
	ON_MESSAGE(WM_SAGE_SIDEBAR_SCREEN_CHANGING, &CSageLMView::OnSidebarScreenChanging)
	ON_MESSAGE(WM_SAGE_LEAVE_READY, &CSageLMView::OnLeaveReady)
	ON_WM_DROPFILES()
END_MESSAGE_MAP()

CSageLMView::CSageLMView() noexcept
	: m_nCurrentWorkflow(SAGE_WORKFLOW_LEDGER_IMPORT)
	, m_nScreen(SAGE_SIDEBAR_ACTION_NONE)
	{
	m_brushListHeader.CreateSolidBrush(SAGE_COLOR_LIST_HEADER);
}

CSageLMView::~CSageLMView() {}

BOOL CSageLMView::PreCreateWindow(CREATESTRUCT& cs) {
	cs.style |= WS_CLIPCHILDREN;
	return CView::PreCreateWindow(cs);
}

BOOL CSageLMView::PreTranslateMessage(MSG* pMsg) {
	if (pMsg && pMsg->message == WM_DROPFILES) {
		OnDropFiles(reinterpret_cast<HDROP>(pMsg->wParam));
		return TRUE;
	}
	if (SageHandleEditSelectAll(pMsg))
		return TRUE;
	return CView::PreTranslateMessage(pMsg);
}

int CSageLMView::OnCreate(LPCREATESTRUCT lpCreateStruct) {
	if (CView::OnCreate(lpCreateStruct) == -1)
		return -1;

	CreateChildControls();
	EnableFileDropForWindow(*this);
	CFrameWnd* pFrame = GetParentFrame();
	if (pFrame != NULL)
		EnableFileDropForWindow(*pFrame);
	SetStatusText(SAGE_UI_READY);
	return 0;
}

void CSageLMView::CreateChildControls() {
	m_panelHeader.Create(this, ID_SAGE_HEADER_PANEL);
	m_panelHeader.ShowWindow(SW_SHOW);
	m_panelSidebar.Create(this, ID_SAGE_SIDEBAR_PANEL);
	m_panelSidebar.ShowWindow(SW_SHOW);
	m_panelWorkspace.Create(this, ID_SAGE_WORKSPACE_PANEL);
	m_panelWorkspace.EnableFileDrop();
	m_panelWorkspace.ShowWindow(SW_SHOW);
	m_panelLedger.Create(this, ID_SAGE_LEDGER_PANEL);
	m_panelDelivery.Create(this, ID_SAGE_DELIVERY_PANEL);
	m_panelOrder.Create(this, ID_SAGE_ORDER_PANEL);
	m_panelPrice.Create(this, ID_SAGE_PRICE_PANEL);
	m_panelCustomer.Create(this, ID_SAGE_CUSTOMER_PANEL);
	m_panelStatement.Create(this, ID_SAGE_STATEMENT_PANEL);
	m_panelPrepayment.Create(this, ID_SAGE_PREPAYMENT_PANEL);

	OnWorkflowChanged();
	m_panelSidebar.BuildTree();
}

void CSageLMView::OnSize(UINT nType, int cx, int cy) {
	CView::OnSize(nType, cx, cy);
	LayoutChildControls();
}

void CSageLMView::LayoutChildControls() {
	if (!::IsWindow(m_panelSidebar.GetSafeHwnd()))
		return;

	CRect rectClient;
	GetClientRect(&rectClient);

	m_panelSidebar.Layout(CRect(0, 0, SAGE_SIDEBAR_WIDTH, rectClient.Height()));
	m_panelHeader.Layout(CRect(
		SAGE_SIDEBAR_WIDTH + SAGE_BORDER_THICKNESS,
		0,
		rectClient.Width(),
		SAGE_HEADER_HEIGHT + SAGE_BORDER_THICKNESS));

	InvalidateContentArea();

	CRect rectContent(
		SAGE_SIDEBAR_WIDTH + SAGE_BORDER_THICKNESS,
		SAGE_HEADER_HEIGHT + SAGE_BORDER_THICKNESS,
		rectClient.Width(),
		rectClient.Height());
	m_panelWorkspace.Layout(rectContent);
	m_panelWorkspace.RefreshVisibility();
	if (::IsWindow(m_panelLedger.GetSafeHwnd()))
		m_panelLedger.Layout(rectContent);
	if (::IsWindow(m_panelDelivery.GetSafeHwnd()))
		m_panelDelivery.Layout(rectContent);
	if (::IsWindow(m_panelOrder.GetSafeHwnd()))
		m_panelOrder.Layout(rectContent);
	if (::IsWindow(m_panelPrice.GetSafeHwnd()))
		m_panelPrice.Layout(rectContent);
	if (::IsWindow(m_panelCustomer.GetSafeHwnd()))
		m_panelCustomer.Layout(rectContent);
	if (::IsWindow(m_panelStatement.GetSafeHwnd()))
		m_panelStatement.Layout(rectContent);
	if (::IsWindow(m_panelPrepayment.GetSafeHwnd()))
		m_panelPrepayment.Layout(rectContent);
	m_panelWorkspace.ShowWindow((m_nScreen == SAGE_SIDEBAR_ACTION_NONE) ? SW_SHOW : SW_HIDE);
	if (::IsWindow(m_panelLedger.GetSafeHwnd()))
		m_panelLedger.ShowWindow((m_nScreen == SAGE_SIDEBAR_SCREEN_LEDGER) ? SW_SHOW : SW_HIDE);
	if (::IsWindow(m_panelDelivery.GetSafeHwnd()))
		m_panelDelivery.ShowWindow((m_nScreen == SAGE_SIDEBAR_SCREEN_DELIVERY) ? SW_SHOW : SW_HIDE);
	if (::IsWindow(m_panelOrder.GetSafeHwnd()))
		m_panelOrder.ShowWindow((m_nScreen == SAGE_SIDEBAR_SCREEN_ORDER) ? SW_SHOW : SW_HIDE);
	if (::IsWindow(m_panelPrice.GetSafeHwnd()))
		m_panelPrice.ShowWindow((m_nScreen == SAGE_SIDEBAR_SCREEN_PRICE) ? SW_SHOW : SW_HIDE);
	if (::IsWindow(m_panelCustomer.GetSafeHwnd()))
		m_panelCustomer.ShowWindow((m_nScreen == SAGE_SIDEBAR_SCREEN_CUSTOMER) ? SW_SHOW : SW_HIDE);
	if (::IsWindow(m_panelStatement.GetSafeHwnd()))
		m_panelStatement.ShowWindow((m_nScreen == SAGE_SIDEBAR_SCREEN_STATEMENT) ? SW_SHOW : SW_HIDE);
	if (::IsWindow(m_panelPrepayment.GetSafeHwnd()))
		m_panelPrepayment.ShowWindow((m_nScreen == SAGE_SIDEBAR_SCREEN_PREPAYMENT) ? SW_SHOW : SW_HIDE);
}

void CSageLMView::OnDraw(CDC* pDC) {
	CSageLMDoc* pDoc = GetDocument();
	ASSERT_VALID(pDoc);
	CRect rectClient;
	GetClientRect(&rectClient);
	pDC->FillSolidRect(rectClient, SAGE_COLOR_APP_BACKGROUND);
	pDC->FillSolidRect(SAGE_SIDEBAR_WIDTH, 0, 1, rectClient.Height(), SAGE_COLOR_BORDER);
}


void CSageLMView::InvalidateContentArea() {
	CRect rectContent;
	GetClientRect(&rectContent);
	rectContent.left += SAGE_SIDEBAR_WIDTH;
	InvalidateRect(rectContent, TRUE);
}


int CSageLMView::GetSelectedWorkflow() const {
	return m_nCurrentWorkflow;
}

BOOL CSageLMView::IsWorkflowRunning() const {
	return (m_panelWorkspace.IsRunning() || m_panelDelivery.IsBusy() || m_panelOrder.IsBusy()
		|| m_panelPrice.IsBusy() || m_panelCustomer.IsBusy() || m_panelStatement.IsBusy()
		|| m_panelPrepayment.IsBusy() || m_panelLedger.IsBusy()) ? TRUE : FALSE;
}

ISageWorkflowHandler* CSageLMView::FindCurrentHandler() const {
	return SageWorkflowRegistry::FindHandler(GetSelectedWorkflow());
}

void CSageLMView::OnWorkflowChanged() {
	ISageWorkflowHandler* pHandler = FindCurrentHandler();
	m_panelWorkspace.SetWorkflow(m_nCurrentWorkflow, pHandler);
	m_panelWorkspace.RestoreWorkflowState(m_nCurrentWorkflow);

	m_panelHeader.SetCategory(m_panelSidebar.GetSelectedCategory());
	if (pHandler != NULL) {
		m_panelHeader.SetTitle(pHandler->GetHeaderTitle());
		m_panelWorkspace.ApplyWorkflowLabels(pHandler);
	}
	m_panelWorkspace.RebuildResultTable();
	LayoutChildControls();
	if (!m_panelWorkspace.IsRunning())
		SetStatusText(SAGE_UI_READY);
}

LPCWSTR CSageLMView::GetScreenTitle(DWORD_PTR nScreen) const {
	if (nScreen == SAGE_SIDEBAR_SCREEN_DELIVERY)
		return SAGE_UI_DELIVERY_SCREEN_TITLE;
	if (nScreen == SAGE_SIDEBAR_SCREEN_ORDER)
		return SAGE_UI_ORDER_SCREEN_TITLE;
	if (nScreen == SAGE_SIDEBAR_SCREEN_PRICE)
		return SAGE_UI_PRICE_SCREEN_TITLE;
	if (nScreen == SAGE_SIDEBAR_SCREEN_CUSTOMER)
		return SAGE_UI_CUSTOMER_SCREEN_TITLE;
	if (nScreen == SAGE_SIDEBAR_SCREEN_STATEMENT)
		return SAGE_UI_STATEMENT_SCREEN_TITLE;
	if (nScreen == SAGE_SIDEBAR_SCREEN_PREPAYMENT)
		return SAGE_UI_PREPAYMENT_SCREEN_TITLE;
	return SAGE_UI_LEDGER_SCREEN_TITLE;
}

LRESULT CSageLMView::OnSidebarScreen(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(lParam);
	m_panelWorkspace.SaveWorkflowState(m_nCurrentWorkflow);
	m_nScreen = static_cast<DWORD_PTR>(wParam);
	m_panelHeader.SetTitle(GetScreenTitle(m_nScreen));
	m_panelHeader.SetCategory(m_panelSidebar.GetSelectedCategory());
	LayoutChildControls();
	if (m_nScreen == SAGE_SIDEBAR_SCREEN_LEDGER)
		m_panelLedger.Activate();
	if (m_nScreen == SAGE_SIDEBAR_SCREEN_ORDER)
		m_panelOrder.Activate();
	if (m_nScreen == SAGE_SIDEBAR_SCREEN_PRICE)
		m_panelPrice.Activate();
	if (m_nScreen == SAGE_SIDEBAR_SCREEN_CUSTOMER)
		m_panelCustomer.Activate();
	if (m_nScreen == SAGE_SIDEBAR_SCREEN_STATEMENT)
		m_panelStatement.Activate();
	if (m_nScreen == SAGE_SIDEBAR_SCREEN_PREPAYMENT)
		m_panelPrepayment.Activate();
	return 0;
}

BOOL CSageLMView::ConfirmClose() {
	return (m_panelOrder.RequestLeave(SAGE_SIDEBAR_ACTION_NONE, TRUE)
		&& m_panelPrice.RequestLeave(SAGE_SIDEBAR_ACTION_NONE, TRUE)
		&& m_panelCustomer.RequestLeave(SAGE_SIDEBAR_ACTION_NONE, TRUE)
		&& m_panelStatement.RequestLeave(SAGE_SIDEBAR_ACTION_NONE, TRUE)) ? TRUE : FALSE;
}

LRESULT CSageLMView::OnSidebarScreenChanging(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(lParam);
	DWORD_PTR nTarget = static_cast<DWORD_PTR>(wParam);
	if (nTarget == m_nScreen)
		return FALSE;
	if (m_nScreen == SAGE_SIDEBAR_SCREEN_ORDER)
		return m_panelOrder.RequestLeave(nTarget, FALSE) ? FALSE : TRUE;
	if (m_nScreen == SAGE_SIDEBAR_SCREEN_PRICE)
		return m_panelPrice.RequestLeave(nTarget, FALSE) ? FALSE : TRUE;
	if (m_nScreen == SAGE_SIDEBAR_SCREEN_CUSTOMER)
		return m_panelCustomer.RequestLeave(nTarget, FALSE) ? FALSE : TRUE;
	if (m_nScreen == SAGE_SIDEBAR_SCREEN_STATEMENT)
		return m_panelStatement.RequestLeave(nTarget, FALSE) ? FALSE : TRUE;
	return FALSE;
}

LRESULT CSageLMView::OnLeaveReady(WPARAM wParam, LPARAM lParam) {
	if (lParam != 0) {
		CFrameWnd* pFrame = GetParentFrame();
		if (pFrame != NULL)
			pFrame->PostMessage(WM_CLOSE);
		return 0;
	}
	m_panelSidebar.SelectScreen(static_cast<DWORD_PTR>(wParam));
	return 0;
}

LRESULT CSageLMView::OnLedgerDataChanged(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(wParam);
	UNREFERENCED_PARAMETER(lParam);
	m_panelLedger.MarkDataChanged();
	m_panelStatement.MarkDataChanged();
	m_panelPrepayment.MarkDataChanged();
	return 0;
}

LRESULT CSageLMView::OnDeliveryRequested(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(wParam);
	const std::vector<__int64>* pIds = reinterpret_cast<const std::vector<__int64>*>(lParam);
	if (pIds == NULL)
		return 0;
	m_panelSidebar.SelectScreen(SAGE_SIDEBAR_SCREEN_DELIVERY);
	m_panelDelivery.StartWithItems(*pIds);
	return 0;
}

LRESULT CSageLMView::OnScreenRequested(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(lParam);
	m_panelSidebar.SelectScreen(static_cast<DWORD_PTR>(wParam));
	return 0;
}

LRESULT CSageLMView::OnSidebarWorkflow(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(lParam);
	m_nScreen = SAGE_SIDEBAR_ACTION_NONE;
	m_panelWorkspace.SaveWorkflowState(m_nCurrentWorkflow);
	m_nCurrentWorkflow = static_cast<int>(wParam);
	OnWorkflowChanged();
	return 0;
}

LRESULT CSageLMView::OnWorkspaceTabChanged(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(wParam);
	UNREFERENCED_PARAMETER(lParam);

	LayoutChildControls();
	Invalidate();
	return 0;
}

LRESULT CSageLMView::OnWorkspaceStatus(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(wParam);
	LPCWSTR pszStatus = reinterpret_cast<LPCWSTR>(lParam);
	if (pszStatus != NULL)
		SetStatusText(pszStatus);
	return 0;
}

LRESULT CSageLMView::OnWorkspaceStateChanged(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(wParam);
	UNREFERENCED_PARAMETER(lParam);
	m_panelWorkspace.SaveWorkflowState(m_nCurrentWorkflow);
	return 0;
}

void CSageLMView::OnDropFiles(HDROP hDropInfo) {
	CString strPaths = BuildDroppedPathList(hDropInfo);
	DragFinish(hDropInfo);
	m_panelWorkspace.ApplyDroppedInputPaths(strPaths);
}




BOOL CSageLMView::OnEraseBkgnd(CDC* pDC) {
	CRect rectClient;
	GetClientRect(&rectClient);
	pDC->FillSolidRect(rectClient, SAGE_COLOR_APP_BACKGROUND);
	pDC->FillSolidRect(0, 0, SAGE_SIDEBAR_WIDTH, rectClient.Height(), SAGE_COLOR_SIDEBAR);
	pDC->FillSolidRect(0, SAGE_HEADER_HEIGHT, SAGE_SIDEBAR_WIDTH, SAGE_BORDER_THICKNESS, SAGE_COLOR_SIDEBAR_DIVIDER);
	pDC->FillSolidRect(SAGE_SIDEBAR_WIDTH, 0, 1, rectClient.Height(), SAGE_COLOR_BORDER);
	return TRUE;
}

HBRUSH CSageLMView::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
	HBRUSH hBrush = CView::OnCtlColor(pDC, pWnd, nCtlColor);
	if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)))
		return hBrush;
	pDC->SetTextColor(SAGE_COLOR_TEXT);
	if (nCtlColor == CTLCOLOR_STATIC) {
		pDC->SetBkColor(SAGE_COLOR_APP_BACKGROUND);
		return SageUiResources::GetBrush(SAGE_BG_APP);
	}
	if (nCtlColor == CTLCOLOR_EDIT || nCtlColor == CTLCOLOR_LISTBOX) {
		pDC->SetBkColor(SAGE_COLOR_PANEL);
		return SageUiResources::GetBrush(SAGE_BG_PANEL);
	}
	return hBrush;
}

void CSageLMView::SetStatusText(const CString& strStatus) {
	CFrameWnd* pFrame = GetParentFrame();
	if (pFrame != NULL)
		pFrame->SetMessageText(strStatus);
}




#ifdef _DEBUG
void CSageLMView::AssertValid() const {
	CView::AssertValid();
}

void CSageLMView::Dump(CDumpContext& dc) const {
	CView::Dump(dc);
}

CSageLMDoc* CSageLMView::GetDocument() const {
	ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(CSageLMDoc)));
	return (CSageLMDoc*)m_pDocument;
}
#endif


