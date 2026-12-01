#pragma once

#include "pch.h"
#include "app/core/customer/SageCustomerDto.h"
#include "app/ui/drawing/SageGridCtrl.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageBadge.h"
#include "app/ui/drawing/SageButton.h"
#include "app/ui/drawing/SageEdit.h"
#include "app/ui/drawing/SageSearchBox.h"

enum SageCompanyNamesColumn
{
    SAGE_COMPANY_COL_LEDGER,
    SAGE_COMPANY_COL_FORMAL,
    SAGE_COMPANY_COL_SHORT,
    SAGE_COMPANY_COL_PROFESSORS,
    SAGE_COMPANY_COL_STATUS,
    SAGE_COMPANY_COL_COUNT
};

class SageCompanyNamesPanel : public CWnd, public ISageGridDataSource
{
public:
    SageCompanyNamesPanel();

public:
    BOOL Create(CWnd* pParent, UINT nId);
    void Layout(const CRect& rectPanel);
    void SetCompanies(const std::vector<SageCompanyNameDto>& arrCompanies);
    const std::vector<SageCompanyNameDto>& GetCompanies() const;
    void CollectChanged(std::vector<SageCompanyNameDto>& arrChanged);
    BOOL IsDirty() const;
    void Revert();
    void AcceptChanges();
    void AddCompany(const SageCompanyNameDto& company);
    void SetBusy(BOOL bBusy);
    virtual BOOL FindCell(int nRow, int nColumn, SageGridCell& cell) const;

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg LRESULT OnGridCellClicked(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnGridVisibleRowsChanged(WPARAM wParam, LPARAM lParam);
    afx_msg void OnSearch();
    afx_msg void OnAdd();
    afx_msg void OnRevert();
    afx_msg void OnSave();
    afx_msg void OnCellEditKillFocus();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    DECLARE_MESSAGE_MAP()

private:
    void CreateControls();
    void ApplyColumns();
    void ApplyFilter();
    void UpdateHeader();
    void UpdateFooter();
    int  CountChangedCells() const;
    int  MeasureText(const CString& strText, SageFontRole nFont);
    BOOL IsEditableColumn(int nColumn) const;
    CString& GetFieldText(SageCompanyNameDto& company, int nColumn);
    void BeginEdit(int nRow, int nColumn);
    void CommitEdit();
    void CancelEdit();
    void MoveEdit();

private:
    std::vector<SageCompanyNameDto> m_arrCompanies;
    std::vector<SageCompanyNameDto> m_arrOriginal;
    std::vector<int> m_arrRows;
    CString m_strKeyword;
    BOOL m_bBusy;
    int m_nEditRow;
    int m_nEditColumn;
    CRect m_rectHeaderLine;
    CRect m_rectFooterLine;
    CSageLabel m_wndTitle;
    CSageBadge m_wndMissingBadge;
    CSageSearchBox m_wndSearch;
    CSageButton m_wndAddBtn;
    CSageGridCtrl m_wndGrid;
    CSageEdit m_wndCellEdit;
    CSageLabel m_wndChanged;
    CSageButton m_wndRevertBtn;
    CSageButton m_wndSaveBtn;
};
