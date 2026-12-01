#pragma once

#include "pch.h"
#include "app/core/delivery/SageDeliveryDto.h"
#include "app/ui/drawing/SageGridCtrl.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageSummaryBar.h"

class SageDeliveryBlockPanel : public CWnd, public ISageGridDataSource
{
public:
    SageDeliveryBlockPanel(const CString& strCompany, SageDeliveryBlockDto* pBlock, const CString& strDefaultDate);

private:
    SageDeliveryBlockPanel(const SageDeliveryBlockPanel& rhs);
    SageDeliveryBlockPanel& operator=(const SageDeliveryBlockPanel& rhs);

public:
    BOOL Create(CWnd* pParent, UINT nId);
    int  CalcHeight() const;
    void Layout(const CRect& rectPanel);
    virtual BOOL FindCell(int nRow, int nColumn, SageGridCell& cell) const;

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnDateChanged();
    DECLARE_MESSAGE_MAP()

private:
    void CreateControls();
    void ApplyColumns(int nTableWidth);
    void UpdateTotals();
    void UpdateDateState();
    int  MeasureText(const CString& strText, SageFontRole nRole);

private:
    CString m_strCompany;
    SageDeliveryBlockDto* m_pBlock;
    CString m_strDefaultDate;
    BOOL m_bDateValid;
    int m_nColumnsWidth;
    CRect m_rectDateBox;

    CSageLabel m_wndTitle;
    CSageLabel m_wndCount;
    CSageLabel m_wndChanged;
    CSageLabel m_wndDateLabel;
    CEdit m_wndDate;
    CSageGridCtrl m_wndGrid;
    CSageSummaryBar m_wndTotal;
};
