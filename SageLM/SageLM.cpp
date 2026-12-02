
// SageLM.cpp: 애플리케이션에 대한 클래스 동작을 정의합니다.
//

#include "pch.h"
#include "framework.h"
#include "afxwinappex.h"
#include "afxdialogex.h"
#include "SageLM.h"
#include "app/infra/db/SageDBMgr.h"
#include "app/infra/db/SageLedgerImportRepository.h"
#include "app/infra/db/SageLedgerRepository.h"
#include "app/core/ledger/SageLedgerAccess.h"
#include "app/infra/db/SageDeliveryRepository.h"
#include "app/infra/office/SageDeliveryExcelWriter.h"
#include "app/core/delivery/SageDeliveryAccess.h"
#include "app/infra/db/SageOrderRepository.h"
#include "app/core/order/SageOrderAccess.h"
#include "app/infra/db/SagePriceRepository.h"
#include "app/core/price/SagePriceAccess.h"
#include "app/infra/db/SageCustomerRepository.h"
#include "app/core/customer/SageCustomerAccess.h"
#include "app/infra/db/SageStatementRepository.h"
#include "app/infra/office/SageStatementExcelWriter.h"
#include "app/core/statement/SageStatementAccess.h"
#include "app/infra/db/SagePrepaymentRepository.h"
#include "app/core/prepayment/SagePrepaymentAccess.h"
#include "app/infra/office/SageExcelWorkbookReader.h"
#include "app/infra/office/SageExcelTableWriter.h"
#include "app/core/export/SageExportAccess.h"
#include "app/core/workflow/SageWorkflowRegistry.h"
#include "app/ui/frame/MainFrm.h"

#include "app/ui/frame/SageLMDoc.h"
#include "app/ui/view/SageLMView.h"
#include "app/ui/drawing/SageUiResources.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CSageLMApp

BEGIN_MESSAGE_MAP(CSageLMApp, CWinApp)
	ON_COMMAND(ID_APP_ABOUT, &CSageLMApp::OnAppAbout)
	// 표준 파일을 기초로 하는 문서 명령입니다.
	ON_COMMAND(ID_FILE_NEW, &CWinApp::OnFileNew)
	ON_COMMAND(ID_FILE_OPEN, &CWinApp::OnFileOpen)
END_MESSAGE_MAP()


// CSageLMApp 생성

CSageLMApp::CSageLMApp() noexcept
	: m_pWorkbookReader(NULL)
	, m_pLedgerImportRepository(NULL)
	, m_pLedgerRepository(NULL)
	, m_pDeliveryRepository(NULL)
	, m_pOrderRepository(NULL)
	, m_pPriceRepository(NULL)
	, m_pCustomerRepository(NULL)
	, m_pDeliveryWriter(NULL)
	, m_pStatementRepository(NULL)
	, m_pStatementWriter(NULL)
	, m_pPrepaymentRepository(NULL)
	, m_pTableWriter(NULL) {
	for (int i = 0; i < SAGE_PRIVATE_FONT_COUNT; ++i)
		m_hPrivateFonts[i] = NULL;

	// 다시 시작 관리자 지원
	m_dwRestartManagerSupportFlags = AFX_RESTART_MANAGER_SUPPORT_ALL_ASPECTS;
#ifdef _MANAGED
	// 애플리케이션을 공용 언어 런타임 지원을 사용하여 빌드한 경우(/clr):
	//     1) 이 추가 설정은 다시 시작 관리자 지원이 제대로 작동하는 데 필요합니다.
	//     2) 프로젝트에서 빌드하려면 System.Windows.Forms에 대한 참조를 추가해야 합니다.
	System::Windows::Forms::Application::SetUnhandledExceptionMode(System::Windows::Forms::UnhandledExceptionMode::ThrowException);
#endif

	// TODO: 아래 애플리케이션 ID 문자열을 고유 ID 문자열로 바꾸십시오(권장).
	// 문자열에 대한 서식: CompanyName.ProductName.SubProduct.VersionInformation
	SetAppID(_T("SageLM.AppID.NoVersion"));

	// TODO: 여기에 생성 코드를 추가합니다.
	// InitInstance에 모든 중요한 초기화 작업을 배치합니다.
}

// 유일한 CSageLMApp 개체입니다.

CSageLMApp theApp;


