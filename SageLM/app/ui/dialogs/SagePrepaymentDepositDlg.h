#pragma once

#include "app/ui/dialogs/SageFramelessDialog.h"
#include "app/core/prepayment/SagePrepaymentEditor.h"
#include "app/ui/drawing/SageButton.h"
#include "app/ui/drawing/SageComboBox.h"
#include "app/ui/drawing/SageEdit.h"
#include "app/ui/drawing/SageInlineError.h"
#include "app/ui/drawing/SageLabel.h"
#include <vector>

class SagePrepaymentDepositDlg : public SageFramelessDialog
{
    DECLARE_MESSAGE_MAP()

public:
    SagePrepaymentDepositDlg(const SagePrepaymentDepositInputDto& input, __int64 nId,
                             const std::vector<SagePrepaymentBalanceDto>& arrBalances, CWnd* pParent);

    virtual INT_PTR DoModal();
    const SagePrepaymentDepositSaveDto& GetDeposit() const;

protected:
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnFieldChanged();
    afx_msg void OnSupplyChanged();
    afx_msg void OnTotalChanged();
    afx_msg void OnCompanyChanged();

private:
    LPCWSTR GetTitle() const;
    void CreateControls();
    void CreateLabel(CSageLabel& wndLabel, LPCWSTR pszText);
    void CreateEdit(CSageEdit& wndEdit, UINT nId, BOOL bRightAlign);
    void CreateCombo(CSageComboBox& wndCombo, UINT nId);
    void LoadInput();
    void FillCombo(CSageComboBox& wndCombo, const std::vector<CString>& arrItems, const CString& strText);
    void FillProfessors(const CString& strProfessor);
    CString GetComboText(CSageComboBox& wndCombo) const;
    int  LayoutControls();
    int  LayoutRow(CSageLabel& wndLabel, CWnd& wndField, int nTop);
    void ClearErrors();
    void ShowFieldError(SagePrepaymentInputField nField, const CString& strError);
    BOOL IsAutoTotal(const SagePrepaymentDepositInputDto& input) const;

private:
    SagePrepaymentDepositInputDto m_input;
    SagePrepaymentDepositSaveDto m_deposit;
    const std::vector<SagePrepaymentBalanceDto>& m_arrBalances;
    BOOL m_bAutoTotal;
    BOOL m_bSettingTotal;
    CBrush m_brushBackground;
    CSageLabel m_wndCompanyLabel;
    CSageComboBox m_wndCompany;
    CSageLabel m_wndProfessorLabel;
    CSageComboBox m_wndProfessor;
    CSageLabel m_wndDateLabel;
    CSageEdit m_wndDate;
    CSageLabel m_wndSupplyLabel;
    CSageEdit m_wndSupply;
    CSageLabel m_wndTotalLabel;
    CSageEdit m_wndTotal;
    CSageLabel m_wndTotalHint;
    CSageLabel m_wndMemoLabel;
    CSageEdit m_wndMemo;
    CSageInlineError m_wndError;
    CSageButton m_wndCancelBtn;
    CSageButton m_wndSaveBtn;
};
