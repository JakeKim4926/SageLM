#include "pch.h"
#include "app/ui/dialogs/SageLedgerRowDlg.h"
#include "app/core/ledger/SageLedgerColumns.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "app/core/ledger/SageLedgerRowEditor.h"
#include "app/core/ledger/SageLedgerDefine.h"
#include "app/core/import/SageImportDefine.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"

namespace {

constexpr int SAGE_ROW_MAX_COLUMNS = 3;
constexpr int SAGE_ROW_STATUS_ROW = -1;
constexpr int SAGE_ROW_STATUS_QUOTE_INDEX = 0;
constexpr int SAGE_ROW_STATUS_CONFIRMED_INDEX = 1;

struct SageRowDef
{
    int nSection;
    LPCWSTR pszLabel;
    int nColumnCount;
    int arrColumns[SAGE_ROW_MAX_COLUMNS];
};

const SageRowDef g_rows[] = {
    { SAGE_ROW_SECTION_SALE, SAGE_UI_ROW_DLG_LABEL_STATUS, SAGE_ROW_STATUS_ROW, { 0, 0, 0 } },
    { SAGE_ROW_SECTION_SALE, NULL, 1, { SAGE_LEDGER_VIEW_COL_ORDER_DATE, 0, 0 } },
    { SAGE_ROW_SECTION_SALE, NULL, 1, { SAGE_LEDGER_VIEW_COL_COMPANY, 0, 0 } },
    { SAGE_ROW_SECTION_SALE, NULL, 1, { SAGE_LEDGER_VIEW_COL_PROFESSOR, 0, 0 } },
    { SAGE_ROW_SECTION_SALE, NULL, 1, { SAGE_LEDGER_VIEW_COL_ORDER_NO, 0, 0 } },
    { SAGE_ROW_SECTION_SALE, NULL, 1, { SAGE_LEDGER_VIEW_COL_ITEM_NAME, 0, 0 } },
    { SAGE_ROW_SECTION_SALE, SAGE_UI_ROW_DLG_LABEL_QUANTITY_UNIT, 2, { SAGE_LEDGER_VIEW_COL_QUANTITY, SAGE_LEDGER_VIEW_COL_UNIT, 0 } },
    { SAGE_ROW_SECTION_SALE, NULL, 1, { SAGE_LEDGER_VIEW_COL_UNIT_PRICE, 0, 0 } },
    { SAGE_ROW_SECTION_SALE, NULL, 1, { SAGE_LEDGER_VIEW_COL_SUPPLY, 0, 0 } },
    { SAGE_ROW_SECTION_SALE, NULL, 1, { SAGE_LEDGER_VIEW_COL_VAT, 0, 0 } },
    { SAGE_ROW_SECTION_SALE, NULL, 1, { SAGE_LEDGER_VIEW_COL_TOTAL, 0, 0 } },
    { SAGE_ROW_SECTION_PREPAID, SAGE_UI_ROW_DLG_LABEL_PREPAID, 3,
      { SAGE_LEDGER_VIEW_COL_PREPAID_YEAR, SAGE_LEDGER_VIEW_COL_PREPAID_MONTH, SAGE_LEDGER_VIEW_COL_PREPAID_DAY } },
    { SAGE_ROW_SECTION_PREPAID, SAGE_UI_ROW_DLG_LABEL_INVOICE, 3,
      { SAGE_LEDGER_VIEW_COL_INVOICE_YEAR, SAGE_LEDGER_VIEW_COL_INVOICE_MONTH, SAGE_LEDGER_VIEW_COL_INVOICE_DAY } },
    { SAGE_ROW_SECTION_PREPAID, NULL, 1, { SAGE_LEDGER_VIEW_COL_INVOICE_ISSUER, 0, 0 } },
    { SAGE_ROW_SECTION_PREPAID, NULL, 1, { SAGE_LEDGER_VIEW_COL_PREPAY_SETTLEMENT, 0, 0 } },
    { SAGE_ROW_SECTION_PREPAID, NULL, 1, { SAGE_LEDGER_VIEW_COL_COLLECTION, 0, 0 } },
    { SAGE_ROW_SECTION_PREPAID, NULL, 1, { SAGE_LEDGER_VIEW_COL_COLLECTION_DATE, 0, 0 } },
    { SAGE_ROW_SECTION_PREPAID, NULL, 1, { SAGE_LEDGER_VIEW_COL_PAYMENT_METHOD, 0, 0 } },
    { SAGE_ROW_SECTION_PURCHASE, NULL, 1, { SAGE_LEDGER_VIEW_COL_PURCHASE_QUANTITY, 0, 0 } },
    { SAGE_ROW_SECTION_PURCHASE, NULL, 1, { SAGE_LEDGER_VIEW_COL_UNIT_COST, 0, 0 } },
    { SAGE_ROW_SECTION_PURCHASE, NULL, 1, { SAGE_LEDGER_VIEW_COL_COST_AMOUNT, 0, 0 } },
    { SAGE_ROW_SECTION_PURCHASE, NULL, 1, { SAGE_LEDGER_VIEW_COL_PROFIT_RATE, 0, 0 } },
    { SAGE_ROW_SECTION_PURCHASE, NULL, 1, { SAGE_LEDGER_VIEW_COL_CATEGORY, 0, 0 } },
    { SAGE_ROW_SECTION_PURCHASE, SAGE_UI_ROW_DLG_LABEL_PURCHASE_INVOICE, 1, { SAGE_LEDGER_VIEW_COL_PURCHASE_INVOICE_DATE, 0, 0 } },
    { SAGE_ROW_SECTION_PURCHASE, NULL, 1, { SAGE_LEDGER_VIEW_COL_SUPPLIER, 0, 0 } },
    { SAGE_ROW_SECTION_PURCHASE, NULL, 1, { SAGE_LEDGER_VIEW_COL_PURCHASE_ORDER_DATE, 0, 0 } },
    { SAGE_ROW_SECTION_PURCHASE, NULL, 1, { SAGE_LEDGER_VIEW_COL_RECEIVING_NOTE, 0, 0 } },
    { SAGE_ROW_SECTION_PURCHASE, NULL, 1, { SAGE_LEDGER_VIEW_COL_MEMO, 0, 0 } }
};

constexpr int SAGE_ROW_COUNT = sizeof(g_rows) / sizeof(g_rows[0]);

const LPCWSTR g_sectionTitles[SAGE_ROW_SECTION_COUNT] = {
    SAGE_UI_ROW_DLG_SECTION_SALE, SAGE_UI_ROW_DLG_SECTION_PREPAID, SAGE_UI_ROW_DLG_SECTION_PURCHASE
};

const LPCWSTR g_sectionHints[SAGE_ROW_SECTION_COUNT] = {
    SAGE_UI_ROW_DLG_SECTION_SALE_HINT, L"", SAGE_UI_ROW_DLG_SECTION_PURCHASE_HINT
};

SageRowFieldKind GetFieldKind(int nColumn) {
    switch (nColumn) {
    case SAGE_LEDGER_VIEW_COL_COMPANY:
    case SAGE_LEDGER_VIEW_COL_PROFESSOR:
    case SAGE_LEDGER_VIEW_COL_UNIT:
    case SAGE_LEDGER_VIEW_COL_PAYMENT_METHOD:
        return SAGE_ROW_FIELD_COMBO;
    case SAGE_LEDGER_VIEW_COL_ITEM_NAME:
    case SAGE_LEDGER_VIEW_COL_MEMO:
        return SAGE_ROW_FIELD_MULTILINE;
    default:
        break;
    }
    SageLedgerEditRule nRule = SageLedgerRowEditor::GetEditRule(nColumn);
    if (nRule == SAGE_LEDGER_EDIT_NONE)
        return SAGE_ROW_FIELD_NONE;
    if (nRule == SAGE_LEDGER_EDIT_CALCULATED)
        return SAGE_ROW_FIELD_READONLY;
    return SAGE_ROW_FIELD_EDIT;
}

int GetFieldHeight(int nColumn) {
    if (nColumn == SAGE_LEDGER_VIEW_COL_ITEM_NAME)
        return SAGE_ROW_DLG_ITEM_NAME_HEIGHT;
    if (nColumn == SAGE_LEDGER_VIEW_COL_MEMO)
        return SAGE_ROW_DLG_MEMO_HEIGHT;
    return SAGE_EDIT_HEIGHT;
}

int GetPartWidth(int nColumnCount, int nPart) {
    if (nColumnCount == 2)
        return (nPart == 0) ? SAGE_ROW_DLG_QUANTITY_WIDTH : SAGE_ROW_DLG_UNIT_WIDTH;
    if (nColumnCount == SAGE_ROW_MAX_COLUMNS)
        return (nPart == 0) ? SAGE_ROW_DLG_YEAR_WIDTH : SAGE_ROW_DLG_DAY_WIDTH;
    return SAGE_ROW_DLG_FIELD_WIDTH;
}

BOOL IsCalculationInput(int nColumn) {
    return (nColumn == SAGE_LEDGER_VIEW_COL_QUANTITY || nColumn == SAGE_LEDGER_VIEW_COL_UNIT_PRICE
        || nColumn == SAGE_LEDGER_VIEW_COL_PURCHASE_QUANTITY || nColumn == SAGE_LEDGER_VIEW_COL_UNIT_COST) ? TRUE : FALSE;
}

BOOL IsRawOnly(const SageFieldValue& field) {
    return (!field.bHasValue && !field.strRaw.IsEmpty()) ? TRUE : FALSE;
}

}

