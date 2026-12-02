#pragma once

#include "app/ui/dialogs/SageFramelessDialog.h"
#include "app/core/statement/SageStatementBoard.h"
#include "app/ui/drawing/SageButton.h"
#include "app/ui/drawing/SageEdit.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageBadge.h"
#include "app/ui/drawing/SageGridCtrl.h"
#include "app/ui/drawing/SageInlineError.h"

struct SageStatementSplitRow
{
    SageStatementSplitRow() {
        nSheet = 0;
        bNewSheet = FALSE;
        bHasAfter = FALSE;
        nNowTotal = 0;
        nAfterTotal = 0;
        nBadgeStyle = 0;
    }

    int nSheet;
    BOOL bNewSheet;
    BOOL bHasAfter;
    SageMoney nNowTotal;
    SageMoney nAfterTotal;
    CString strBadge;
    int nBadgeStyle;
};

class SageStatementSplitDlg : public SageFramelessDialog, public ISageGridDataSource
{
    DECLARE_MESSAGE_MAP()

public:
    SageStatementSplitDlg(const SageStatementBoard& board, int nSheetIndex, int nLineIndex, CWnd* pParent);

    virtual INT_PTR DoModal();
    virtual BOOL FindCell(int nRow, int nColumn, SageGridCell& cell) const;
    int GetQuantity() const;
    int GetTargetSheet() const;

protected:
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnQuantityChanged();
    afx_msg LRESULT OnGridCellClicked(WPARAM wParam, LPARAM lParam);

private:
    void CreateControls();
    int  LayoutControls();
    void ConfigureGrid(int nWidth);
    BOOL ReadQuantity(int& nQuantity) const;
    void UpdatePreview();
    void ApplyBadge(const SageStatementSheetStateDto& state, BOOL bNewSheet, CString& strBadge, int& nStyle) const;
    int  GetMaxQuantity() const;

private:
    const SageStatementBoard& m_board;
    int m_nSheetIndex;
    int m_nLineIndex;
    int m_nQuantity;
    int m_nTargetSheet;
    std::vector<SageStatementSplitRow> m_arrRows;
    CBrush m_brushBackground;

    CSageLabel m_wndName;
    CSageLabel m_wndDetail;
    CSageLabel m_wndQuantityLabel;
    CSageEdit m_wndQuantity;
    CSageLabel m_wndUnit;
    CSageLabel m_wndLeft;
    CSageLabel m_wndTargetLabel;
    CSageLabel m_wndSource;
    CSageBadge m_wndSourceBadge;
    CSageGridCtrl m_wndGrid;
    CSageInlineError m_wndStatus;
    CSageButton m_wndCancelBtn;
    CSageButton m_wndSplitBtn;
};
