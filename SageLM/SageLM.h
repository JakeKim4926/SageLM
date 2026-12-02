
// SageLM.h: SageLM 애플리케이션의 기본 헤더 파일
//
#pragma once

#ifndef __AFXWIN_H__
	#error "PCH에 대해 이 파일을 포함하기 전에 'pch.h'를 포함합니다."
#endif

#include "resource.h"       // 주 기호입니다.
#include "SageDefine.h"

class SageExcelWorkbookReader;
class SageLedgerImportRepository;
class SageLedgerRepository;
class SageDeliveryRepository;
class SageOrderRepository;
class SagePriceRepository;
class SageCustomerRepository;
class SageDeliveryExcelWriter;
class SageStatementRepository;
class SageStatementExcelWriter;
class SagePrepaymentRepository;
class SageExcelTableWriter;

// CSageLMApp:
// 이 클래스의 구현에 대해서는 SageLM.cpp을(를) 참조하세요.
//

class CSageLMApp : public CWinApp
{
public:
	CSageLMApp() noexcept;


// 재정의입니다.
public:
	virtual BOOL InitInstance();
	virtual int ExitInstance();

// 구현입니다.
	afx_msg void OnAppAbout();
	DECLARE_MESSAGE_MAP()

private:
	HANDLE m_hPrivateFonts[SAGE_PRIVATE_FONT_COUNT];
	SageExcelWorkbookReader* m_pWorkbookReader;
	SageLedgerImportRepository* m_pLedgerImportRepository;
	SageLedgerRepository* m_pLedgerRepository;
	SageDeliveryRepository* m_pDeliveryRepository;
	SageOrderRepository* m_pOrderRepository;
	SagePriceRepository* m_pPriceRepository;
	SageCustomerRepository* m_pCustomerRepository;
	SageDeliveryExcelWriter* m_pDeliveryWriter;
	SageStatementRepository* m_pStatementRepository;
	SageStatementExcelWriter* m_pStatementWriter;
	SagePrepaymentRepository* m_pPrepaymentRepository;
	SageExcelTableWriter* m_pTableWriter;

	HANDLE LoadPrivateFont(UINT nResourceId);
	void LoadPrivateFonts();
	void ReleasePrivateFonts();
	void ConnectLedgerImport();
	void ConnectDelivery();
	void DisconnectDelivery();
	void DisconnectLedgerImport();
};

extern CSageLMApp theApp;