BEGIN_MESSAGE_MAP(SageLedgerRowDlg, SageFramelessDialog)
    ON_WM_CTLCOLOR()
    ON_CONTROL_RANGE(EN_CHANGE, ID_SAGE_ROW_DLG_FIELD_FIRST, ID_SAGE_ROW_DLG_FIELD_LAST, &SageLedgerRowDlg::OnFieldChanged)
    ON_CONTROL_RANGE(CBN_SELCHANGE, ID_SAGE_ROW_DLG_FIELD_FIRST, ID_SAGE_ROW_DLG_FIELD_LAST, &SageLedgerRowDlg::OnComboChanged)
    ON_CONTROL_RANGE(CBN_EDITCHANGE, ID_SAGE_ROW_DLG_FIELD_FIRST, ID_SAGE_ROW_DLG_FIELD_LAST, &SageLedgerRowDlg::OnComboChanged)
    ON_BN_CLICKED(ID_SAGE_ROW_DLG_DELETE, &SageLedgerRowDlg::OnDeleteClicked)
END_MESSAGE_MAP()

SageLedgerRowDlg::SageLedgerRowDlg(const SageLedgerRecord& record, const SageLedgerEditOptions& options, CWnd* pParent)
    : SageFramelessDialog(pParent)
    , m_record(record)
    , m_options(options) {
    for (int i = 0; i < SAGE_ROW_SECTION_COUNT; ++i) {
        m_arrSectionTitles[i] = NULL;
        m_arrSectionHints[i] = NULL;
    }
}

