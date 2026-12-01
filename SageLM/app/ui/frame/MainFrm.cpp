
// MainFrm.cpp: CMainFrame 클래스의 구현
//

#include "pch.h"
#include "framework.h"
#include "SageLM.h"

#include "app/ui/frame/MainFrm.h"
#include "app/ui/frame/SageLMDoc.h"
#include "app/ui/view/SageLMView.h"
#include "app/ui/dialogs/SageMessageBoxDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CMainFrame

IMPLEMENT_DYNCREATE(CMainFrame, CFrameWnd)

BEGIN_MESSAGE_MAP(CMainFrame, CFrameWnd)
	ON_WM_CREATE()
	ON_WM_CLOSE()
	ON_WM_QUERYENDSESSION()
END_MESSAGE_MAP()

static UINT indicators[] =
{
	ID_SEPARATOR,           // 상태 줄 표시기
	ID_INDICATOR_CAPS,
	ID_INDICATOR_NUM,
	ID_INDICATOR_SCRL,
};

// CMainFrame 생성/소멸

CMainFrame::CMainFrame() noexcept
{
	// TODO: 여기에 멤버 초기화 코드를 추가합니다.
}

CMainFrame::~CMainFrame()
{
}

int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CFrameWnd::OnCreate(lpCreateStruct) == -1)
		return -1;

	SetMenu(NULL);

	if (!m_wndStatusBar.Create(this))
	{
		TRACE0("상태 표시줄을 만들지 못했습니다.\n");
		return -1;      // 만들지 못했습니다.
	}
	m_wndStatusBar.SetIndicators(indicators, sizeof(indicators)/sizeof(UINT));

	return 0;
}

BOOL CMainFrame::PreCreateWindow(CREATESTRUCT& cs)
{
	if( !CFrameWnd::PreCreateWindow(cs) )
		return FALSE;
	cs.style &= ~(FWS_ADDTOTITLE | WS_THICKFRAME | WS_MAXIMIZEBOX);
	cs.lpszName = L"SageLM";
	return TRUE;
}

BOOL CMainFrame::IsWorkflowRunning() const {
	CSageLMView* pView = DYNAMIC_DOWNCAST(CSageLMView, GetActiveView());
	return (pView != NULL && pView->IsWorkflowRunning()) ? TRUE : FALSE;
}

void CMainFrame::OnClose() {
	if (IsWorkflowRunning()) {
		ShowSageMessageBox(SAGE_UI_CLOSE_BLOCKED_WHILE_RUNNING, MB_ICONWARNING);
		return;
	}
	CSageLMView* pView = DYNAMIC_DOWNCAST(CSageLMView, GetActiveView());
	if (pView != NULL && !pView->ConfirmClose())
		return;
	CFrameWnd::OnClose();
}

BOOL CMainFrame::OnQueryEndSession() {
	if (IsWorkflowRunning())
		return FALSE;
	return CFrameWnd::OnQueryEndSession();
}

// CMainFrame 진단

#ifdef _DEBUG
void CMainFrame::AssertValid() const
{
	CFrameWnd::AssertValid();
}

void CMainFrame::Dump(CDumpContext& dc) const
{
	CFrameWnd::Dump(dc);
}
#endif //_DEBUG


// CMainFrame 메시지 처리기


