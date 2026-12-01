#pragma once

#include "pch.h"
#include <set>
#include "app/core/order/SageOrderDto.h"
#include "app/core/ledger/SageLedgerTypes.h"
#include "app/ui/order/SageOrderLoader.h"
#include "app/ui/drawing/SageGridCtrl.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageButton.h"
#include "app/ui/drawing/SageComboBox.h"
#include "app/ui/drawing/SageEdit.h"
#include "app/ui/drawing/SageEmptyState.h"
#include "app/ui/drawing/SageFilterPillBar.h"
#include "app/ui/drawing/SageInlineError.h"
#include "app/ui/drawing/SageSummaryBar.h"
#include "app/ui/drawing/SageSuggestList.h"

enum SageOrderGridColumn
{
    SAGE_ORDER_COL_NUMBER,
    SAGE_ORDER_COL_ITEM_NAME,
    SAGE_ORDER_COL_QUANTITY,
    SAGE_ORDER_COL_UNIT,
    SAGE_ORDER_COL_UNIT_PRICE,
    SAGE_ORDER_COL_UNIT_COST,
    SAGE_ORDER_COL_SUPPLY,
    SAGE_ORDER_COL_ORDER_NO,
    SAGE_ORDER_COL_DELETE,
    SAGE_ORDER_COL_COUNT
};

class SageOrderPanel : public CWnd, public ISageGridDataSource, public ISageSuggestDataSource
{
public:
    SageOrderPanel();

public:
    BOOL Create(CWnd* pParent, UINT nId);
    void Layout(const CRect& rectPanel);
    void Activate();
    BOOL IsBusy() const;
    BOOL RequestLeave(DWORD_PTR nTarget, BOOL bClosing);
    virtual BOOL FindCell(int nRow, int nColumn, SageGridCell& cell) const;
    virtual BOOL FindSuggestRow(int nIndex, SageSuggestRow& row) const;

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnDestroy();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg LRESULT OnPrepared(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnSaved(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnGridCellClicked(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnGridVisibleRowsChanged(WPARAM wParam, LPARAM lParam);
    afx_msg void OnCompanyChanged();
    afx_msg void OnDateChanged();
    afx_msg void OnPrefixChanged();
    afx_msg void OnCellEditChanged();
    afx_msg LRESULT OnSuggestChosen(WPARAM wParam, LPARAM lParam);
    afx_msg void OnAddLine();
    afx_msg void OnReset();
    afx_msg void OnSave();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    DECLARE_MESSAGE_MAP()

private:
    void CreateInfoControls();
    void CreateItemControls();
    void ConfigureGrid();
    CSageLabel& AddLabel(CSageLabel& wndLabel, LPCWSTR pszText, SageFontRole nFont, SageTextRole nTextRole);
    void LayoutInfoCard(const CRect& rectCard);
    void LayoutItemCard(const CRect& rectCard);
    int  MeasureText(const CString& strText, SageFontRole nFont);
    int  LayoutLabeled(CSageLabel& wndLabel, CWnd& wndField, int nX, int nTop, int nWidth);

    void ResetForm(BOOL bKeepCustomer);
    void FillProfessors();
    void RequestSerial(BOOL bWithOptions);
    void ApplyPrefix(const CString& strPrefix);
    void RefreshLines();
    void UpdateFooter();
    void ShowIssues(const std::vector<SageOrderIssueDto>& arrIssues);
    SageOrderHeaderDto ReadHeader() const;
    CString GetControlText(const CWnd& wnd) const;
    void NotifyStatus(const CString& strStatus);
    BOOL StartSave();
    void FinishLeave();

    BOOL IsEditableColumn(int nColumn) const;
    int  FindNextEditableColumn(int nColumn, BOOL bForward) const;
    CString GetLineText(const SageOrderLineDto& line, int nColumn) const;
    void SetLineText(SageOrderLineDto& line, int nColumn, const CString& strText);
    void BeginEdit(int nRow, int nColumn);
    void CommitEdit();
    void CancelEdit();
    void MoveEdit(BOOL bForward, BOOL bEnterKey);
    void AddLineAndEdit();
    void DeleteLine(int nRow);
    void UpdateSuggest();
    void PlaceSuggest();
    void HideSuggest();
    BOOL IsSuggestVisible() const;
    BOOL HandleSuggestKey(UINT nKey);
    void ChooseSuggest(int nIndex);
    void SetCellEditText(const CString& strText);

private:
    SageOrderLoader m_loader;
    std::vector<SageOrderLineDto> m_arrLines;
    SageLedgerEditOptions m_options;
    CString m_strDateCode;
    std::set<CString> m_setUsedSerials;
    std::vector<SageOrderPriceItemDto> m_arrPriceItems;
    std::vector<CString> m_arrPriceSearchNames;
    std::vector<CString> m_arrSuggestTerms;
    std::vector<int> m_arrSuggestMatches;
    BOOL m_bSettingCellText;
    BOOL m_bLeavePending;
    BOOL m_bLeaveClosing;
    DWORD_PTR m_nLeaveTarget;
    BOOL m_bActivated;
    BOOL m_bSaving;
    BOOL m_bPrefixEdited;
    BOOL m_bSettingPrefix;
    int m_nEditRow;
    int m_nEditColumn;

    CRect m_rectLayout;
    CRect m_rectInfoCard;
    CRect m_rectItemCard;
    CRect m_rectFooter;

    CSageLabel m_wndInfoTitle;
    CSageLabel m_wndCompanyLabel;
    CSageComboBox m_wndCompany;
    CSageLabel m_wndProfessorLabel;
    CSageComboBox m_wndProfessor;
    CSageLabel m_wndDateLabel;
    CSageEdit m_wndDate;
    CSageLabel m_wndPrefixLabel;
    CSageEdit m_wndPrefix;
    CSageLabel m_wndPrefixHint;
    CSageLabel m_wndMemoLabel;
    CSageEdit m_wndMemo;

    CSageLabel m_wndItemsTitle;
    CSageLabel m_wndItemsHint;
    CSageButton m_wndAddLineBtn;
    CSageGridCtrl m_wndGrid;
    CSageEdit m_wndCellEdit;
    CSageSuggestList m_wndSuggest;
    CSageEmptyState m_wndEmpty;
    CSageSummaryBar m_wndSummary;
    CSageInlineError m_wndError;
    CSageLabel m_wndStatusLabel;
    CSageFilterPillBar m_wndStatusPills;
    CSageButton m_wndResetBtn;
    CSageButton m_wndSaveBtn;
};