SageLedgerRowDlg::~SageLedgerRowDlg() {
    for (CSageLabel* pLabel : m_arrLabels)
        delete pLabel;
    m_arrLabels.clear();
}

const SageLedgerRecord& SageLedgerRowDlg::GetRecord() const {
    return m_record;
}

BOOL SageLedgerRowDlg::IsNewRecord() const {
    return (m_record.nId == 0) ? TRUE : FALSE;
}

CString SageLedgerRowDlg::BuildTitle() const {
    if (IsNewRecord())
        return SAGE_UI_ROW_DLG_TITLE_ADD;
    const SageFieldValue& orderNo = m_record.arrFields[SAGE_LEDGER_VIEW_COL_ORDER_NO];
    if (!orderNo.bHasValue || orderNo.strText.IsEmpty())
        return SAGE_UI_ROW_DLG_TITLE_EDIT;
    CString strTitle;
    strTitle.Format(SAGE_UI_ROW_DLG_TITLE_EDIT_FORMAT, static_cast<LPCWSTR>(orderNo.strText));
    return strTitle;
}

INT_PTR SageLedgerRowDlg::DoModal() {
    BYTE* pTemplate = BuildFramelessTemplate(BuildTitle(), SAGE_MSGBOX_TEMPLATE_CX, SAGE_MSGBOX_TEMPLATE_CY);
    InitModalIndirect(reinterpret_cast<DLGTEMPLATE*>(pTemplate), m_pDlgParent);
    INT_PTR nResult = CDialog::DoModal();
    delete[] pTemplate;
    return nResult;
}

