#pragma once

#include "pch.h"
#include "app/core/statement/SageStatementBoard.h"
#include "app/core/customer/SageCustomerDto.h"
#include "app/ui/statement/SageStatementLoader.h"
#include "app/ui/panels/SageStatementBoardPanel.h"
#include "app/ui/drawing/SageGridCtrl.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageBadge.h"
#include "app/ui/drawing/SageButton.h"
#include "app/ui/drawing/SageComboBox.h"
#include "app/ui/drawing/SageEdit.h"
#include "app/ui/drawing/SageEmptyState.h"
#include "app/ui/drawing/SageInlineError.h"
#include "app/ui/drawing/SageRuleCheckBar.h"
#include "app/ui/drawing/SageStatusCard.h"
#include "app/ui/drawing/SageSummaryBar.h"

enum SageStatementViewState
{
    SAGE_STATEMENT_VIEW_EMPTY,
    SAGE_STATEMENT_VIEW_LOADING,
    SAGE_STATEMENT_VIEW_ERROR,
    SAGE_STATEMENT_VIEW_READY,
    SAGE_STATEMENT_VIEW_SAVING,
    SAGE_STATEMENT_VIEW_DONE
};

class SageStatementTargetSource : public ISageGridDataSource
{
public:
    SageStatementTargetSource();
    void SetBoard(const SageStatementBoard* pBoard);
    virtual BOOL FindCell(int nRow, int nColumn, SageGridCell& cell) const;

private:
    const SageStatementBoard* m_pBoard;
};

class SageStatementResultSource : public ISageGridDataSource
{
public:
    SageStatementResultSource();
    void SetResults(const std::vector<SageStatementFileResultDto>* pFiles, const std::vector<int>* pLineCounts);
    virtual BOOL FindCell(int nRow, int nColumn, SageGridCell& cell) const;

private:
    const std::vector<SageStatementFileResultDto>* m_pFiles;
    const std::vector<int>* m_pLineCounts;
};

class SageStatementPanel : public CWnd
{
public:
    SageStatementPanel();

public:
    BOOL Create(CWnd* pParent, UINT nId);
    void Layout(const CRect& rectPanel);
    void Activate();
    void MarkDataChanged();
    BOOL IsBusy() const;
    BOOL RequestLeave(DWORD_PTR nTarget, BOOL bClosing);

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnDestroy();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnCompanyChanged();
    afx_msg void OnProfessorChanged();
    afx_msg void OnChooseFolder();
    afx_msg void OnSave();
    afx_msg void OnOpenFolder();
    afx_msg LRESULT OnCustomersLoaded(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnTargetsLoaded(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnPublishProgress(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnPublished(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnSheetDateChanged(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnGridCellClicked(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnGridSortRequested(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnMoveRequested(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnSheetDeleteRequested(WPARAM wParam, LPARAM lParam);
    afx_msg void OnAddSheet();
    DECLARE_MESSAGE_MAP()

private:
    void CreateTargetControls();
    void CreateBoardControls();
    void ConfigureTargetGrid(int nTableWidth);
    void ConfigureResultGrid(int nTableWidth);
    void LayoutTargetCard(const CRect& rectCard);
    void LayoutBoardCard(const CRect& rectCard);
    void LayoutBottomBar(const CRect& rectCard);
    int  MeasureText(const CString& strText, SageFontRole nRole);

    void FillCompanies();
    void FillProfessors(const CString& strCompany);
    CString GetComboText(const CSageComboBox& wndCombo) const;
    void SelectComboText(CSageComboBox& wndCombo, const CString& strText);
    BOOL FindSplitRule(const CString& strCompany, const CString& strProfessor) const;
    BOOL ConfirmDiscard(LPCWSTR pszMessage);
    void StartLoadTargets(BOOL bKeepResult);
    void AskSplit();
    void OpenSplitDialog(int nSheet, int nLine);

    void SetViewState(SageStatementViewState nState);
    void RefreshBoard();
    void UpdateTargetSummary();
    void UpdateRuleBar(const SageStatementBoardCheckDto& check);
    void UpdateBoardHeader(const SageStatementBoardCheckDto& check);
    void UpdateSaveBar(const SageStatementBoardCheckDto& check);
    void ShowPublishResult(const SageStatementPublishedResult& published);
    void NotifyStatus(const CString& strStatus);

private:
    SageStatementLoader m_loader;
    SageStatementBoard m_board;
    SageStatementTargetSource m_targetSource;
    SageStatementResultSource m_resultSource;
    std::vector<SageCustomerRuleDto> m_arrCustomers;
    SageStatementCustomerDto m_customer;
    int m_nMissingValueCount;
    CString m_strCompany;
    CString m_strProfessor;
    CString m_strToday;
    CString m_strFolder;
    std::vector<SageStatementFileResultDto> m_arrResultFiles;
    std::vector<int> m_arrResultLineCounts;
    SageStatementViewState m_nState;
    BOOL m_bActivated;
    BOOL m_bKeepResultOnLoad;
    BOOL m_bLoadingTargets;
    CRect m_rectLayout;
    CRect m_rectTargetCard;
    CRect m_rectBoardCard;
    int m_nBottomBarTop;
    int m_nTargetColumnsWidth;
    int m_nResultColumnsWidth;

    CSageLabel m_wndTargetTitle;
    CSageBadge m_wndRuleBadge;
    CSageLabel m_wndCompanyLabel;
    CSageComboBox m_wndCompany;
    CSageLabel m_wndProfessorLabel;
    CSageComboBox m_wndProfessor;
    CSageLabel m_wndTargetCaption;
    CSageGridCtrl m_wndTargetGrid;
    CSageEmptyState m_wndTargetState;
    CSageSummaryBar m_wndTargetSummary;
    CSageInlineError m_wndTargetNote;

    CSageLabel m_wndBoardTitle;
    CSageLabel m_wndBoardCaption;
    CSageButton m_wndAddSheetBtn;
    CSageRuleCheckBar m_wndRuleBar;
    SageStatementBoardPanel m_wndBoard;
    CSageEmptyState m_wndBoardState;
    CSageStatusCard m_wndStatusCard;
    CSageSummaryBar m_wndResultSummary;
    CSageGridCtrl m_wndResultGrid;
    CSageLabel m_wndResultNote;
    CSageLabel m_wndFolderLabel;
    CSageEdit m_wndFolder;
    CSageButton m_wndFolderBtn;
    CSageLabel m_wndSaveCaption;
    CSageInlineError m_wndSaveError;
    CSageButton m_wndSaveBtn;
};
