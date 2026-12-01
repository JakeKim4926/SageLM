#pragma once

#include "app/ui/dialogs/SageFramelessDialog.h"
#include "app/core/ledger/SageLedgerTypes.h"
#include "app/ui/drawing/SageButton.h"
#include "app/ui/drawing/SageComboBox.h"
#include "app/ui/drawing/SageEdit.h"
#include "app/ui/drawing/SageInlineError.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageOptionCheck.h"

enum SageRowSection
{
    SAGE_ROW_SECTION_SALE,
    SAGE_ROW_SECTION_PREPAID,
    SAGE_ROW_SECTION_PURCHASE,
    SAGE_ROW_SECTION_COUNT
};

enum SageRowFieldKind
{
    SAGE_ROW_FIELD_NONE,
    SAGE_ROW_FIELD_EDIT,
    SAGE_ROW_FIELD_MULTILINE,
    SAGE_ROW_FIELD_READONLY,
    SAGE_ROW_FIELD_COMBO
};

class SageLedgerRowDlg : public SageFramelessDialog
{
    DECLARE_MESSAGE_MAP()

public:
    SageLedgerRowDlg(const SageLedgerRecord& record, const SageLedgerEditOptions& options, CWnd* pParent);
    virtual ~SageLedgerRowDlg();

private:
    SageLedgerRowDlg(const SageLedgerRowDlg& rhs);
    SageLedgerRowDlg& operator=(const SageLedgerRowDlg& rhs);

public:
    virtual INT_PTR DoModal();
    const SageLedgerRecord& GetRecord() const;

protected:
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    afx_msg void OnFieldChanged(UINT nId);
    afx_msg void OnComboChanged(UINT nId);
    afx_msg void OnDeleteClicked();
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);

private:
    CString BuildTitle() const;
    BOOL IsNewRecord() const;
    void CreateControls();
    void CreateField(int nColumn);
    CSageLabel* AddLabel(const CString& strText, SageFontRole nFont, SageTextRole nTextRole);
    void FillCombo(CSageComboBox& wndCombo, const std::vector<CString>& arrItems, const CString& strText);
    void FillProfessors();
    void LoadFieldTexts();
    int  LayoutControls();
    int  LayoutSection(int nSection, int nLeft, int nTop);
    int  LayoutRow(int nRowIndex, int nLeft, int nTop);
    BOOL HasRawOnlyField(int nRowIndex) const;
    CString GetFieldText(int nColumn) const;
    void CollectInputs(std::vector<CString>& arrInputs) const;
    void RefreshCalculatedFields();
    void ShowFieldError(int nColumn, const CString& strError);

private:
    SageLedgerRecord m_record;
    SageLedgerEditOptions m_options;
    CBrush m_brushBackground;
    std::vector<CSageLabel*> m_arrLabels;
    std::vector<CSageLabel*> m_arrRowLabels;
    std::vector<CSageLabel*> m_arrRowNotes;
    CSageEdit m_arrEdits[SAGE_LEDGER_VIEW_COL_COUNT];
    CSageComboBox m_arrCombos[SAGE_LEDGER_VIEW_COL_COUNT];
    CSageComboBox m_wndStatus;
    CSageOptionCheck m_wndReceived;
    CSageInlineError m_wndError;
    CSageButton m_wndDeleteBtn;
    CSageButton m_wndCancelBtn;
    CSageButton m_wndSaveBtn;
    CSageLabel* m_arrSectionTitles[SAGE_ROW_SECTION_COUNT];
    CSageLabel* m_arrSectionHints[SAGE_ROW_SECTION_COUNT];
};