BOOL SageLedgerRowDlg::OnInitDialog() {
    CDialog::OnInitDialog();
    SetWindowText(BuildTitle());
    m_brushBackground.CreateSolidBrush(SAGE_COLOR_PANEL);
    CreateCaptionBar(BuildTitle());
    CreateControls();
    LoadFieldTexts();
    SizeFramelessClient(SAGE_ROW_DLG_WIDTH, LayoutControls());
    m_arrEdits[SAGE_LEDGER_VIEW_COL_ORDER_DATE].SetFocus();
    return FALSE;
}

CSageLabel* SageLedgerRowDlg::AddLabel(const CString& strText, SageFontRole nFont, SageTextRole nTextRole) {
    CSageLabel* pLabel = new CSageLabel();
    CRect rectEmpty(0, 0, 0, 0);
    pLabel->Create(strText, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, rectEmpty, this);
    pLabel->SetFontRole(nFont);
    pLabel->SetTextColorRole(nTextRole);
    pLabel->SetBackgroundRole(SAGE_BG_PANEL);
    m_arrLabels.push_back(pLabel);
    return pLabel;
}

void SageLedgerRowDlg::CreateField(int nColumn) {
    CRect rectEmpty(0, 0, 0, 0);
    UINT nId = ID_SAGE_ROW_DLG_FIELD_FIRST + static_cast<UINT>(nColumn);
    CFont* pFont = SageUiResources::GetFont(SAGE_FONT_CONTENT);
    SageRowFieldKind nKind = GetFieldKind(nColumn);
    if (nKind == SAGE_ROW_FIELD_COMBO) {
        CSageComboBox& wndCombo = m_arrCombos[nColumn];
        wndCombo.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWN | CBS_AUTOHSCROLL, rectEmpty, this, nId);
        wndCombo.SetFont(pFont);
        wndCombo.SetFrameVisible(TRUE);
        return;
    }
    DWORD dwStyle = WS_CHILD | WS_VISIBLE | WS_TABSTOP;
    if (nKind == SAGE_ROW_FIELD_MULTILINE)
        dwStyle |= ES_MULTILINE | ES_AUTOVSCROLL;
    else
        dwStyle |= ES_AUTOHSCROLL;
    if (nKind == SAGE_ROW_FIELD_READONLY)
        dwStyle = (dwStyle & ~WS_TABSTOP) | ES_READONLY;
    if (nColumn == SAGE_LEDGER_VIEW_COL_QUANTITY || nColumn == SAGE_LEDGER_VIEW_COL_UNIT_PRICE
        || nColumn == SAGE_LEDGER_VIEW_COL_PURCHASE_QUANTITY || nColumn == SAGE_LEDGER_VIEW_COL_UNIT_COST
        || nKind == SAGE_ROW_FIELD_READONLY)
        dwStyle |= ES_RIGHT;
    CSageEdit& wndEdit = m_arrEdits[nColumn];
    wndEdit.Create(dwStyle, rectEmpty, this, nId);
    wndEdit.SetFont(pFont);
    wndEdit.ApplyTextInset();
}