// CSageLMApp 초기화

BOOL CSageLMApp::InitInstance() {
	CWinApp::InitInstance();

	if (!AfxOleInit())
		return FALSE;

	LoadPrivateFonts();
	SageUiResources::Create();

	EnableTaskbarInteraction(FALSE);

	
	SetRegistryKey(_T("로컬 애플리케이션 마법사에서 생성된 애플리케이션"));
	LoadStdProfileSettings(4);  // MRU를 포함하여 표준 INI 파일 옵션을 로드합니다.

	CSingleDocTemplate* pDocTemplate;
	pDocTemplate = new CSingleDocTemplate(
		IDR_MAINFRAME,
		RUNTIME_CLASS(CSageLMDoc),
		RUNTIME_CLASS(CMainFrame),       // 주 SDI 프레임 창입니다.
		RUNTIME_CLASS(CSageLMView));
	if (!pDocTemplate)
		return FALSE;
	AddDocTemplate(pDocTemplate);


	// 표준 셸 명령, DDE, 파일 열기에 대한 명령줄을 구문 분석합니다.
	CCommandLineInfo cmdInfo;
	ParseCommandLine(cmdInfo);
	CString strError;

	if (sageDBMgr.Initialize(strError) == FALSE) {
		AfxMessageBox(strError);
		return FALSE;
	}
	ConnectLedgerImport();
	ConnectDelivery();

	// 명령줄에 지정된 명령을 디스패치합니다.
	// 응용 프로그램이 /RegServer, /Register, /Unregserver 또는 /Unregister로 시작된 경우 FALSE를 반환합니다.
	if (!ProcessShellCommand(cmdInfo))
		return FALSE;

	// 창 하나만 초기화되었으므로 이를 표시하고 업데이트합니다.
	m_pMainWnd->ShowWindow(SW_SHOWMAXIMIZED);
	m_pMainWnd->UpdateWindow();
	return TRUE;
}

int CSageLMApp::ExitInstance() {
	SageUiResources::Destroy();
	ReleasePrivateFonts();

	DisconnectDelivery();
	DisconnectLedgerImport();
	sageDBMgr.Finalize();

	return CWinApp::ExitInstance();
}

HANDLE CSageLMApp::LoadPrivateFont(UINT nResourceId) {
	HMODULE hModule = AfxGetResourceHandle();
	HRSRC hResource = ::FindResourceW(hModule, MAKEINTRESOURCEW(nResourceId), L"TTF");
	if (hResource == NULL)
		return NULL;

	HGLOBAL hGlobal = ::LoadResource(hModule, hResource);
	if (hGlobal == NULL)
		return NULL;

	void* pData = ::LockResource(hGlobal);
	DWORD dwSize = ::SizeofResource(hModule, hResource);
	if (pData == NULL || dwSize == 0)
		return NULL;

	DWORD dwFontCount = 0;
	return ::AddFontMemResourceEx(pData, dwSize, NULL, &dwFontCount);
}

void CSageLMApp::LoadPrivateFonts() {
	const UINT nFontResourceIds[SAGE_PRIVATE_FONT_COUNT] = {
		IDR_GMARKET_SANS_TTF_BOLD,
		IDR_GMARKET_SANS_TTF_LIGHT,
		IDR_GMARKET_SANS_TTF_MEDIUM,
		IDR_PRETENDARD_TTF_REGULAR,
		IDR_PRETENDARD_TTF_SEMIBOLD,
		IDR_PRETENDARD_TTF_BOLD,
		IDR_SAGELM_NUMERIC_TTF_REGULAR,
		IDR_SAGELM_NUMERIC_TTF_SEMIBOLD,
		IDR_SAGELM_NUMERIC_TTF_BOLD
	};
	for (int i = 0; i < SAGE_PRIVATE_FONT_COUNT; ++i)
		m_hPrivateFonts[i] = LoadPrivateFont(nFontResourceIds[i]);
}

void CSageLMApp::ReleasePrivateFonts() {
	for (int i = 0; i < SAGE_PRIVATE_FONT_COUNT; ++i) {
		if (m_hPrivateFonts[i] != NULL)
			::RemoveFontMemResourceEx(m_hPrivateFonts[i]);
		m_hPrivateFonts[i] = NULL;
	}
}

