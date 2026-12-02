#include "pch.h"
#include "app/ui/dialogs/SageDeliveryPriceDlg.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"

namespace {

enum SageDeliveryPriceColumn
{
    SAGE_DELIVERY_PRICE_COL_CHECK,
    SAGE_DELIVERY_PRICE_COL_ITEM,
    SAGE_DELIVERY_PRICE_COL_CUSTOMER,
    SAGE_DELIVERY_PRICE_COL_STORED,
    SAGE_DELIVERY_PRICE_COL_NEW,
    SAGE_DELIVERY_PRICE_COL_DIFF,
    SAGE_DELIVERY_PRICE_COL_COUNT
};

SageGridColumnSpec MakePriceColumn(LPCWSTR pszLabel, int nWidth, UINT nAlign) {
    SageGridColumnSpec column;
    column.pszLabel = pszLabel;
    column.nWidth = nWidth;
    column.nAlign = nAlign;
    return column;
}

int MeasureButtonWidth(CWnd& wnd, LPCWSTR pszText) {
    CClientDC dc(&wnd);
    CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    int nWidth = dc.GetTextExtent(pszText).cx + SAGE_DELIVERY_BUTTON_PAD * 2;
    dc.SelectObject(pOldFont);
    return nWidth;
}

}

BEGIN_MESSAGE_MAP(SageDeliveryPriceDlg, SageFramelessDialog)
    ON_WM_CTLCOLOR()
    ON_BN_CLICKED(ID_SAGE_DELIVERY_PRICE_ALL_YES, &SageDeliveryPriceDlg::OnAllYes)
    ON_BN_CLICKED(ID_SAGE_DELIVERY_PRICE_ALL_NO, &SageDeliveryPriceDlg::OnAllNo)
END_MESSAGE_MAP()

SageDeliveryPriceDlg::SageDeliveryPriceDlg(std::vector<SageDeliveryPriceCheckDto>& arrChecks, CWnd* pParent)
    : SageFramelessDialog(pParent)
    , m_arrChecks(arrChecks) {
    CollectRows();
}

void SageDeliveryPriceDlg::CollectRows() {
    m_arrRowIndexes.clear();
    for (size_t i = 0; i < m_arrChecks.size(); ++i) {
        if (m_arrChecks[i].m_nChange == SAGE_DELIVERY_PRICE_DIFFERENT)
            m_arrRowIndexes.push_back(i);
    }
}

CString SageDeliveryPriceDlg::BuildTitle() const {
    CString strTitle;
    strTitle.Format(SAGE_UI_DELIVERY_PRICE_TITLE_FORMAT, static_cast<int>(m_arrRowIndexes.size()));
    return strTitle;
}

int SageDeliveryPriceDlg::CountNewItems() const {
    int nCount = 0;
    for (const SageDeliveryPriceCheckDto& check : m_arrChecks) {
        if (check.m_nChange == SAGE_DELIVERY_PRICE_NEW)
            ++nCount;
    }
    return nCount;
}

INT_PTR SageDeliveryPriceDlg::DoModal() {
    BYTE* pTemplate = BuildFramelessTemplate(BuildTitle(), SAGE_MSGBOX_TEMPLATE_CX, SAGE_MSGBOX_TEMPLATE_CY);
    InitModalIndirect(reinterpret_cast<DLGTEMPLATE*>(pTemplate), m_pDlgParent);
    INT_PTR nResult = CDialog::DoModal();
    delete[] pTemplate;
    return nResult;
}

BOOL SageDeliveryPriceDlg::OnInitDialog() {
    CDialog::OnInitDialog();
    SetWindowText(BuildTitle());
    m_brushBackground.CreateSolidBrush(SAGE_COLOR_PANEL);
    CreateCaptionBar(BuildTitle());
    CreateControls();
    ConfigureGrid();
    SizeFramelessClient(SAGE_DELIVERY_PRICE_DIALOG_WIDTH, LayoutControls());
    m_wndApplyBtn.SetFocus();
    return FALSE;
}

