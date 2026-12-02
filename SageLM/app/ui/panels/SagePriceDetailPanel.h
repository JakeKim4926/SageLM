#pragma once

#include "pch.h"
#include "app/core/price/SagePriceItemEditor.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageEdit.h"
#include "app/ui/drawing/SageButton.h"
#include "app/ui/drawing/SageEmptyState.h"
#include "app/ui/drawing/SageFilterPillBar.h"
#include "app/ui/drawing/SageInlineError.h"

enum SagePriceDetailField
{
    SAGE_PRICE_FIELD_NAME,
    SAGE_PRICE_FIELD_SALE,
    SAGE_PRICE_FIELD_COST,
    SAGE_PRICE_FIELD_STOCK,
    SAGE_PRICE_FIELD_LEAD_TIME,
    SAGE_PRICE_FIELD_EXPECTED_DATE,
    SAGE_PRICE_FIELD_COUNT
};

class SagePriceDetailPanel : public CWnd
{
public:
    SagePriceDetailPanel();

public:
    BOOL Create(CWnd* pParent, UINT nId);
    void Layout(const CRect& rectPanel);
    void ShowItem(const SagePriceItemDto& item, int nRowNumber);
    void ShowNew();
    void ShowNothing();
    BOOL IsEditing() const;
    BOOL IsDirty() const;
    __int64 GetEditingId() const;
    SagePriceInputDto ReadInput() const;
    void ShowIssues(const std::vector<SagePriceIssueDto>& arrIssues);
    void ShowError(const CString& strError);
    void SetBusy(BOOL bBusy);
    void FocusName();

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnFieldChanged();
    afx_msg void OnStockPill();
    afx_msg void OnRevert();
    afx_msg void OnSave();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    DECLARE_MESSAGE_MAP()

private:
    void CreateFieldControls();
    void CreateFooterControls();
    void LayoutFields(const CRect& rectBody);
    void LayoutFooter(const CRect& rectFooter);
    int  MeasureText(const CString& strText, SageFontRole nFont);
    void ShowFields(BOOL bShow);
    void ApplyInput(const SagePriceInputDto& input);
    void ClearIssues();
    void UpdateEditState();
    CSageEdit* FindFieldEdit(SagePriceInputField nField);

private:
    BOOL m_bEditing;
    BOOL m_bApplying;
    BOOL m_bBusy;
    __int64 m_nEditingId;
    int m_nRowNumber;
    SagePriceInputDto m_original;
    CRect m_rectHeaderLine;
    CRect m_rectFooterLine;
    CSageLabel m_wndTitle;
    CSageLabel m_wndCaption;
    CSageLabel m_wndLabels[SAGE_PRICE_FIELD_COUNT];
    CSageEdit m_wndName;
    CSageEdit m_wndSale;
    CSageEdit m_wndCost;
    CSageLabel m_wndSaleUnit;
    CSageLabel m_wndCostUnit;
    CSageFilterPillBar m_wndStockPills;
    CSageEdit m_wndLeadTime;
    CSageEdit m_wndExpectedDate;
    CSageInlineError m_wndErrors[SAGE_PRICE_DETAIL_ERROR_LINES];
    CSageButton m_wndRevertBtn;
    CSageButton m_wndSaveBtn;
    CSageEmptyState m_wndEmpty;
};