void CSageLMApp::ConnectLedgerImport() {
	m_pWorkbookReader = new SageExcelWorkbookReader();
	m_pLedgerRepository = new SageLedgerRepository(sageDBMgr.GetSqlContext());
	SageLedgerAccess::ConnectStore(m_pLedgerRepository);
	m_pLedgerImportRepository = new SageLedgerImportRepository(sageDBMgr.GetSqlContext());
	SageWorkflowRegistry::ConnectLedgerImport(m_pWorkbookReader, m_pLedgerImportRepository);
	m_pTableWriter = new SageExcelTableWriter();
	SageExportAccess::ConnectWriter(m_pTableWriter);
}

void CSageLMApp::DisconnectLedgerImport() {
	SageExportAccess::DisconnectWriter();
	delete m_pTableWriter;
	m_pTableWriter = NULL;
	SageWorkflowRegistry::ConnectLedgerImport(NULL, NULL);
	SageLedgerAccess::DisconnectStore();
	delete m_pLedgerRepository;
	m_pLedgerRepository = NULL;
	delete m_pLedgerImportRepository;
	m_pLedgerImportRepository = NULL;
	delete m_pWorkbookReader;
	m_pWorkbookReader = NULL;
}

void CSageLMApp::ConnectDelivery() {
	m_pDeliveryRepository = new SageDeliveryRepository(sageDBMgr.GetSqlContext());
	m_pDeliveryWriter = new SageDeliveryExcelWriter();
	SageDeliveryAccess::Connect(m_pDeliveryRepository, m_pDeliveryWriter);
	m_pOrderRepository = new SageOrderRepository(sageDBMgr.GetSqlContext(), m_pLedgerRepository);
	SageOrderAccess::ConnectStore(m_pOrderRepository);
	m_pPriceRepository = new SagePriceRepository(sageDBMgr.GetSqlContext());
	SagePriceAccess::ConnectStore(m_pPriceRepository);
	m_pCustomerRepository = new SageCustomerRepository(sageDBMgr.GetSqlContext());
	SageCustomerAccess::ConnectStore(m_pCustomerRepository);
	m_pStatementRepository = new SageStatementRepository(sageDBMgr.GetSqlContext());
	m_pStatementWriter = new SageStatementExcelWriter();
	SageStatementAccess::Connect(m_pStatementRepository, m_pStatementWriter);
	m_pPrepaymentRepository = new SagePrepaymentRepository(sageDBMgr.GetSqlContext());
	SagePrepaymentAccess::ConnectStore(m_pPrepaymentRepository);
}

void CSageLMApp::DisconnectDelivery() {
	SagePrepaymentAccess::DisconnectStore();
	delete m_pPrepaymentRepository;
	m_pPrepaymentRepository = NULL;
	SageStatementAccess::Disconnect();
	delete m_pStatementRepository;
	m_pStatementRepository = NULL;
	delete m_pStatementWriter;
	m_pStatementWriter = NULL;
	SageCustomerAccess::DisconnectStore();
	delete m_pCustomerRepository;
	m_pCustomerRepository = NULL;
	SagePriceAccess::DisconnectStore();
	delete m_pPriceRepository;
	m_pPriceRepository = NULL;
	SageOrderAccess::DisconnectStore();
	delete m_pOrderRepository;
	m_pOrderRepository = NULL;
	SageDeliveryAccess::Disconnect();
	delete m_pDeliveryRepository;
	m_pDeliveryRepository = NULL;
	delete m_pDeliveryWriter;
	m_pDeliveryWriter = NULL;
}

// CSageLMApp 메시지 처리기


// 응용 프로그램 정보에 사용되는 CAboutDlg 대화 상자입니다.

class CAboutDlg : public CDialogEx {
public:
	CAboutDlg() noexcept;

	// 대화 상자 데이터입니다.
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ABOUTBOX };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 지원입니다.

	// 구현입니다.
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() noexcept : CDialogEx(IDD_ABOUTBOX) {}

void CAboutDlg::DoDataExchange(CDataExchange* pDX) {
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()

// 대화 상자를 실행하기 위한 응용 프로그램 명령입니다.
void CSageLMApp::OnAppAbout() {
	CAboutDlg aboutDlg;
	aboutDlg.DoModal();
}

// CSageLMApp 메시지 처리기




