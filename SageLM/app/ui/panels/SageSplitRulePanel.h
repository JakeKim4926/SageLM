#pragma once

#include "pch.h"
#include "app/core/customer/SageCustomerDto.h"
#include "app/ui/drawing/SageGridCtrl.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageButton.h"
#include "app/ui/drawing/SageSearchBox.h"
#include "app/ui/drawing/SageFilterPillBar.h"

enum SageSplitRuleColumn
{
    SAGE_SPLIT_COL_COMPANY,
    SAGE_SPLIT_COL_PROFESSOR,
    SAGE_SPLIT_COL_RULE,
    SAGE_SPLIT_COL_LAST_DATE,
    SAGE_SPLIT_COL_NOTE,
    SAGE_SPLIT_COL_COUNT
};

class SageSplitRulePanel : public CWnd, public ISageGridDataSource
{
public:
    SageSplitRulePanel();

public:
    BOOL Create(CWnd* pParent, UINT nId);
    void Layout(const CRect& rectPanel);
    void SetCustomers(const std::vector<SageCustomerRuleDto>& arrCustomers);
    void CollectChanged(std::vector<SageCustomerRuleDto>& arrChanged) const;
    BOOL IsDirty() const;
    void Revert();
    void AcceptChanges();
    void SetBusy(BOOL bBusy);
    virtual BOOL FindCell(int nRow, int nColumn, SageGridCell& cell) const;

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg LRESULT OnGridCellClicked(WPARAM wParam, LPARAM lParam);
    afx_msg void OnSearch();
    afx_msg void OnPill();
    afx_msg void OnRevert();
    afx_msg void OnSave();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    DECLARE_MESSAGE_MAP()

private:
    void CreateControls();
    void ApplyColumns();
    void ApplyFilter();
    void UpdatePills();
    void UpdateFooter();
    int  CountChanged() const;
    BOOL IsChanged(int nIndex) const;
    int  MeasureText(const CString& strText, SageFontRole nFont);

private:
    std::vector<SageCustomerRuleDto> m_arrCustomers;
    std::vector<SageCustomerRuleDto> m_arrOriginal;
    std::vector<int> m_arrRows;
    CString m_strKeyword;
    SageCustomerSplitFilter m_nFilter;
    BOOL m_bBusy;
    CRect m_rectHeaderLine;
    CRect m_rectFilterLine;
    CRect m_rectFooterLine;
    CSageLabel m_wndTitle;
    CSageSearchBox m_wndSearch;
    CSageFilterPillBar m_wndPills;
    CSageLabel m_wndDescription;
    CSageGridCtrl m_wndGrid;
    CSageLabel m_wndChanged;
    CSageButton m_wndRevertBtn;
    CSageButton m_wndSaveBtn;
};
