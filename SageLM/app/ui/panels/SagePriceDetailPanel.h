#pragma once

#include "pch.h"
#include "app/core/price/SagePriceDto.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageEdit.h"
#include "app/ui/drawing/SageEmptyState.h"
#include "app/ui/drawing/SageFilterPillBar.h"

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
    void ShowNothing();

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    DECLARE_MESSAGE_MAP()

private:
    void CreateFieldControls();
    void LayoutFields(const CRect& rectBody);
    int  MeasureText(const CString& strText, SageFontRole nFont);
    void ShowFields(BOOL bShow);

private:
    CRect m_rectHeaderLine;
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
    CSageEmptyState m_wndEmpty;
};
