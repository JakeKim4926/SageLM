#pragma once

#include "pch.h"
#include "app/core/prepayment/SagePrepaymentDto.h"
#include "app/core/prepayment/SagePrepaymentEditor.h"
#include "app/ui/drawing/SageUiResources.h"
#include "app/ui/prepayment/SagePrepaymentLoader.h"
#include "app/ui/drawing/SageGridCtrl.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageSearchBox.h"
#include "app/ui/export/SageExportRunner.h"
#include "app/ui/drawing/SageFilterPillBar.h"
#include "app/ui/drawing/SageEmptyState.h"
#include "app/ui/drawing/SageSummaryBar.h"
#include "app/ui/drawing/SageButton.h"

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
    void MarkDataChanged();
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
    afx_msg LRESULT OnCandidatesLoaded(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnSaved(WPARAM wParam, LPARAM lParam);
    afx_msg void OnDepositAdd();
    afx_msg void OnDepositEdit();
    afx_msg void OnDepositDelete();
    afx_msg void OnSettleAdd();
    afx_msg void OnSettleEdit();
    afx_msg void OnSettleDelete();
    afx_msg void OnExport();
    afx_msg LRESULT OnExportDone(WPARAM wParam, LPARAM lParam);
    DECLARE_MESSAGE_MAP()

private:
    void CreateBalanceControls();
    void CreateDetailControls();
    void CreateHeaderButton(CSageButton& wndButton, LPCWSTR pszText, UINT nId, SageButtonVariant nVariant, SageButtonIcon nIcon);
    int  MeasureHeaderButton(LPCWSTR pszText);
    int  MeasureText(const CString& strText, SageFontRole nRole);
    void LayoutCardHeader(const CRect& rectCard, CSageLabel& wndTitle, CSageLabel& wndCount, CSageButton& wndEdit,
                          CSageButton& wndDelete, CSageButton& wndAdd);
    void UpdateEditButtons();
    int  FindSelectedRow(const CSageGridCtrl& wndGrid, int nRowCount) const;
    void OpenDepositDialog(const SagePrepaymentDepositInputDto& input, __int64 nId);
    void OpenSettleDialog(const SagePrepaymentSettleInputDto& input, const CString& strStoredDate, __int64 nId);
    void SubmitDelete(__int64 nId, const CString& strQuestion);
    void BeginSave(BOOL bSubmitted, SagePrepaymentSaveAction nAction);
    void SelectPendingRow();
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
    SageExportRunner m_exporter;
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
    std::vector<SagePrepaymentOrderCandidateDto> m_arrCandidates;
    std::vector<CString> m_arrCandidateKeys;
    std::vector<CString> m_arrUnits;
    BOOL m_bCandidatesReady;
    BOOL m_bSaving;
    SagePrepaymentSaveAction m_nPendingAction;
    __int64 m_nPendingId;
    CString m_strSavedStatus;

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
    CSageButton m_wndDepositEditBtn;
    CSageButton m_wndDepositDeleteBtn;
    CSageButton m_wndDepositAddBtn;
    CSageButton m_wndSettleEditBtn;
    CSageButton m_wndSettleDeleteBtn;
    CSageButton m_wndSettleAddBtn;
    CSageButton m_wndExportBtn;
    CSageEmptyState m_wndDetailState;
};