void SageLedgerRowDlg::CreateControls() {
    CRect rectEmpty(0, 0, 0, 0);
    for (int nSection = 0; nSection < SAGE_ROW_SECTION_COUNT; ++nSection) {
        m_arrSectionTitles[nSection] = AddLabel(g_sectionTitles[nSection], SAGE_FONT_HEADER, SAGE_TEXT_DEFAULT);
        m_arrSectionHints[nSection] = AddLabel(g_sectionHints[nSection], SAGE_FONT_CAPTION, SAGE_TEXT_SECONDARY);
    }

    m_arrRowLabels.assign(SAGE_ROW_COUNT, NULL);
    m_arrRowNotes.assign(SAGE_ROW_COUNT, NULL);
    for (int nRow = 0; nRow < SAGE_ROW_COUNT; ++nRow) {
        const SageRowDef& row = g_rows[nRow];
        CString strLabel = row.pszLabel;
        if (row.pszLabel == NULL) {
            const SageLedgerColumnSpec& spec = SageLedgerColumns::GetColumn(row.arrColumns[0]);
            strLabel.Format(SAGE_UI_ROW_DLG_LABEL_FORMAT, spec.pszLabel, spec.pszLetter);
        }
        m_arrRowLabels[nRow] = AddLabel(strLabel, SAGE_FONT_CONTENT, SAGE_TEXT_MUTED);
        for (int nPart = 0; nPart < row.nColumnCount; ++nPart)
            CreateField(row.arrColumns[nPart]);
        if (HasRawOnlyField(nRow))
            m_arrRowNotes[nRow] = AddLabel(SAGE_UI_ROW_DLG_RAW_NOTE, SAGE_FONT_CAPTION, SAGE_TEXT_WARNING);
    }

    m_wndStatus.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST, rectEmpty, this, ID_SAGE_ROW_DLG_STATUS);
    m_wndStatus.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    m_wndStatus.SetFrameVisible(TRUE);
    m_wndStatus.AddString(SAGE_UI_LEDGER_STATUS_QUOTE);
    m_wndStatus.AddString(SAGE_UI_LEDGER_STATUS_CONFIRMED);
    m_wndReceived.Create(SAGE_UI_LEDGER_RECEIVED_YES, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, rectEmpty, this, ID_SAGE_ROW_DLG_RECEIVED);
    m_wndReceived.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));

    m_wndError.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, rectEmpty, this, ID_SAGE_ROW_DLG_ERROR);
    m_wndError.SetBackgroundRole(SAGE_BG_PANEL);
    m_wndDeleteBtn.Create(SAGE_UI_ROW_DLG_DELETE, WS_CHILD | BS_OWNERDRAW, rectEmpty, this, ID_SAGE_ROW_DLG_DELETE);
    m_wndCancelBtn.Create(SAGE_UI_ROW_DLG_CANCEL, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, rectEmpty, this, IDCANCEL);
    m_wndSaveBtn.Create(SAGE_UI_ROW_DLG_SAVE, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, rectEmpty, this, IDOK);
    m_wndDeleteBtn.SetVariant(SAGE_BUTTON_DANGER);
    m_wndCancelBtn.SetVariant(SAGE_BUTTON_SECONDARY);
    m_wndSaveBtn.SetVariant(SAGE_BUTTON_PRIMARY);
    for (CSageButton* pButton : { &m_wndDeleteBtn, &m_wndCancelBtn, &m_wndSaveBtn })
        pButton->SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    m_wndDeleteBtn.ShowWindow(IsNewRecord() ? SW_HIDE : SW_SHOW);
}

void SageLedgerRowDlg::FillCombo(CSageComboBox& wndCombo, const std::vector<CString>& arrItems, const CString& strText) {
    wndCombo.ResetContent();
    for (const CString& strItem : arrItems)
        wndCombo.AddString(strItem);
    wndCombo.SetWindowText(strText);
    wndCombo.SetEditSel(-1, 0);
}

void SageLedgerRowDlg::FillProfessors() {
    CString strCompany = GetFieldText(SAGE_LEDGER_VIEW_COL_COMPANY);
    std::vector<CString> arrProfessors;
    for (const SageLedgerCustomerPair& customer : m_options.arrCustomers) {
        if (customer.strCompany == strCompany)
            arrProfessors.push_back(customer.strProfessor);
    }
    FillCombo(m_arrCombos[SAGE_LEDGER_VIEW_COL_PROFESSOR], arrProfessors, GetFieldText(SAGE_LEDGER_VIEW_COL_PROFESSOR));
}

void SageLedgerRowDlg::LoadFieldTexts() {
    for (int nColumn = 0; nColumn < SAGE_LEDGER_VIEW_COL_COUNT; ++nColumn) {
        SageRowFieldKind nKind = GetFieldKind(nColumn);
        if (nKind == SAGE_ROW_FIELD_EDIT || nKind == SAGE_ROW_FIELD_MULTILINE)
            m_arrEdits[nColumn].SetWindowText(SageLedgerFormatter::FormatField(m_record, nColumn));
    }
    FillCombo(m_arrCombos[SAGE_LEDGER_VIEW_COL_COMPANY], m_options.arrCompanies,
              SageLedgerFormatter::FormatField(m_record, SAGE_LEDGER_VIEW_COL_COMPANY));
    m_arrCombos[SAGE_LEDGER_VIEW_COL_PROFESSOR].SetWindowText(SageLedgerFormatter::FormatField(m_record, SAGE_LEDGER_VIEW_COL_PROFESSOR));
    FillProfessors();
    FillCombo(m_arrCombos[SAGE_LEDGER_VIEW_COL_UNIT], m_options.arrUnits,
              SageLedgerFormatter::FormatField(m_record, SAGE_LEDGER_VIEW_COL_UNIT));
    FillCombo(m_arrCombos[SAGE_LEDGER_VIEW_COL_PAYMENT_METHOD], m_options.arrPaymentMethods,
              SageLedgerFormatter::FormatField(m_record, SAGE_LEDGER_VIEW_COL_PAYMENT_METHOD));
    m_wndStatus.SetCurSel((m_record.nStatus == SAGE_ORDER_STATUS_QUOTE) ? SAGE_ROW_STATUS_QUOTE_INDEX : SAGE_ROW_STATUS_CONFIRMED_INDEX);
    m_wndReceived.SetChecked((m_record.nReceived == SAGE_ORDER_RECEIVED_YES) ? TRUE : FALSE);
    RefreshCalculatedFields();
}

