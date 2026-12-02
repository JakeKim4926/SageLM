#pragma once

#include "pch.h"
#include "app/core/delivery/SageDeliveryDto.h"
#include "app/ui/delivery/SageDeliveryLoader.h"
#include "app/ui/panels/SageDeliveryPreviewPanel.h"
#include "app/ui/drawing/SageGridCtrl.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageButton.h"
#include "app/ui/drawing/SageSummaryBar.h"
#include "app/ui/drawing/SageInlineError.h"
#include "app/ui/drawing/SageEmptyState.h"
#include "app/ui/drawing/SageStatusCard.h"

enum SageDeliveryViewState
{
    SAGE_DELIVERY_VIEW_EMPTY,
    SAGE_DELIVERY_VIEW_LOADING,
    SAGE_DELIVERY_VIEW_ERROR,
    SAGE_DELIVERY_VIEW_READY,
    SAGE_DELIVERY_VIEW_ISSUING,
    SAGE_DELIVERY_VIEW_DONE
};

class SageDeliveryCompanySource : public ISageGridDataSource
{
public:
    SageDeliveryCompanySource();
    void SetFiles(const std::vector<SageDeliveryFileDto>* pFiles);
    virtual BOOL FindCell(int nRow, int nColumn, SageGridCell& cell) const;

private:
    const std::vector<SageDeliveryFileDto>* m_pFiles;
};

class SageDeliveryResultSource : public ISageGridDataSource
{
public:
    SageDeliveryResultSource();
    void SetResults(const std::vector<SageDeliveryFileResultDto>* pResults);
    virtual BOOL FindCell(int nRow, int nColumn, SageGridCell& cell) const;

private:
    const std::vector<SageDeliveryFileResultDto>* m_pResults;
};

class SageDeliveryPanel : public CWnd
{
public:
    SageDeliveryPanel();

public:
    BOOL Create(CWnd* pParent, UINT nId);
    void Layout(const CRect& rectPanel);
    void StartWithItems(const std::vector<__int64>& arrOrderItemIds);
    BOOL IsBusy() const;

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnDestroy();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg LRESULT OnPrepared(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnIssued(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnGridSelectionChanged(WPARAM wParam, LPARAM lParam);
    afx_msg void OnChooseFolder();
    afx_msg void OnCreateFiles();
    afx_msg void OnGoLedger();
    afx_msg void OnOpenFolder();
    DECLARE_MESSAGE_MAP()

private:
    void CreateCompanyControls();
    void CreatePreviewControls();
    void ConfigureCompanyGrid();
    void ConfigureResultGrid();
    void LayoutCompanyCard(const CRect& rectCard);
    void LayoutPreviewCard(const CRect& rectCard);
    void LayoutStateArea(CSageEmptyState& wndState, const CRect& rectArea);
    int  MeasureText(const CString& strText, SageFontRole nRole);

    void SetViewState(SageDeliveryViewState nState);
    void ShowSelectedCompany();
    void UpdateSummary();
    void UpdateNotice();
    void UpdateCreateButton();
    void UpdatePreviewHeader();
    void ShowIssueResult(const SageDeliveryIssueResult& issued);
    BOOL ValidateBeforeIssue();
    BOOL ConfirmPrices();
    int  FindSelectedCompany() const;
    CString BuildToday() const;
    void NotifyStatus(const CString& strStatus);

private:
    SageDeliveryLoader m_loader;
    SageDeliveryViewState m_nState;
    SageDeliveryPreparedDto m_prepared;
    std::vector<SageDeliveryFileResultDto> m_arrResults;
    SageDeliveryCompanySource m_companySource;
    SageDeliveryResultSource m_resultSource;
    CString m_strToday;
    CString m_strFolder;
    int m_nPreviewCompany;

    CRect m_rectLayout;
    CRect m_rectCompanyCard;
    CRect m_rectPreviewCard;
    CRect m_rectFolderBox;

    CSageLabel m_wndCompanyTitle;
    CSageLabel m_wndCompanyCaption;
    CSageGridCtrl m_wndCompanyGrid;
    CSageEmptyState m_wndCompanyState;
    CSageSummaryBar m_wndSummary;
    CSageLabel m_wndFolderLabel;
    CEdit m_wndFolder;
    CSageButton m_wndFolderBtn;
    CSageInlineError m_wndInlineError;
    CSageButton m_wndCreateBtn;

    CSageLabel m_wndPreviewTitle;
    CSageLabel m_wndPreviewCaption;
    CSageInlineError m_wndNotice;
    SageDeliveryPreviewPanel m_wndPreview;
    CSageEmptyState m_wndPreviewState;
    CSageStatusCard m_wndResultCard;
    CSageGridCtrl m_wndResultGrid;
};
