
#pragma once

#include "SageDefine.h"
#include "app/ui/panels/SageWorkspacePanel.h"
#include "app/ui/panels/SageLedgerPanel.h"
#include "app/ui/panels/SageDeliveryPanel.h"
#include "app/ui/panels/SageOrderPanel.h"
#include "app/ui/panels/SagePricePanel.h"
#include "app/ui/panels/SageCustomerPanel.h"
#include "app/ui/panels/SageStatementPanel.h"
#include "app/ui/panels/SagePrepaymentPanel.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageUiResources.h"
#include "app/ui/panels/SageHeaderPanel.h"
#include "app/ui/panels/SageSidebarPanel.h"

class ISageWorkflowHandler;

class CSageLMView : public CView
{
protected:
    CSageLMView() noexcept;
    DECLARE_DYNCREATE(CSageLMView)

public:
    CSageLMDoc* GetDocument() const;
    BOOL IsWorkflowRunning() const;
    BOOL ConfirmClose();

public:
    virtual void OnDraw(CDC* pDC);
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
    virtual BOOL PreTranslateMessage(MSG* pMsg);

public:
    virtual ~CSageLMView();
#ifdef _DEBUG
    virtual void AssertValid() const;
    virtual void Dump(CDumpContext& dc) const;
#endif

protected:
    CBrush m_brushListHeader;
    int m_nCurrentWorkflow;

    SageHeaderPanel m_panelHeader;
    SageSidebarPanel m_panelSidebar;
    SageWorkspacePanel m_panelWorkspace;
    SageLedgerPanel m_panelLedger;
    SageDeliveryPanel m_panelDelivery;
    SageOrderPanel m_panelOrder;
    SagePricePanel m_panelPrice;
    SageCustomerPanel m_panelCustomer;
    SageStatementPanel m_panelStatement;
    SagePrepaymentPanel m_panelPrepayment;
    DWORD_PTR m_nScreen;

protected:
    void CreateChildControls();
    void LayoutChildControls();
    void SetStatusText(const CString& strStatus);
    int GetSelectedWorkflow() const;
    ISageWorkflowHandler* FindCurrentHandler() const;
    void InvalidateContentArea();
    void EnableFileDropForWindow(CWnd& wnd);
    LPCWSTR GetScreenTitle(DWORD_PTR nScreen) const;

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnWorkflowChanged();
    afx_msg LRESULT OnSidebarWorkflow(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnSidebarScreen(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnDeliveryRequested(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnScreenRequested(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnWorkspaceTabChanged(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnWorkspaceStatus(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnWorkspaceStateChanged(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnLedgerDataChanged(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnSidebarScreenChanging(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnLeaveReady(WPARAM wParam, LPARAM lParam);
    afx_msg void OnDropFiles(HDROP hDropInfo);

    DECLARE_MESSAGE_MAP()
};

#ifndef _DEBUG
inline CSageLMDoc* CSageLMView::GetDocument() const
   { return reinterpret_cast<CSageLMDoc*>(m_pDocument); }
#endif

