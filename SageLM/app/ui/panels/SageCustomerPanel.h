#pragma once

#include "pch.h"
#include "app/ui/customer/SageCustomerLoader.h"
#include "app/ui/panels/SageCompanyNamesPanel.h"
#include "app/ui/panels/SageSplitRulePanel.h"

class SageCustomerPanel : public CWnd
{
public:
    SageCustomerPanel();

public:
    BOOL Create(CWnd* pParent, UINT nId);
    void Layout(const CRect& rectPanel);
    void Activate();
    BOOL IsBusy() const;
    BOOL RequestLeave(DWORD_PTR nTarget, BOOL bClosing);

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnDestroy();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg LRESULT OnLoaded(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnNamesSaved(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnRulesSaved(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnSaveNamesRequested(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnSaveRulesRequested(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnAddRequested(WPARAM wParam, LPARAM lParam);
    DECLARE_MESSAGE_MAP()

private:
    BOOL IsDirty() const;
    void StartLoad();
    BOOL StartSaveNames(const std::vector<SageCompanyNameDto>& arrCompanies);
    BOOL StartSaveRules();
    BOOL ContinuePendingSave();
    void FinishSave(const CString& strStatus);
    void SetWorking(BOOL bWorking);
    void NotifyStatus(const CString& strStatus);

private:
    SageCustomerLoader m_loader;
    BOOL m_bWorking;
    BOOL m_bSavingAddedCompany;
    SageCompanyNameDto m_addedCompany;
    BOOL m_bSaveRulesAfterNames;
    BOOL m_bLeavePending;
    BOOL m_bLeaveClosing;
    DWORD_PTR m_nLeaveTarget;
    CString m_strPendingStatus;
    SageCompanyNamesPanel m_wndNames;
    SageSplitRulePanel m_wndRules;
};
