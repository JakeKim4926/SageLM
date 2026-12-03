#pragma once

#include "pch.h"
#include <map>
#include <set>
#include <deque>
#include "app/core/ledger/SageLedgerTypes.h"
#include "app/ui/ledger/SageLedgerLoader.h"
#include "app/ui/drawing/SageGridCtrl.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageButton.h"
#include "app/ui/drawing/SageComboBox.h"
#include "app/ui/drawing/SageSearchBox.h"
#include "app/ui/drawing/SageFilterPillBar.h"
#include "app/ui/drawing/SageOptionCheck.h"
#include "app/ui/drawing/SageSummaryBar.h"
#include "app/ui/drawing/SageSelectionBar.h"
#include "app/ui/drawing/SageEmptyState.h"
#include "app/ui/drawing/SageDetailLine.h"

enum SageLedgerViewState
{
    SAGE_LEDGER_VIEW_LOADING,
    SAGE_LEDGER_VIEW_READY,
    SAGE_LEDGER_VIEW_EMPTY,
    SAGE_LEDGER_VIEW_ERROR
};

class SageLedgerPanel : public CWnd, public ISageGridDataSource
{
public:
    SageLedgerPanel();

public:
    BOOL Create(CWnd* pParent, UINT nId);
    void Layout(const CRect& rectPanel);
    void Activate();
    void MarkDataChanged();
    BOOL IsBusy() const;
    virtual BOOL FindCell(int nRow, int nColumn, SageGridCell& cell) const;

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnDestroy();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg LRESULT OnQueryDone(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnPageDone(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnOptionsDone(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnGridSortRequested(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnGridSelectionChanged(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnGridGroupCheckClicked(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnGridVisibleRowsChanged(WPARAM wParam, LPARAM lParam);
    afx_msg void OnCompanyChanged();
    afx_msg void OnProfessorChanged();
    afx_msg void OnReset();
    afx_msg void OnItemSearch();
    afx_msg void OnStatusPill();
    afx_msg void OnReceivedPill();
    afx_msg void OnGroupCheck(UINT nId);
    afx_msg void OnSelectAll();
    afx_msg void OnClearSelection();
    afx_msg void OnDeliveryAction();
    afx_msg void OnReceiveAction();
    afx_msg void OnUnreceiveAction();
    afx_msg void OnConfirmAction();
    afx_msg void OnQuoteAction();
    afx_msg LRESULT OnUpdateDone(WPARAM wParam, LPARAM lParam);
    afx_msg void OnAddAction();
    afx_msg void OnEditAction();
    afx_msg void OnDeleteAction();
    afx_msg LRESULT OnGridRowActivated(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnRowLoaded(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnRowSaved(WPARAM wParam, LPARAM lParam);
    afx_msg void OnStateAction();
    afx_msg void OnExportAction();
    afx_msg LRESULT OnExportDone(WPARAM wParam, LPARAM lParam);
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    DECLARE_MESSAGE_MAP()

private:
    void CreateFilterControls();
    void CreateResultControls();
    void ConfigureGrid();
    void ApplyFonts();
    void LayoutFilterCard(const CRect& rectCard);
    int  LayoutLabeledField(CWnd& wndLabel, CWnd& wndField, int nX, int nTop, int nFieldWidth, int nFieldHeight);
    void LayoutEdit(CEdit& wndEdit, const CRect& rectBox);
    void LayoutGroupChecks(int nRight, int nTop);
    void LayoutResultArea(const CRect& rectArea);
    BOOL NeedsSelectionRow(int nAreaWidth);
    void DrawEditBorder(CDC* pDC, const CRect& rectBox);
    int  MeasureLabel(const CString& strText);

    BOOL ReadFilterFromControls(SageLedgerFilter& filter);
    BOOL IsValidDateText(const CString& strText) const;
    void StartQuery();
    void StartUpdate(SageLedgerUpdateKind nKind);
    void StartUpdateIds(SageLedgerUpdateKind nKind, const std::vector<__int64>& arrIds);
    BOOL ConfirmUpdate(SageLedgerUpdateKind nKind, int nCount);
    void StartRowLoad(__int64 nId);
    void SetBusy(BOOL bBusy);
    void CollectSelectedIds(std::vector<__int64>& arrIds) const;
    void RestoreSelection();
    CString BuildUpdateDoneText(SageLedgerUpdateKind nKind, int nCount) const;
    void AppendConfirmOutcome(const SageOrderConfirmOutcomeDto& outcome, CString& strStatus) const;
    void RequestVisiblePages(int nFirstRow, int nLastRow);
    void RequestPage(int nPage);
    void EvictPages(int nKeepPage);
    void StorePage(int nPage, std::vector<SageLedgerRecord>& arrRecords);
    void ReportFirstPaint();
    const SageLedgerRecord* FindRecord(int nRow) const;
    void ApplyCustomerOptions(const SageLedgerCustomerOptions& options, BOOL bCompanies);
    void FillCombo(CComboBox& wndCombo, const std::vector<CString>& arrItems, const CString& strSelected);

    void SetViewState(SageLedgerViewState nState, const CString& strError);
    void UpdateSummary();
    void UpdatePills();
    void UpdateSelectionBar();
    void UpdateDetailLine();
    void NotifyStatus(const CString& strStatus);

private:
    SageLedgerLoader m_loader;
    int m_nGeneration;
    BOOL m_bActivated;
    BOOL m_bFirstPagePending;
    ULONGLONG m_nQueryStartTick;
    SageLedgerFilter m_filter;
    SageLedgerSort m_sort;
    SageLedgerSummary m_summary;
    SageLedgerViewState m_nViewState;
    std::vector<__int64> m_arrIds;
    std::map<int, std::vector<SageLedgerRecord>> m_mapPages;
    std::set<int> m_setPendingPages;
    std::deque<int> m_arrPageOrder;
    std::set<__int64> m_setRestoreIds;
    CString m_strPendingStatus;
    BOOL m_bUpdating;
    BOOL m_bDataChanged;

    CSageLabel m_wndPeriodLabel;
    CEdit m_wndDateFrom;
    CSageLabel m_wndTildeLabel;
    CEdit m_wndDateTo;
    CSageLabel m_wndCompanyLabel;
    CSageComboBox m_wndCompany;
    CSageLabel m_wndProfessorLabel;
    CSageComboBox m_wndProfessor;
    CSageLabel m_wndItemLabel;
    CSageSearchBox m_wndItemSearch;
    CSageLabel m_wndOrderNoLabel;
    CEdit m_wndOrderNo;
    CSageButton m_wndResetBtn;
    CSageLabel m_wndStatusLabel;
    CSageFilterPillBar m_wndStatusPills;
    CSageLabel m_wndReceivedLabel;
    CSageFilterPillBar m_wndReceivedPills;
    CSageLabel m_wndGroupLabel;
    CSageOptionCheck m_wndGroupChecks[SAGE_LEDGER_GROUP_COUNT];

    CSageSummaryBar m_wndSummary;
    CSageSelectionBar m_wndSelection;
    CSageSelectionBar m_wndSelectionCount;
    CSageGridCtrl m_wndGrid;
    CSageDetailLine m_wndDetail;
    CSageEmptyState m_wndState;

    CRect m_rectFilterCard;
    CRect m_rectTableCard;
    CRect m_rectDivider;
    CRect m_rectResultArea;
    BOOL m_bSelectionRowWrapped;
    std::vector<CRect> m_arrEditBoxes;
};