void SageDeliveryPriceDlg::CreateControls() {
    CRect r(0, 0, 0, 0);
    CString strMessage;
    strMessage.Format(SAGE_UI_DELIVERY_PRICE_MESSAGE_FORMAT, static_cast<int>(m_arrRowIndexes.size()));
    CString strNewNote;
    int nNewCount = CountNewItems();
    if (nNewCount > 0)
        strNewNote.Format(SAGE_UI_DELIVERY_PRICE_NEW_FORMAT, nNewCount);

    m_wndMessage.Create(strMessage, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
    m_wndHint.Create(SAGE_UI_DELIVERY_PRICE_HINT, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
    m_wndAllYesBtn.Create(SAGE_UI_DELIVERY_PRICE_ALL_YES, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, r, this, ID_SAGE_DELIVERY_PRICE_ALL_YES);
    m_wndAllNoBtn.Create(SAGE_UI_DELIVERY_PRICE_ALL_NO, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, r, this, ID_SAGE_DELIVERY_PRICE_ALL_NO);
    m_wndGrid.Create(this, ID_SAGE_DELIVERY_PRICE_GRID);
    m_wndNewNote.Create(strNewNote, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
    m_wndCancelBtn.Create(SAGE_UI_DELIVERY_PRICE_CANCEL, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, r, this, IDCANCEL);
    m_wndApplyBtn.Create(SAGE_UI_DELIVERY_PRICE_APPLY, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, r, this, IDOK);

    m_wndMessage.SetFontRole(SAGE_FONT_CONTENT);
    m_wndHint.SetFontRole(SAGE_FONT_CAPTION);
    m_wndHint.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndNewNote.SetFontRole(SAGE_FONT_CAPTION);
    m_wndNewNote.SetTextColorRole(SAGE_TEXT_SECONDARY);
    for (CSageLabel* pLabel : { &m_wndMessage, &m_wndHint, &m_wndNewNote })
        pLabel->SetBackgroundRole(SAGE_BG_PANEL);
    for (CSageButton* pButton : { &m_wndAllYesBtn, &m_wndAllNoBtn, &m_wndCancelBtn, &m_wndApplyBtn }) {
        pButton->SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
        pButton->SetVariant(SAGE_BUTTON_SECONDARY);
    }
    m_wndApplyBtn.SetVariant(SAGE_BUTTON_PRIMARY);
}

void SageDeliveryPriceDlg::ConfigureGrid() {
    std::vector<SageGridColumnSpec> arrColumns(SAGE_DELIVERY_PRICE_COL_COUNT);
    arrColumns[SAGE_DELIVERY_PRICE_COL_CHECK] = MakePriceColumn(SAGE_UI_DELIVERY_COL_PRICE_CHECK, SAGE_DELIVERY_COL_PRICE_CHECK_WIDTH, DT_CENTER);
    arrColumns[SAGE_DELIVERY_PRICE_COL_CHECK].bSelectionCheck = TRUE;
    arrColumns[SAGE_DELIVERY_PRICE_COL_ITEM] = MakePriceColumn(SAGE_UI_DELIVERY_COL_PRICE_ITEM, SAGE_DELIVERY_COL_PRICE_ITEM_WIDTH, DT_LEFT);
    arrColumns[SAGE_DELIVERY_PRICE_COL_CUSTOMER] = MakePriceColumn(SAGE_UI_DELIVERY_COL_PRICE_CUSTOMER, SAGE_DELIVERY_COL_PRICE_CUSTOMER_WIDTH, DT_LEFT);
    arrColumns[SAGE_DELIVERY_PRICE_COL_STORED] = MakePriceColumn(SAGE_UI_DELIVERY_COL_PRICE_STORED, SAGE_DELIVERY_COL_PRICE_AMOUNT_WIDTH, DT_RIGHT);
    arrColumns[SAGE_DELIVERY_PRICE_COL_NEW] = MakePriceColumn(SAGE_UI_DELIVERY_COL_PRICE_NEW, SAGE_DELIVERY_COL_PRICE_AMOUNT_WIDTH, DT_RIGHT);
    arrColumns[SAGE_DELIVERY_PRICE_COL_DIFF] = MakePriceColumn(SAGE_UI_DELIVERY_COL_PRICE_DIFF, SAGE_DELIVERY_COL_PRICE_AMOUNT_WIDTH, DT_RIGHT);
    m_wndGrid.SetGroupRowVisible(FALSE);
    m_wndGrid.SetOutlineVisible(TRUE);
    m_wndGrid.SetScrollBarsVisible(static_cast<int>(m_arrRowIndexes.size()) > SAGE_DELIVERY_PRICE_GRID_MAX_ROWS);
    m_wndGrid.SetToggleOnClick(TRUE);
    m_wndGrid.SetColumns(arrColumns, std::vector<CString>(), 0);
    m_wndGrid.SetDataSource(this);
    m_wndGrid.SetRowCount(static_cast<int>(m_arrRowIndexes.size()));
}

int SageDeliveryPriceDlg::LayoutControls() {
    int nLeft = SAGE_MARGIN;
    int nWidth = SAGE_DELIVERY_PRICE_DIALOG_WIDTH - SAGE_MARGIN * 2;
    int nTop = GetContentTop() + SAGE_MARGIN;
    m_wndMessage.MoveWindow(nLeft, nTop, nWidth, SAGE_DELIVERY_CAPTION_HEIGHT + SAGE_DELIVERY_CAPTION_GAP);
    nTop += SAGE_DELIVERY_CAPTION_HEIGHT + SAGE_DELIVERY_CAPTION_GAP;
    m_wndHint.MoveWindow(nLeft, nTop, nWidth, SAGE_DELIVERY_CAPTION_HEIGHT);
    nTop += SAGE_DELIVERY_CAPTION_HEIGHT + SAGE_CARD_ROW_GAP;

    int nAllYesWidth = MeasureButtonWidth(*this, SAGE_UI_DELIVERY_PRICE_ALL_YES);
    m_wndAllYesBtn.MoveWindow(nLeft, nTop, nAllYesWidth, SAGE_BUTTON_HEIGHT);
    m_wndAllNoBtn.MoveWindow(nLeft + nAllYesWidth + SAGE_DELIVERY_CONTROL_GAP, nTop,
                             MeasureButtonWidth(*this, SAGE_UI_DELIVERY_PRICE_ALL_NO), SAGE_BUTTON_HEIGHT);
    nTop += SAGE_BUTTON_HEIGHT + SAGE_CARD_ROW_GAP;

    int nVisibleRows = static_cast<int>(m_arrRowIndexes.size());
    if (nVisibleRows > SAGE_DELIVERY_PRICE_GRID_MAX_ROWS)
        nVisibleRows = SAGE_DELIVERY_PRICE_GRID_MAX_ROWS;
    int nGridHeight = m_wndGrid.CalcHeightForRows(nVisibleRows);
    m_wndGrid.MoveWindow(nLeft, nTop, nWidth, nGridHeight);
    nTop += nGridHeight + SAGE_CARD_ROW_GAP;

    m_wndNewNote.MoveWindow(nLeft, nTop, nWidth, SAGE_DELIVERY_CAPTION_HEIGHT);
    nTop += SAGE_DELIVERY_CAPTION_HEIGHT + SAGE_MARGIN;

    int nApplyWidth = MeasureButtonWidth(*this, SAGE_UI_DELIVERY_PRICE_APPLY);
    int nRight = nLeft + nWidth;
    m_wndApplyBtn.MoveWindow(nRight - nApplyWidth, nTop, nApplyWidth, SAGE_BUTTON_HEIGHT);
    m_wndCancelBtn.MoveWindow(nRight - nApplyWidth - SAGE_DELIVERY_CONTROL_GAP - SAGE_DIALOG_BTN_WIDTH, nTop,
                              SAGE_DIALOG_BTN_WIDTH, SAGE_BUTTON_HEIGHT);
    return nTop + SAGE_BUTTON_HEIGHT + SAGE_MARGIN;
}

void SageDeliveryPriceDlg::OnAllYes() {
    m_wndGrid.SelectAll();
}

void SageDeliveryPriceDlg::OnAllNo() {
    m_wndGrid.ClearSelection();
}

void SageDeliveryPriceDlg::OnOK() {
    const SageGridSelection& selection = m_wndGrid.GetSelection();
    for (size_t nRow = 0; nRow < m_arrRowIndexes.size(); ++nRow)
        m_arrChecks[m_arrRowIndexes[nRow]].m_bApply = selection.IsSelected(static_cast<int>(nRow));
    CDialog::OnOK();
}

HBRUSH SageDeliveryPriceDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    pDC->SetBkColor(SAGE_COLOR_PANEL);
    return m_brushBackground;
}

BOOL SageDeliveryPriceDlg::FindCell(int nRow, int nColumn, SageGridCell& cell) const {
    if (nRow < 0 || nRow >= static_cast<int>(m_arrRowIndexes.size()))
        return FALSE;
    const SageDeliveryPriceCheckDto& check = m_arrChecks[m_arrRowIndexes[nRow]];
    switch (nColumn) {
    case SAGE_DELIVERY_PRICE_COL_CHECK:
        cell.nStyle = SAGE_GRID_CELL_CHECK_MARK;
        return TRUE;
    case SAGE_DELIVERY_PRICE_COL_ITEM:
        cell.strText = check.m_strItemName;
        return TRUE;
    case SAGE_DELIVERY_PRICE_COL_CUSTOMER:
        cell.strText.Format(SAGE_UI_DELIVERY_PRICE_CUSTOMER_FORMAT, static_cast<LPCWSTR>(check.m_strCompany),
                            static_cast<LPCWSTR>(check.m_strProfessor));
        return TRUE;
    case SAGE_DELIVERY_PRICE_COL_STORED:
        if (!check.m_bHasStoredPrice)
            cell.nStyle = SAGE_GRID_CELL_EMPTY_MARK;
        else
            cell.strText = SageLedgerFormatter::FormatMoney(check.m_nStoredPrice);
        return TRUE;
    case SAGE_DELIVERY_PRICE_COL_NEW:
        cell.strText = SageLedgerFormatter::FormatMoney(check.m_nNewPrice);
        return TRUE;
    case SAGE_DELIVERY_PRICE_COL_DIFF:
        if (!check.m_bHasStoredPrice) {
            cell.nStyle = SAGE_GRID_CELL_EMPTY_MARK;
            return TRUE;
        }
        cell.strText = SageLedgerFormatter::FormatMoney(check.m_nNewPrice - check.m_nStoredPrice);
        if (check.m_nNewPrice > check.m_nStoredPrice)
            cell.strText = CString(SAGE_UI_DELIVERY_PRICE_PLUS) + cell.strText;
        return TRUE;
    default:
        return FALSE;
    }
}
