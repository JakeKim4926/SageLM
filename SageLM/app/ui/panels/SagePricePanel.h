#pragma once

#include "pch.h"
#include "app/core/price/SagePriceDto.h"
#include "app/ui/price/SagePriceLoader.h"
#include "app/ui/panels/SagePriceDetailPanel.h"
#include "app/ui/drawing/SageGridCtrl.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageSearchBox.h"
#include "app/ui/drawing/SageFilterPillBar.h"
#include "app/ui/drawing/SageSummaryBar.h"
#include "app/ui/drawing/SageSelectionBar.h"
#include "app/ui/drawing/SageEmptyState.h"

enum SagePriceGridColumn
{
    SAGE_PRICE_COL_CHECK,
    SAGE_PRICE_COL_NAME,
    SAGE_PRICE_COL_SALE,
    SAGE_PRICE_COL_COST,
    SAGE_PRICE_COL_STOCK,
    SAGE_PRICE_COL_LEAD_TIME,
    SAGE_PRICE_COL_EXPECTED_DATE,
    SAGE_PRICE_COL_COUNT
};

class SagePricePanel : public CWnd, public ISageGridDataSource
{
public:
    SagePricePanel();

public:
    BOOL Create(CWnd* pParent, UINT nId);
    void Layout(const CRect& rectPanel);
    void Activate();
    BOOL IsBusy() const;
    virtual BOOL FindCell(int nRow, int nColumn, SageGridCell& cell) const;

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnDestroy();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg LRESULT OnLoaded(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnGridSortRequested(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnGridSelectionChanged(WPARAM wParam, LPARAM lParam);
    afx_msg void OnSearch();
    afx_msg void OnStockPill();
    afx_msg void OnSelectAll();
    afx_msg void OnClearSelection();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    DECLARE_MESSAGE_MAP()

private:
    void CreateControls();
    void ConfigureGrid();
    void LayoutTopRow(const CRect& rectRow);
    int  MeasureText(const CString& strText, SageFontRole nFont);
    void ApplyView(__int64 nKeepId);
    void UpdateSummary();
    void UpdateSelectionBar();
    void UpdateDetail();
    void UpdateEmptyState();
    __int64 FindSelectedId() const;
    const SagePriceItemDto* FindItem(int nRow) const;
    void NotifyStatus(const CString& strStatus);

private:
    SagePriceLoader m_loader;
    std::vector<SagePriceItemDto> m_arrItems;
    std::vector<CString> m_arrSearchNames;
    std::vector<int> m_arrRows;
    SagePriceFilter m_filter;
    SagePriceSort m_sort;
    BOOL m_bLoaded;
    CString m_strLoadError;

    CRect m_rectTableCard;
    CSageSearchBox m_wndSearch;
    CSageLabel m_wndStockLabel;
    CSageFilterPillBar m_wndStockPills;
    CSageSummaryBar m_wndSummary;
    CSageSelectionBar m_wndSelection;
    CSageGridCtrl m_wndGrid;
    CSageEmptyState m_wndEmpty;
    SagePriceDetailPanel m_wndDetail;
};