BOOL SageLedgerRowDlg::HasRawOnlyField(int nRowIndex) const {
    const SageRowDef& row = g_rows[nRowIndex];
    for (int nPart = 0; nPart < row.nColumnCount; ++nPart) {
        int nColumn = row.arrColumns[nPart];
        SageLedgerEditRule nRule = SageLedgerRowEditor::GetEditRule(nColumn);
        BOOL bKeepsRaw = (nRule == SAGE_LEDGER_EDIT_INTEGER_KEEP_RAW || nRule == SAGE_LEDGER_EDIT_DATE_KEEP_RAW) ? TRUE : FALSE;
        if (bKeepsRaw && IsRawOnly(m_record.arrFields[nColumn]))
            return TRUE;
    }
    return FALSE;
}

int SageLedgerRowDlg::LayoutRow(int nRowIndex, int nLeft, int nTop) {
    const SageRowDef& row = g_rows[nRowIndex];
    int nFieldLeft = nLeft + SAGE_ROW_DLG_LABEL_WIDTH;
    m_arrRowLabels[nRowIndex]->MoveWindow(nLeft, nTop, SAGE_ROW_DLG_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    int nHeight = SAGE_EDIT_HEIGHT;
    if (row.nColumnCount == SAGE_ROW_STATUS_ROW) {
        m_wndStatus.MoveWindow(nFieldLeft, nTop, SAGE_ROW_DLG_STATUS_WIDTH, SAGE_EDIT_HEIGHT);
        m_wndStatus.ApplyFieldHeight();
        int nCheckLeft = nFieldLeft + SAGE_ROW_DLG_STATUS_WIDTH + SAGE_ROW_DLG_STATUS_GAP;
        m_wndReceived.MoveWindow(nCheckLeft, nTop, m_wndReceived.GetContentWidth(), SAGE_EDIT_HEIGHT);
    }
    int nX = nFieldLeft;
    for (int nPart = 0; nPart < row.nColumnCount; ++nPart) {
        int nColumn = row.arrColumns[nPart];
        int nWidth = GetPartWidth(row.nColumnCount, nPart);
        nHeight = GetFieldHeight(nColumn);
        if (GetFieldKind(nColumn) == SAGE_ROW_FIELD_COMBO) {
            m_arrCombos[nColumn].MoveWindow(nX, nTop, nWidth, nHeight);
            m_arrCombos[nColumn].ApplyFieldHeight();
            m_arrCombos[nColumn].SetEditSel(-1, 0);
        }
        else {
            m_arrEdits[nColumn].MoveWindow(nX, nTop, nWidth, nHeight);
        }
        nX += nWidth + SAGE_ROW_DLG_PART_GAP;
    }
    int nBottom = nTop + nHeight;
    if (m_arrRowNotes[nRowIndex] != NULL) {
        m_arrRowNotes[nRowIndex]->MoveWindow(nFieldLeft, nBottom + SAGE_ROW_DLG_NOTE_GAP, SAGE_ROW_DLG_FIELD_WIDTH, SAGE_ROW_DLG_NOTE_HEIGHT);
        nBottom += SAGE_ROW_DLG_NOTE_GAP + SAGE_ROW_DLG_NOTE_HEIGHT;
    }
    return nBottom + SAGE_ROW_DLG_ROW_GAP;
}

int SageLedgerRowDlg::LayoutSection(int nSection, int nLeft, int nTop) {
    CClientDC dc(this);
    CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_HEADER));
    int nTitleWidth = dc.GetTextExtent(g_sectionTitles[nSection]).cx;
    dc.SelectObject(pOldFont);
    m_arrSectionTitles[nSection]->MoveWindow(nLeft, nTop, nTitleWidth, SAGE_ROW_DLG_SECTION_TITLE_HEIGHT);
    int nHintLeft = nLeft + nTitleWidth + SAGE_ROW_DLG_HINT_GAP;
    m_arrSectionHints[nSection]->MoveWindow(nHintLeft, nTop, nLeft + SAGE_ROW_DLG_SECTION_PITCH - nHintLeft - SAGE_MARGIN,
                                            SAGE_ROW_DLG_SECTION_TITLE_HEIGHT);
    int nRowTop = nTop + SAGE_ROW_DLG_SECTION_TITLE_HEIGHT + SAGE_ROW_DLG_SECTION_GAP;
    for (int nRow = 0; nRow < SAGE_ROW_COUNT; ++nRow) {
        if (g_rows[nRow].nSection == nSection)
            nRowTop = LayoutRow(nRow, nLeft, nRowTop);
    }
    return nRowTop;
}

