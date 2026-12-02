#pragma once

#include "app/ui/dialogs/SageFramelessDialog.h"
#include "app/core/prepayment/SagePrepaymentEditor.h"
#include "app/ui/drawing/SageButton.h"
#include "app/ui/drawing/SageComboBox.h"
#include "app/ui/drawing/SageEdit.h"
#include "app/ui/drawing/SageInlineError.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageSuggestList.h"
#include "app/ui/drawing/SageSummaryBar.h"
#include <vector>

struct SagePrepaymentSettleSources
{
    SagePrepaymentSettleSources(const std::vector<SagePrepaymentOrderCandidateDto>& arrCandidatesIn,
                                const std::vector<CString>& arrSearchKeysIn, const std::vector<CString>& arrUnitsIn)
        : arrCandidates(arrCandidatesIn)
        , arrSearchKeys(arrSearchKeysIn)
        , arrUnits(arrUnitsIn) {
    }

    const std::vector<SagePrepaymentOrderCandidateDto>& arrCandidates;
    const std::vector<CString>& arrSearchKeys;
    const std::vector<CString>& arrUnits;
};

class SagePrepaymentSettleDlg : public SageFramelessDialog, public ISageSuggestDataSource
{
    DECLARE_MESSAGE_MAP()

public:
    SagePrepaymentSettleDlg(const SagePrepaymentSettleInputDto& input, const CString& strStoredDate,
                            const SagePrepaymentSettleSaveDto& target, const SagePrepaymentSettleSources& sources, CWnd* pParent);

    virtual INT_PTR DoModal();
    const SagePrepaymentSettleSaveDto& GetSettle() const;
    virtual BOOL FindSuggestRow(int nIndex, SageSuggestRow& row) const;

protected:
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnFieldChanged();
    afx_msg void OnAmountChanged();
    afx_msg void OnOrderNoChanged();
    afx_msg void OnOrderNoKillFocus();
    afx_msg LRESULT OnSuggestChosen(WPARAM wParam, LPARAM lParam);

private:
    LPCWSTR GetTitle() const;
    void CreateControls();
    void CreateLabel(CSageLabel& wndLabel, LPCWSTR pszText);
    void CreateEdit(CSageEdit& wndEdit, UINT nId, DWORD dwExtraStyle);
    void LoadInput(const SagePrepaymentSettleInputDto& input);
    SagePrepaymentSettleInputDto CollectInput() const;
    CString GetText(const CWnd& wnd) const;
    int  LayoutControls();
    int  LayoutRow(CSageLabel& wndLabel, CWnd& wndField, int nTop, int nHeight);
    void RefreshAmounts();
    void ClearErrors();
    void ShowFieldError(SagePrepaymentInputField nField, const CString& strError);
    void UpdateSuggest();
    void HideSuggest();
    BOOL IsSuggestVisible() const;
    BOOL HandleSuggestKey(UINT nKey);
    void ChooseSuggest(int nIndex);

private:
    SagePrepaymentSettleInputDto m_input;
    CString m_strStoredDate;
    SagePrepaymentSettleSaveDto m_settle;
    SagePrepaymentSettleSources m_sources;
    std::vector<CString> m_arrSuggestTerms;
    std::vector<int> m_arrSuggestMatches;
    BOOL m_bLoadingInput;
    CBrush m_brushBackground;
    CSageLabel m_wndCustomerLabel;
    CSageLabel m_wndCustomer;
    CSageLabel m_wndOrderNoLabel;
    CSageEdit m_wndOrderNo;
    CSageLabel m_wndOrderHint;
    CSageLabel m_wndItemNameLabel;
    CSageEdit m_wndItemName;
    CSageLabel m_wndQuantityLabel;
    CSageEdit m_wndQuantity;
    CSageComboBox m_wndUnit;
    CSageLabel m_wndUnitPriceLabel;
    CSageEdit m_wndUnitPrice;
    CSageSummaryBar m_wndAmounts;
    CSageLabel m_wndDateLabel;
    CSageEdit m_wndDate;
    CSageLabel m_wndMemoLabel;
    CSageEdit m_wndMemo;
    CSageInlineError m_wndError;
    CSageButton m_wndCancelBtn;
    CSageButton m_wndSaveBtn;
    CSageSuggestList m_wndSuggest;
};
