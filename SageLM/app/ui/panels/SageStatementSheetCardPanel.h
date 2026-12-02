#pragma once

#include "pch.h"
#include "app/core/statement/SageStatementBoardDto.h"
#include "app/ui/drawing/SageGridCtrl.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageEdit.h"
#include "app/ui/drawing/SageBadge.h"
#include "app/ui/drawing/SageAmountBox.h"

class SageStatementSheetCardPanel : public CWnd, public ISageGridDataSource
{
public:
    SageStatementSheetCardPanel(int nSheetIndex, HWND hNotifyWnd);

private:
    SageStatementSheetCardPanel(const SageStatementSheetCardPanel& rhs);
    SageStatementSheetCardPanel& operator=(const SageStatementSheetCardPanel& rhs);

public:
    BOOL Create(CWnd* pParent, UINT nId);
    void ShowSheet(const SageStatementBoardSheetDto& sheet, const SageStatementSheetStateDto& state);
    void SetEditable(BOOL bEditable);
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
    void ApplyBadge();
    void ApplyAmounts();
    int  MeasureText(const CString& strText, SageFontRole nRole);
    BOOL HasViolation() const;

private:
    int m_nSheetIndex;
    HWND m_hNotifyWnd;
    SageStatementBoardSheetDto m_sheet;
    SageStatementSheetStateDto m_state;
    int m_nColumnsWidth;
    BOOL m_bApplyingDate;

    CSageLabel m_wndTitle;
    CSageEdit m_wndDate;
    CSageBadge m_wndBadge;
    CSageLabel m_wndLines;
    CSageGridCtrl m_wndGrid;
    CSageAmountBox m_wndAmount;
};
