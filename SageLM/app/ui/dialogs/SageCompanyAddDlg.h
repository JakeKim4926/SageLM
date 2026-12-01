#pragma once

#include "app/ui/dialogs/SageFramelessDialog.h"
#include "app/core/customer/SageCustomerDto.h"
#include "app/ui/drawing/SageButton.h"
#include "app/ui/drawing/SageEdit.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageInlineError.h"
#include <vector>

class SageCompanyAddDlg : public SageFramelessDialog
{
    DECLARE_MESSAGE_MAP()

public:
    SageCompanyAddDlg(const std::vector<SageCompanyNameDto>& arrCompanies, CWnd* pParent);

    virtual INT_PTR DoModal();
    const SageCompanyNameDto& GetCompany() const;

protected:
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnFieldChanged();

private:
    void CreateControls();
    int  LayoutControls();
    int  LayoutField(CSageLabel& wndLabel, CSageEdit& wndEdit, int nTop);
    CSageEdit* FindFieldEdit(SageCompanyNameField nField);

private:
    const std::vector<SageCompanyNameDto>& m_arrCompanies;
    SageCompanyNameDto m_company;
    CBrush m_brushBackground;
    CSageLabel m_wndLedgerLabel;
    CSageEdit m_wndLedger;
    CSageLabel m_wndLedgerHint;
    CSageLabel m_wndFormalLabel;
    CSageEdit m_wndFormal;
    CSageLabel m_wndShortLabel;
    CSageEdit m_wndShort;
    CSageInlineError m_wndError;
    CSageButton m_wndCancelBtn;
    CSageButton m_wndAddBtn;
};
