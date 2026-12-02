#pragma once

#include "pch.h"
#include "app/core/prepayment/SagePrepaymentDto.h"
#include "app/ui/prepayment/SagePrepaymentLoader.h"
#include "app/ui/drawing/SageGridCtrl.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageSearchBox.h"
#include "app/ui/drawing/SageFilterPillBar.h"
#include "app/ui/drawing/SageEmptyState.h"
#include "app/ui/drawing/SageSummaryBar.h"

enum SagePrepaymentViewState
{
    SAGE_PREPAYMENT_VIEW_LOADING,
    SAGE_PREPAYMENT_VIEW_ERROR,
    SAGE_PREPAYMENT_VIEW_READY
};

class SagePrepaymentBalanceSource : public ISageGridDataSource
{
public:
    SagePrepaymentBalanceSource();
    void SetRows(const std::vector<SagePrepaymentBalanceDto>* pBalances, const std::vector<int>* pRows);
    virtual BOOL FindCell(int nRow, int nColumn, SageGridCell& cell) const;

private:
    const std::vector<SagePrepaymentBalanceDto>* m_pBalances;
    const std::vector<int>* m_pRows;
};

class SagePrepaymentDepositSource : public ISageGridDataSource
{
public:
    SagePrepaymentDepositSource();
    void SetDeposits(const std::vector<SagePrepaymentDepositDto>* pDeposits);
    virtual BOOL FindCell(int nRow, int nColumn, SageGridCell& cell) const;

private:
    const std::vector<SagePrepaymentDepositDto>* m_pDeposits;
};

class SagePrepaymentSettleSource : public ISageGridDataSource
{
public:
    SagePrepaymentSettleSource();
    void SetSettles(const std::vector<SagePrepaymentSettleDto>* pSettles);
    virtual BOOL FindCell(int nRow, int nColumn, SageGridCell& cell) const;

private:
    const std::vector<SagePrepaymentSettleDto>* m_pSettles;
};

class SagePrepaymentPanel : public CWnd
{
public:
    SagePrepaymentPanel();

public:
    BOOL Create(CWnd* pParent, UINT nId);
    void Layout(const CRect& rectPanel);
    void Activate();
    BOOL IsBusy() const;

protected:
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnDestroy();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnSearch();
    afx_msg void OnPill();
    afx_msg void OnRetry();
    afx_msg LRESULT OnBalancesLoaded(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnDetailLoaded(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnGridSelectionChanged(WPARAM wParam, LPARAM lParam);
    DECLARE_MESSAGE_MAP()

private:
    void CreateBalanceControls();
    void CreateDetailControls();
    void ConfigureBalanceGrid(int nWidth);
    void ConfigureDepositGrid(int nWidth);
    void ConfigureSettleGrid(int nWidth);
    void LayoutBalanceCard(const CRect& rectCard);
    void LayoutDetail(const CRect& rectArea);
    void StartLoadBalances();
    void ApplyFilter();
    void UpdatePills();
    void UpdateBalanceSummary();
    void SelectCustomer(int nBalanceIndex);
    void ShowDetail();
    void ClearDetail();
    int  FindBalanceIndex(const CString& strCompany, const CString& strProfessor) const;
    void NotifyStatus(const CString& strStatus);

private:
    SagePrepaymentLoader m_loader;
    std::vector<SagePrepaymentBalanceDto> m_arrBalances;
    std::vector<int> m_arrRows;
    SagePrepaymentDetailDto m_detail;
    SagePrepaymentBalanceSource m_balanceSource;
    SagePrepaymentDepositSource m_depositSource;
    SagePrepaymentSettleSource m_settleSource;
    SagePrepaymentViewState m_nState;
    SagePrepaymentFilter m_nFilter;
    CString m_strKeyword;
    CString m_strCompany;
    CString m_strProfessor;
    BOOL m_bHasDetail;
    BOOL m_bDetailError;
    CRect m_rectLayout;
    CRect m_rectBalanceCard;
    CRect m_rectDepositCard;
    CRect m_rectSettleCard;
    int m_nBalanceColumnsWidth;
    int m_nDepositColumnsWidth;
    int m_nSettleColumnsWidth;

    CSageLabel m_wndBalanceTitle;
    CSageSearchBox m_wndSearch;
    CSageFilterPillBar m_wndPills;
    CSageGridCtrl m_wndBalanceGrid;
    CSageEmptyState m_wndBalanceState;
    CSageSummaryBar m_wndBalanceSummary;

    CSageLabel m_wndDetailTitle;
    CSageSummaryBar m_wndDetailSummary;
    CSageLabel m_wndDepositTitle;
    CSageLabel m_wndDepositCount;
    CSageGridCtrl m_wndDepositGrid;
    CSageLabel m_wndSettleTitle;
    CSageLabel m_wndSettleCount;
    CSageGridCtrl m_wndSettleGrid;
    CSageEmptyState m_wndDetailState;
};
