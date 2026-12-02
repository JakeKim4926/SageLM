#pragma once

#include "app/ui/dialogs/SageFramelessDialog.h"
#include "app/core/delivery/SageDeliveryDto.h"
#include "app/ui/drawing/SageButton.h"
#include "app/ui/drawing/SageGridCtrl.h"
#include "app/ui/drawing/SageLabel.h"

class SageDeliveryPriceDlg : public SageFramelessDialog, public ISageGridDataSource
{
    DECLARE_MESSAGE_MAP()

public:
    SageDeliveryPriceDlg(std::vector<SageDeliveryPriceCheckDto>& arrChecks, CWnd* pParent);

    virtual INT_PTR DoModal();
    virtual BOOL FindCell(int nRow, int nColumn, SageGridCell& cell) const;

protected:
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    afx_msg void OnAllYes();
    afx_msg void OnAllNo();
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);

private:
    void CollectRows();
    void CreateControls();
    void ConfigureGrid();
    int  LayoutControls();
    int  CountNewItems() const;
    CString BuildTitle() const;

private:
    std::vector<SageDeliveryPriceCheckDto>& m_arrChecks;
    std::vector<size_t> m_arrRowIndexes;
    CBrush m_brushBackground;
    CSageLabel m_wndMessage;
    CSageLabel m_wndHint;
    CSageButton m_wndAllYesBtn;
    CSageButton m_wndAllNoBtn;
    CSageGridCtrl m_wndGrid;
    CSageLabel m_wndNewNote;
    CSageButton m_wndCancelBtn;
    CSageButton m_wndApplyBtn;
};