int SageLedgerRowDlg::LayoutControls() {
    int nTop = GetContentTop() + SAGE_ROW_DLG_SECTION_TOP;
    int nBottom = nTop;
    for (int nSection = 0; nSection < SAGE_ROW_SECTION_COUNT; ++nSection) {
        int nSectionBottom = LayoutSection(nSection, SAGE_MARGIN + nSection * SAGE_ROW_DLG_SECTION_PITCH, nTop);
        if (nSectionBottom > nBottom)
            nBottom = nSectionBottom;
    }
    int nErrorTop = nBottom + SAGE_ROW_DLG_ERROR_GAP;
    int nContentWidth = SAGE_ROW_DLG_WIDTH - SAGE_MARGIN * 2;
    m_wndError.MoveWindow(SAGE_MARGIN, nErrorTop, nContentWidth, SAGE_ROW_DLG_ERROR_HEIGHT);
    int nButtonTop = nErrorTop + SAGE_ROW_DLG_ERROR_HEIGHT + SAGE_ROW_DLG_BUTTON_GAP;
    int nRight = SAGE_ROW_DLG_WIDTH - SAGE_MARGIN;
    m_wndDeleteBtn.MoveWindow(SAGE_MARGIN, nButtonTop, SAGE_ROW_DLG_DELETE_WIDTH, SAGE_BUTTON_HEIGHT);
    m_wndSaveBtn.MoveWindow(nRight - SAGE_ROW_DLG_BUTTON_WIDTH, nButtonTop, SAGE_ROW_DLG_BUTTON_WIDTH, SAGE_BUTTON_HEIGHT);
    m_wndCancelBtn.MoveWindow(nRight - SAGE_ROW_DLG_BUTTON_WIDTH * 2 - SAGE_ROW_DLG_PART_GAP, nButtonTop,
                              SAGE_ROW_DLG_BUTTON_WIDTH, SAGE_BUTTON_HEIGHT);
    return nButtonTop + SAGE_BUTTON_HEIGHT + SAGE_MARGIN;
}

CString SageLedgerRowDlg::GetFieldText(int nColumn) const {
    CString strText;
    if (GetFieldKind(nColumn) == SAGE_ROW_FIELD_COMBO)
        m_arrCombos[nColumn].GetWindowText(strText);
    else if (::IsWindow(m_arrEdits[nColumn].GetSafeHwnd()))
        m_arrEdits[nColumn].GetWindowText(strText);
    return strText;
}

void SageLedgerRowDlg::CollectInputs(std::vector<CString>& arrInputs) const {
    arrInputs.assign(SAGE_LEDGER_VIEW_COL_COUNT, CString());
    for (int nColumn = 0; nColumn < SAGE_LEDGER_VIEW_COL_COUNT; ++nColumn) {
        SageRowFieldKind nKind = GetFieldKind(nColumn);
        if (nKind != SAGE_ROW_FIELD_NONE && nKind != SAGE_ROW_FIELD_READONLY)
            arrInputs[nColumn] = GetFieldText(nColumn);
    }
}

void SageLedgerRowDlg::RefreshCalculatedFields() {
    SageLedgerRecord preview = m_record;
    int arrInputs[] = { SAGE_LEDGER_VIEW_COL_QUANTITY, SAGE_LEDGER_VIEW_COL_UNIT_PRICE,
                        SAGE_LEDGER_VIEW_COL_PURCHASE_QUANTITY, SAGE_LEDGER_VIEW_COL_UNIT_COST };
    for (int nColumn : arrInputs) {
        SageFieldValue value;
        if (!SageLedgerRowEditor::ParseInput(nColumn, GetFieldText(nColumn), value))
            value = SageFieldValue();
        preview.arrFields[nColumn] = value;
    }
    SageLedgerRowEditor::ApplyCalculatedFields(preview);
    for (int nColumn = 0; nColumn < SAGE_LEDGER_VIEW_COL_COUNT; ++nColumn) {
        if (GetFieldKind(nColumn) != SAGE_ROW_FIELD_READONLY)
            continue;
        CString strText = SageLedgerFormatter::FormatField(preview, nColumn);
        m_arrEdits[nColumn].SetWindowText(strText.IsEmpty() ? CString(SAGE_UI_AMOUNT_EMPTY_MARK) : strText);
    }
}

void SageLedgerRowDlg::ShowFieldError(int nColumn, const CString& strError) {
    m_wndError.SetMessage(strError, SAGE_INLINE_ERROR);
    if (nColumn < 0 || nColumn >= SAGE_LEDGER_VIEW_COL_COUNT || !::IsWindow(m_arrEdits[nColumn].GetSafeHwnd()))
        return;
    m_arrEdits[nColumn].SetState(SAGE_EDIT_ERROR);
    m_arrEdits[nColumn].SetFocus();
    m_arrEdits[nColumn].SetSel(0, -1);
}

void SageLedgerRowDlg::OnFieldChanged(UINT nId) {
    int nColumn = static_cast<int>(nId - ID_SAGE_ROW_DLG_FIELD_FIRST);
    if (nColumn < 0 || nColumn >= SAGE_LEDGER_VIEW_COL_COUNT)
        return;
    if (::IsWindow(m_arrEdits[nColumn].GetSafeHwnd()))
        m_arrEdits[nColumn].SetState(SAGE_EDIT_NORMAL);
    if (m_wndError.HasMessage())
        m_wndError.ClearMessage();
    if (IsCalculationInput(nColumn))
        RefreshCalculatedFields();
}

void SageLedgerRowDlg::OnComboChanged(UINT nId) {
    int nColumn = static_cast<int>(nId - ID_SAGE_ROW_DLG_FIELD_FIRST);
    if (nColumn != SAGE_LEDGER_VIEW_COL_COMPANY)
        return;
    CSageComboBox& wndCompany = m_arrCombos[SAGE_LEDGER_VIEW_COL_COMPANY];
    int nSelected = wndCompany.GetCurSel();
    if (nSelected != CB_ERR) {
        CString strCompany;
        wndCompany.GetLBText(nSelected, strCompany);
        wndCompany.SetWindowText(strCompany);
    }
    FillProfessors();
}

void SageLedgerRowDlg::OnOK() {
    std::vector<CString> arrInputs;
    CollectInputs(arrInputs);
    SageLedgerRecord record = m_record;
    record.nStatus = (m_wndStatus.GetCurSel() == SAGE_ROW_STATUS_QUOTE_INDEX) ? SAGE_ORDER_STATUS_QUOTE : SAGE_ORDER_STATUS_CONFIRMED;
    record.nReceived = m_wndReceived.IsChecked() ? SAGE_ORDER_RECEIVED_YES : SAGE_ORDER_RECEIVED_NO;
    int nErrorColumn = SAGE_LEDGER_NO_COLUMN;
    CString strError;
    if (!SageLedgerRowEditor::ApplyInputs(arrInputs, record, nErrorColumn, strError)) {
        ShowFieldError(nErrorColumn, strError);
        return;
    }
    m_record = record;
    CDialog::OnOK();
}

void SageLedgerRowDlg::OnDeleteClicked() {
    if (!IsNewRecord())
        EndDialog(SAGE_ROW_DLG_RESULT_DELETE);
}

HBRUSH SageLedgerRowDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    HBRUSH hBrush = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)) || pWnd->IsKindOf(RUNTIME_CLASS(CSageEdit)))
        return hBrush;
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    pDC->SetBkColor(SAGE_COLOR_PANEL);
    return m_brushBackground;
}
