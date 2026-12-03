#include "pch.h"
#include "app/ui/panels/SagePrepaymentPanel.h"
#include "app/ui/export/SageExportFileDialog.h"
#include "app/core/export/SagePrepaymentExport.h"
#include "app/ui/prepayment/SagePrepaymentViewDefine.h"
#include "app/ui/drawing/SageUiResources.h"
#include "app/core/prepayment/SagePrepaymentLedger.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "app/common/SageIsoDate.h"
#include "app/ui/dialogs/SagePrepaymentDepositDlg.h"
#include "app/ui/dialogs/SagePrepaymentSettleDlg.h"
#include "app/ui/dialogs/SageMessageBoxDlg.h"

namespace {

enum SagePrepaymentBalanceColumn
{
    SAGE_PREPAYMENT_BALANCE_COL_COMPANY,
    SAGE_PREPAYMENT_BALANCE_COL_PROFESSOR,
    SAGE_PREPAYMENT_BALANCE_COL_DEPOSIT,
    SAGE_PREPAYMENT_BALANCE_COL_SETTLE,
    SAGE_PREPAYMENT_BALANCE_COL_BALANCE,
    SAGE_PREPAYMENT_BALANCE_COL_COUNT
};

enum SagePrepaymentDepositColumn
{
    SAGE_PREPAYMENT_DEPOSIT_COL_DATE,
    SAGE_PREPAYMENT_DEPOSIT_COL_SUPPLY,
    SAGE_PREPAYMENT_DEPOSIT_COL_TOTAL,
    SAGE_PREPAYMENT_DEPOSIT_COL_MEMO,
    SAGE_PREPAYMENT_DEPOSIT_COL_COUNT
};

enum SagePrepaymentSettleColumn
{
    SAGE_PREPAYMENT_SETTLE_COL_DATE,
    SAGE_PREPAYMENT_SETTLE_COL_ORDER_NO,
    SAGE_PREPAYMENT_SETTLE_COL_ITEM_NAME,
    SAGE_PREPAYMENT_SETTLE_COL_QUANTITY,
    SAGE_PREPAYMENT_SETTLE_COL_UNIT,
    SAGE_PREPAYMENT_SETTLE_COL_UNIT_PRICE,
    SAGE_PREPAYMENT_SETTLE_COL_SUPPLY,
    SAGE_PREPAYMENT_SETTLE_COL_VAT,
    SAGE_PREPAYMENT_SETTLE_COL_TOTAL,
    SAGE_PREPAYMENT_SETTLE_COL_MEMO,
    SAGE_PREPAYMENT_SETTLE_COL_COUNT
};

enum SagePrepaymentDetailSummaryItem
{
    SAGE_PREPAYMENT_DETAIL_SUMMARY_DEPOSIT,
    SAGE_PREPAYMENT_DETAIL_SUMMARY_SETTLE,
    SAGE_PREPAYMENT_DETAIL_SUMMARY_BALANCE,
    SAGE_PREPAYMENT_DETAIL_SUMMARY_COUNT
};

enum SagePrepaymentBalanceSummaryItem
{
    SAGE_PREPAYMENT_BALANCE_SUMMARY_CUSTOMERS,
    SAGE_PREPAYMENT_BALANCE_SUMMARY_SUM,
    SAGE_PREPAYMENT_BALANCE_SUMMARY_COUNT
};

SageGridColumnSpec MakeColumn(LPCWSTR pszLabel, int nWidth, UINT nAlign) {
    SageGridColumnSpec column;
    column.pszLabel = pszLabel;
    column.nWidth = nWidth;
    column.nAlign = nAlign;
    return column;
}

CString FormatMoneyNumber(const SagePrepaymentNumberDto& number) {
    return number.bHasValue ? SageLedgerFormatter::FormatMoney(number.nValue) : number.strRaw;
}

CString FormatCountNumber(const SagePrepaymentNumberDto& number) {
    return number.bHasValue ? SageLedgerFormatter::FormatInteger(number.nValue) : number.strRaw;
}

SageSummaryBarItem MakeMoneyItem(LPCWSTR pszLabel, SageMoney nMoney, BOOL bHighlight) {
    SageSummaryBarItem item;
    item.strLabel = pszLabel;
    item.strValue = SageLedgerFormatter::FormatMoney(nMoney);
    item.strUnit = SAGE_UI_PREPAYMENT_WON_UNIT;
    item.bHighlight = bHighlight;
    return item;
}

int ClampWidth(int nWidth, int nMinWidth) {
    return (nWidth < nMinWidth) ? nMinWidth : nWidth;
}

}

SagePrepaymentBalanceSource::SagePrepaymentBalanceSource()
    : m_pBalances(NULL)
    , m_pRows(NULL) {
}

void SagePrepaymentBalanceSource::SetRows(const std::vector<SagePrepaymentBalanceDto>* pBalances, const std::vector<int>* pRows) {
    m_pBalances = pBalances;
    m_pRows = pRows;
}

BOOL SagePrepaymentBalanceSource::FindCell(int nRow, int nColumn, SageGridCell& cell) const {
    if (m_pBalances == NULL || m_pRows == NULL || nRow < 0 || nRow >= static_cast<int>(m_pRows->size()))
        return FALSE;
    const SagePrepaymentBalanceDto& balance = (*m_pBalances)[(*m_pRows)[nRow]];
    switch (nColumn) {
    case SAGE_PREPAYMENT_BALANCE_COL_COMPANY:
        cell.strText = balance.strCompany;
        return TRUE;
    case SAGE_PREPAYMENT_BALANCE_COL_PROFESSOR:
        cell.strText = balance.strProfessor;
        return TRUE;
    case SAGE_PREPAYMENT_BALANCE_COL_DEPOSIT:
        cell.strText = SageLedgerFormatter::FormatMoney(balance.nDepositTotal);
        return TRUE;
    case SAGE_PREPAYMENT_BALANCE_COL_SETTLE:
        cell.strText = SageLedgerFormatter::FormatMoney(balance.nSettleTotal);
        return TRUE;
    case SAGE_PREPAYMENT_BALANCE_COL_BALANCE:
        cell.strText = SageLedgerFormatter::FormatMoney(SagePrepaymentLedger::CalcBalance(balance));
        return TRUE;
    default:
        return FALSE;
    }
}

SagePrepaymentDepositSource::SagePrepaymentDepositSource()
    : m_pDeposits(NULL) {
}

void SagePrepaymentDepositSource::SetDeposits(const std::vector<SagePrepaymentDepositDto>* pDeposits) {
    m_pDeposits = pDeposits;
}

BOOL SagePrepaymentDepositSource::FindCell(int nRow, int nColumn, SageGridCell& cell) const {
    if (m_pDeposits == NULL || nRow < 0 || nRow >= static_cast<int>(m_pDeposits->size()))
        return FALSE;
    const SagePrepaymentDepositDto& deposit = (*m_pDeposits)[nRow];
    switch (nColumn) {
    case SAGE_PREPAYMENT_DEPOSIT_COL_DATE:
        cell.strText = SagePrepaymentLedger::FormatDepositDate(deposit);
        return TRUE;
    case SAGE_PREPAYMENT_DEPOSIT_COL_SUPPLY:
        cell.strText = FormatMoneyNumber(deposit.supply);
        return TRUE;
    case SAGE_PREPAYMENT_DEPOSIT_COL_TOTAL:
        cell.strText = FormatMoneyNumber(deposit.total);
        return TRUE;
    case SAGE_PREPAYMENT_DEPOSIT_COL_MEMO:
        cell.strText = deposit.strMemo;
        return TRUE;
    default:
        return FALSE;
    }
}

SagePrepaymentSettleSource::SagePrepaymentSettleSource()
    : m_pSettles(NULL) {
}

void SagePrepaymentSettleSource::SetSettles(const std::vector<SagePrepaymentSettleDto>* pSettles) {
    m_pSettles = pSettles;
}

BOOL SagePrepaymentSettleSource::FindCell(int nRow, int nColumn, SageGridCell& cell) const {
    if (m_pSettles == NULL || nRow < 0 || nRow >= static_cast<int>(m_pSettles->size()))
        return FALSE;
    const SagePrepaymentSettleDto& settle = (*m_pSettles)[nRow];
    switch (nColumn) {
    case SAGE_PREPAYMENT_SETTLE_COL_DATE:
        cell.strText = SagePrepaymentLedger::FormatSettleDate(settle.strSettleDate);
        return TRUE;
    case SAGE_PREPAYMENT_SETTLE_COL_ORDER_NO:
        cell.strText = settle.strOrderNo;
        return TRUE;
    case SAGE_PREPAYMENT_SETTLE_COL_ITEM_NAME:
        cell.strText = settle.strItemName;
        return TRUE;
    case SAGE_PREPAYMENT_SETTLE_COL_QUANTITY:
        cell.strText = FormatCountNumber(settle.quantity);
        return TRUE;
    case SAGE_PREPAYMENT_SETTLE_COL_UNIT:
        cell.strText = settle.strUnit;
        return TRUE;
    case SAGE_PREPAYMENT_SETTLE_COL_UNIT_PRICE:
        cell.strText = FormatMoneyNumber(settle.unitPrice);
        return TRUE;
    case SAGE_PREPAYMENT_SETTLE_COL_SUPPLY:
        cell.strText = FormatMoneyNumber(settle.supply);
        return TRUE;
    case SAGE_PREPAYMENT_SETTLE_COL_VAT:
        cell.strText = FormatMoneyNumber(settle.vat);
        return TRUE;
    case SAGE_PREPAYMENT_SETTLE_COL_TOTAL:
        cell.strText = FormatMoneyNumber(settle.total);
        return TRUE;
    case SAGE_PREPAYMENT_SETTLE_COL_MEMO:
        cell.strText = settle.strMemo;
        return TRUE;
    default:
        return FALSE;
    }
}

BEGIN_MESSAGE_MAP(SagePrepaymentPanel, CWnd)
    ON_WM_CREATE()
    ON_WM_DESTROY()
    ON_WM_ERASEBKGND()
    ON_WM_CTLCOLOR()
    ON_COMMAND(ID_SAGE_PREPAYMENT_SEARCH_CMD, &SagePrepaymentPanel::OnSearch)
    ON_COMMAND(ID_SAGE_PREPAYMENT_PILLS_CMD, &SagePrepaymentPanel::OnPill)
    ON_COMMAND(ID_SAGE_PREPAYMENT_RETRY_CMD, &SagePrepaymentPanel::OnRetry)
    ON_MESSAGE(WM_SAGE_PREPAYMENT_BALANCES_LOADED, &SagePrepaymentPanel::OnBalancesLoaded)
    ON_MESSAGE(WM_SAGE_PREPAYMENT_DETAIL_LOADED, &SagePrepaymentPanel::OnDetailLoaded)
    ON_MESSAGE(WM_SAGE_GRID_SELECTION_CHANGED, &SagePrepaymentPanel::OnGridSelectionChanged)
    ON_MESSAGE(WM_SAGE_PREPAYMENT_CANDIDATES_LOADED, &SagePrepaymentPanel::OnCandidatesLoaded)
    ON_MESSAGE(WM_SAGE_PREPAYMENT_SAVED, &SagePrepaymentPanel::OnSaved)
    ON_BN_CLICKED(ID_SAGE_PREPAYMENT_DEPOSIT_ADD_BTN, &SagePrepaymentPanel::OnDepositAdd)
    ON_BN_CLICKED(ID_SAGE_PREPAYMENT_DEPOSIT_EDIT_BTN, &SagePrepaymentPanel::OnDepositEdit)
    ON_BN_CLICKED(ID_SAGE_PREPAYMENT_DEPOSIT_DELETE_BTN, &SagePrepaymentPanel::OnDepositDelete)
    ON_BN_CLICKED(ID_SAGE_PREPAYMENT_SETTLE_ADD_BTN, &SagePrepaymentPanel::OnSettleAdd)
    ON_BN_CLICKED(ID_SAGE_PREPAYMENT_SETTLE_EDIT_BTN, &SagePrepaymentPanel::OnSettleEdit)
    ON_BN_CLICKED(ID_SAGE_PREPAYMENT_SETTLE_DELETE_BTN, &SagePrepaymentPanel::OnSettleDelete)
    ON_BN_CLICKED(ID_SAGE_PREPAYMENT_EXPORT_BTN, &SagePrepaymentPanel::OnExport)
    ON_MESSAGE(WM_SAGE_PREPAYMENT_EXPORT_DONE, &SagePrepaymentPanel::OnExportDone)
END_MESSAGE_MAP()

SagePrepaymentPanel::SagePrepaymentPanel()
    : m_nState(SAGE_PREPAYMENT_VIEW_LOADING)
    , m_nFilter(SAGE_PREPAYMENT_FILTER_ALL)
    , m_bHasDetail(FALSE)
    , m_bDetailError(FALSE)
    , m_nBalanceColumnsWidth(0)
    , m_nDepositColumnsWidth(0)
    , m_nSettleColumnsWidth(0)
    , m_bCandidatesReady(FALSE)
    , m_bSaving(FALSE)
    , m_nPendingAction(SAGE_PREPAYMENT_SAVE_DEPOSIT)
    , m_nPendingId(0) {
}

BOOL SagePrepaymentPanel::Create(CWnd* pParent, UINT nId) {
    CRect rectEmpty(0, 0, 0, 0);
    return CWnd::CreateEx(0, AfxRegisterWndClass(0), NULL, WS_CHILD | WS_CLIPCHILDREN, rectEmpty, pParent, nId);
}

int SagePrepaymentPanel::OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;
    CreateBalanceControls();
    CreateDetailControls();
    m_balanceSource.SetRows(&m_arrBalances, &m_arrRows);
    m_depositSource.SetDeposits(&m_detail.arrDeposits);
    m_settleSource.SetSettles(&m_detail.arrSettles);
    ClearDetail();
    return 0;
}

void SagePrepaymentPanel::OnDestroy() {
    m_loader.WaitForIdle();
    m_exporter.WaitForIdle();
    CWnd::OnDestroy();
}

void SagePrepaymentPanel::CreateBalanceControls() {
    CRect r(0, 0, 0, 0);
    CFont* pFont = SageUiResources::GetFont(SAGE_FONT_CONTENT);
    m_wndBalanceTitle.Create(SAGE_UI_PREPAYMENT_BALANCE_TITLE, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
    m_wndBalanceTitle.SetFontRole(SAGE_FONT_HEADER);
    m_wndBalanceTitle.SetBackgroundRole(SAGE_BG_PANEL);
    m_wndSearch.CreateBox(this, ID_SAGE_PREPAYMENT_SEARCH_BOX, ID_SAGE_PREPAYMENT_SEARCH_EDIT);
    CreateHeaderButton(m_wndExportBtn, SAGE_UI_EXPORT_ACTION, ID_SAGE_PREPAYMENT_EXPORT_BTN, SAGE_BUTTON_SECONDARY, SAGE_BUTTON_ICON_NONE);
    m_wndExportBtn.ShowWindow(SW_SHOW);
    m_wndSearch.SetCommand(ID_SAGE_PREPAYMENT_SEARCH_CMD);
    m_wndSearch.SetPlaceholder(SAGE_UI_PREPAYMENT_SEARCH_PLACEHOLDER);
    m_wndSearch.SetFont(pFont);
    m_wndPills.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW | SS_NOTIFY, r, this, ID_SAGE_PREPAYMENT_PILLS);
    m_wndPills.SetCommand(ID_SAGE_PREPAYMENT_PILLS_CMD);
    m_wndPills.SetFont(pFont);
    m_wndPills.SetSurfaceColor(SAGE_COLOR_PANEL);
    m_wndBalanceGrid.Create(this, ID_SAGE_PREPAYMENT_BALANCE_GRID);
    m_wndBalanceGrid.SetGroupRowVisible(FALSE);
    m_wndBalanceGrid.SetOutlineVisible(TRUE);
    m_wndBalanceGrid.SetDataSource(&m_balanceSource);
    m_wndBalanceState.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_PREPAYMENT_BALANCE_STATE);
    m_wndBalanceSummary.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this, ID_SAGE_PREPAYMENT_BALANCE_SUMMARY);
    m_wndBalanceSummary.SetSurfaceColor(SAGE_COLOR_PANEL);
}

void SagePrepaymentPanel::CreateDetailControls() {
    CRect r(0, 0, 0, 0);
    m_wndDetailTitle.Create(L"", WS_CHILD | SS_LEFT | SS_CENTERIMAGE | SS_ENDELLIPSIS | SS_NOPREFIX, r, this);
    m_wndDetailTitle.SetFontRole(SAGE_FONT_HEADER);
    m_wndDetailTitle.SetBackgroundRole(SAGE_BG_APP);
    m_wndDetailSummary.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_PREPAYMENT_DETAIL_SUMMARY);
    m_wndDepositTitle.Create(SAGE_UI_PREPAYMENT_DEPOSIT_TITLE, WS_CHILD | SS_LEFT | SS_CENTERIMAGE, r, this);
    m_wndSettleTitle.Create(SAGE_UI_PREPAYMENT_SETTLE_TITLE, WS_CHILD | SS_LEFT | SS_CENTERIMAGE, r, this);
    m_wndDepositCount.Create(L"", WS_CHILD | SS_RIGHT | SS_CENTERIMAGE, r, this);
    m_wndSettleCount.Create(L"", WS_CHILD | SS_RIGHT | SS_CENTERIMAGE, r, this);
    for (CSageLabel* pLabel : { &m_wndDepositTitle, &m_wndSettleTitle }) {
        pLabel->SetFontRole(SAGE_FONT_HEADER);
        pLabel->SetBackgroundRole(SAGE_BG_PANEL);
    }
    for (CSageLabel* pLabel : { &m_wndDepositCount, &m_wndSettleCount }) {
        pLabel->SetFontRole(SAGE_FONT_CAPTION);
        pLabel->SetTextColorRole(SAGE_TEXT_SECONDARY);
        pLabel->SetBackgroundRole(SAGE_BG_PANEL);
    }
    m_wndDepositGrid.Create(this, ID_SAGE_PREPAYMENT_DEPOSIT_GRID);
    m_wndSettleGrid.Create(this, ID_SAGE_PREPAYMENT_SETTLE_GRID);
    for (CSageGridCtrl* pGrid : { &m_wndDepositGrid, &m_wndSettleGrid })
        pGrid->SetGroupRowVisible(FALSE);
    m_wndDepositGrid.SetDataSource(&m_depositSource);
    m_wndSettleGrid.SetDataSource(&m_settleSource);
    CreateHeaderButton(m_wndDepositEditBtn, SAGE_UI_PREPAYMENT_EDIT, ID_SAGE_PREPAYMENT_DEPOSIT_EDIT_BTN, SAGE_BUTTON_SECONDARY,
                       SAGE_BUTTON_ICON_EDIT);
    CreateHeaderButton(m_wndDepositDeleteBtn, SAGE_UI_PREPAYMENT_DELETE, ID_SAGE_PREPAYMENT_DEPOSIT_DELETE_BTN, SAGE_BUTTON_DANGER,
                       SAGE_BUTTON_ICON_DELETE);
    CreateHeaderButton(m_wndDepositAddBtn, SAGE_UI_PREPAYMENT_DEPOSIT_ADD, ID_SAGE_PREPAYMENT_DEPOSIT_ADD_BTN, SAGE_BUTTON_PRIMARY,
                       SAGE_BUTTON_ICON_ADD);
    CreateHeaderButton(m_wndSettleEditBtn, SAGE_UI_PREPAYMENT_EDIT, ID_SAGE_PREPAYMENT_SETTLE_EDIT_BTN, SAGE_BUTTON_SECONDARY,
                       SAGE_BUTTON_ICON_EDIT);
    CreateHeaderButton(m_wndSettleDeleteBtn, SAGE_UI_PREPAYMENT_DELETE, ID_SAGE_PREPAYMENT_SETTLE_DELETE_BTN, SAGE_BUTTON_DANGER,
                       SAGE_BUTTON_ICON_DELETE);
    CreateHeaderButton(m_wndSettleAddBtn, SAGE_UI_PREPAYMENT_SETTLE_ADD, ID_SAGE_PREPAYMENT_SETTLE_ADD_BTN, SAGE_BUTTON_PRIMARY,
                       SAGE_BUTTON_ICON_ADD);
    m_wndDetailState.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_PREPAYMENT_DETAIL_STATE);
}

void SagePrepaymentPanel::CreateHeaderButton(CSageButton& wndButton, LPCWSTR pszText, UINT nId, SageButtonVariant nVariant,
                                             SageButtonIcon nIcon) {
    CRect r(0, 0, 0, 0);
    wndButton.Create(pszText, WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, r, this, nId);
    wndButton.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    wndButton.SetVariant(nVariant);
    wndButton.SetIcon(nIcon);
}

int SagePrepaymentPanel::MeasureText(const CString& strText, SageFontRole nRole) {
    CClientDC dc(this);
    CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(nRole));
    int nWidth = dc.GetTextExtent(strText).cx;
    dc.SelectObject(pOldFont);
    return nWidth;
}

int SagePrepaymentPanel::MeasureHeaderButton(LPCWSTR pszText) {
    return MeasureText(pszText, SAGE_FONT_CONTENT) + SAGE_ICON_SIZE + SAGE_ICON_TEXT_GAP + SAGE_PREPAYMENT_HEADER_BUTTON_PAD_X * 2;
}

void SagePrepaymentPanel::ConfigureBalanceGrid(int nWidth) {
    if (nWidth == m_nBalanceColumnsWidth)
        return;
    m_nBalanceColumnsWidth = nWidth;
    int nCompanyWidth = ClampWidth(nWidth - SAGE_BORDER_THICKNESS * 2 - SAGE_SCROLLBAR_THICKNESS - SAGE_PREPAYMENT_COL_PROFESSOR_WIDTH
        - SAGE_PREPAYMENT_COL_SUM_WIDTH * 2 - SAGE_PREPAYMENT_COL_BALANCE_WIDTH, SAGE_PREPAYMENT_COL_COMPANY_MIN_WIDTH);
    std::vector<SageGridColumnSpec> arrColumns(SAGE_PREPAYMENT_BALANCE_COL_COUNT);
    arrColumns[SAGE_PREPAYMENT_BALANCE_COL_COMPANY] = MakeColumn(SAGE_UI_PREPAYMENT_COL_COMPANY, nCompanyWidth, DT_LEFT);
    arrColumns[SAGE_PREPAYMENT_BALANCE_COL_PROFESSOR] = MakeColumn(SAGE_UI_PREPAYMENT_COL_PROFESSOR, SAGE_PREPAYMENT_COL_PROFESSOR_WIDTH, DT_LEFT);
    arrColumns[SAGE_PREPAYMENT_BALANCE_COL_DEPOSIT] = MakeColumn(SAGE_UI_PREPAYMENT_COL_DEPOSIT_SUM, SAGE_PREPAYMENT_COL_SUM_WIDTH, DT_RIGHT);
    arrColumns[SAGE_PREPAYMENT_BALANCE_COL_SETTLE] = MakeColumn(SAGE_UI_PREPAYMENT_COL_SETTLE_SUM, SAGE_PREPAYMENT_COL_SUM_WIDTH, DT_RIGHT);
    arrColumns[SAGE_PREPAYMENT_BALANCE_COL_BALANCE] = MakeColumn(SAGE_UI_PREPAYMENT_COL_BALANCE, SAGE_PREPAYMENT_COL_BALANCE_WIDTH, DT_RIGHT);
    m_wndBalanceGrid.SetColumns(arrColumns, std::vector<CString>(), 0);
    m_wndBalanceGrid.SetRowCount(static_cast<int>(m_arrRows.size()));
}

void SagePrepaymentPanel::ConfigureDepositGrid(int nWidth) {
    if (nWidth == m_nDepositColumnsWidth)
        return;
    m_nDepositColumnsWidth = nWidth;
    int nMemoWidth = ClampWidth(nWidth - SAGE_BORDER_THICKNESS * 2 - SAGE_SCROLLBAR_THICKNESS - SAGE_PREPAYMENT_COL_DEPOSIT_DATE_WIDTH
        - SAGE_PREPAYMENT_COL_DEPOSIT_AMOUNT_WIDTH * 2, SAGE_PREPAYMENT_COL_MEMO_MIN_WIDTH);
    std::vector<SageGridColumnSpec> arrColumns(SAGE_PREPAYMENT_DEPOSIT_COL_COUNT);
    arrColumns[SAGE_PREPAYMENT_DEPOSIT_COL_DATE] = MakeColumn(SAGE_UI_PREPAYMENT_COL_DEPOSIT_DATE, SAGE_PREPAYMENT_COL_DEPOSIT_DATE_WIDTH, DT_CENTER);
    arrColumns[SAGE_PREPAYMENT_DEPOSIT_COL_SUPPLY] = MakeColumn(SAGE_UI_PREPAYMENT_COL_DEPOSIT_SUPPLY, SAGE_PREPAYMENT_COL_DEPOSIT_AMOUNT_WIDTH, DT_RIGHT);
    arrColumns[SAGE_PREPAYMENT_DEPOSIT_COL_TOTAL] = MakeColumn(SAGE_UI_PREPAYMENT_COL_DEPOSIT_TOTAL, SAGE_PREPAYMENT_COL_DEPOSIT_AMOUNT_WIDTH, DT_RIGHT);
    arrColumns[SAGE_PREPAYMENT_DEPOSIT_COL_MEMO] = MakeColumn(SAGE_UI_PREPAYMENT_COL_MEMO, nMemoWidth, DT_LEFT);
    m_wndDepositGrid.SetColumns(arrColumns, std::vector<CString>(), 0);
    m_wndDepositGrid.SetRowCount(static_cast<int>(m_detail.arrDeposits.size()));
}

void SagePrepaymentPanel::ConfigureSettleGrid(int nWidth) {
    if (nWidth == m_nSettleColumnsWidth)
        return;
    m_nSettleColumnsWidth = nWidth;
    int nItemWidth = ClampWidth(nWidth - SAGE_BORDER_THICKNESS * 2 - SAGE_SCROLLBAR_THICKNESS - SAGE_PREPAYMENT_COL_SETTLE_DATE_WIDTH
        - SAGE_PREPAYMENT_COL_ORDER_NO_WIDTH - SAGE_PREPAYMENT_COL_QUANTITY_WIDTH - SAGE_PREPAYMENT_COL_UNIT_WIDTH
        - SAGE_PREPAYMENT_COL_UNIT_PRICE_WIDTH - SAGE_PREPAYMENT_COL_SUPPLY_WIDTH - SAGE_PREPAYMENT_COL_VAT_WIDTH
        - SAGE_PREPAYMENT_COL_TOTAL_WIDTH - SAGE_PREPAYMENT_COL_SETTLE_MEMO_WIDTH, SAGE_PREPAYMENT_COL_ITEM_NAME_MIN_WIDTH);
    std::vector<SageGridColumnSpec> arrColumns(SAGE_PREPAYMENT_SETTLE_COL_COUNT);
    arrColumns[SAGE_PREPAYMENT_SETTLE_COL_DATE] = MakeColumn(SAGE_UI_PREPAYMENT_COL_SETTLE_DATE, SAGE_PREPAYMENT_COL_SETTLE_DATE_WIDTH, DT_CENTER);
    arrColumns[SAGE_PREPAYMENT_SETTLE_COL_ORDER_NO] = MakeColumn(SAGE_UI_PREPAYMENT_COL_ORDER_NO, SAGE_PREPAYMENT_COL_ORDER_NO_WIDTH, DT_CENTER);
    arrColumns[SAGE_PREPAYMENT_SETTLE_COL_ITEM_NAME] = MakeColumn(SAGE_UI_PREPAYMENT_COL_ITEM_NAME, nItemWidth, DT_LEFT);
    arrColumns[SAGE_PREPAYMENT_SETTLE_COL_QUANTITY] = MakeColumn(SAGE_UI_PREPAYMENT_COL_QUANTITY, SAGE_PREPAYMENT_COL_QUANTITY_WIDTH, DT_RIGHT);
    arrColumns[SAGE_PREPAYMENT_SETTLE_COL_UNIT] = MakeColumn(SAGE_UI_PREPAYMENT_COL_UNIT, SAGE_PREPAYMENT_COL_UNIT_WIDTH, DT_CENTER);
    arrColumns[SAGE_PREPAYMENT_SETTLE_COL_UNIT_PRICE] = MakeColumn(SAGE_UI_PREPAYMENT_COL_UNIT_PRICE, SAGE_PREPAYMENT_COL_UNIT_PRICE_WIDTH, DT_RIGHT);
    arrColumns[SAGE_PREPAYMENT_SETTLE_COL_SUPPLY] = MakeColumn(SAGE_UI_PREPAYMENT_COL_SETTLE_SUPPLY, SAGE_PREPAYMENT_COL_SUPPLY_WIDTH, DT_RIGHT);
    arrColumns[SAGE_PREPAYMENT_SETTLE_COL_VAT] = MakeColumn(SAGE_UI_PREPAYMENT_COL_VAT, SAGE_PREPAYMENT_COL_VAT_WIDTH, DT_RIGHT);
    arrColumns[SAGE_PREPAYMENT_SETTLE_COL_TOTAL] = MakeColumn(SAGE_UI_PREPAYMENT_COL_SETTLE_TOTAL, SAGE_PREPAYMENT_COL_TOTAL_WIDTH, DT_RIGHT);
    arrColumns[SAGE_PREPAYMENT_SETTLE_COL_MEMO] = MakeColumn(SAGE_UI_PREPAYMENT_COL_MEMO, SAGE_PREPAYMENT_COL_SETTLE_MEMO_WIDTH, DT_LEFT);
    m_wndSettleGrid.SetColumns(arrColumns, std::vector<CString>(), 0);
    m_wndSettleGrid.SetRowCount(static_cast<int>(m_detail.arrSettles.size()));
}

void SagePrepaymentPanel::Layout(const CRect& rectPanel) {
    m_rectLayout = rectPanel;
    MoveWindow(rectPanel);
    CRect rectClient;
    GetClientRect(&rectClient);
    rectClient.DeflateRect(SAGE_CONTENT_PAD_X, SAGE_CONTENT_PAD_Y);
    m_rectBalanceCard.SetRect(rectClient.left, rectClient.top, rectClient.left + SAGE_PREPAYMENT_BALANCE_CARD_WIDTH, rectClient.bottom);
    LayoutBalanceCard(m_rectBalanceCard);
    LayoutDetail(CRect(m_rectBalanceCard.right + SAGE_CARD_GAP, rectClient.top, rectClient.right, rectClient.bottom));
    Invalidate();
}

void SagePrepaymentPanel::LayoutBalanceCard(const CRect& rectCard) {
    int nLeft = rectCard.left + SAGE_CARD_PADDING;
    int nRight = rectCard.right - SAGE_CARD_PADDING;
    int nWidth = nRight - nLeft;
    m_wndBalanceTitle.MoveWindow(nLeft, rectCard.top + SAGE_BORDER_THICKNESS, nWidth, SAGE_CARD_HEADER_HEIGHT - SAGE_BORDER_THICKNESS);
    int nTop = rectCard.top + SAGE_CARD_HEADER_HEIGHT + SAGE_CARD_PADDING;
    int nExportWidth = MeasureText(SAGE_UI_EXPORT_ACTION, SAGE_FONT_CONTENT) + SAGE_PREPAYMENT_HEADER_BUTTON_PAD_X * 2;
    m_wndSearch.MoveWindow(nLeft, nTop, nWidth - nExportWidth - SAGE_PREPAYMENT_HEADER_ITEM_GAP, SAGE_BUTTON_HEIGHT);
    m_wndExportBtn.MoveWindow(nRight - nExportWidth, nTop, nExportWidth, SAGE_BUTTON_HEIGHT);
    nTop += SAGE_BUTTON_HEIGHT + SAGE_CARD_ROW_GAP;
    m_wndPills.MoveWindow(nLeft, nTop, nWidth, SAGE_LEDGER_PILL_HEIGHT);
    nTop += SAGE_LEDGER_PILL_HEIGHT + SAGE_CARD_ROW_GAP;
    int nSummaryTop = rectCard.bottom - SAGE_CARD_PADDING - SAGE_PREPAYMENT_SUMMARY_HEIGHT;
    m_wndBalanceSummary.MoveWindow(nLeft, nSummaryTop, nWidth, SAGE_PREPAYMENT_SUMMARY_HEIGHT);
    CRect rectTable(nLeft, nTop, nRight, nSummaryTop - SAGE_CARD_ROW_GAP);
    ConfigureBalanceGrid(rectTable.Width());
    m_wndBalanceGrid.MoveWindow(rectTable);
    m_wndBalanceState.MoveWindow(rectTable);
    m_wndBalanceState.Invalidate();
}

void SagePrepaymentPanel::LayoutDetail(const CRect& rectArea) {
    int nSummaryWidth = m_wndDetailSummary.GetContentWidth();
    m_wndDetailSummary.MoveWindow(rectArea.right - nSummaryWidth, rectArea.top, nSummaryWidth, SAGE_PREPAYMENT_DETAIL_HEADER_HEIGHT);
    m_wndDetailSummary.Invalidate();
    m_wndDetailTitle.MoveWindow(rectArea.left, rectArea.top, rectArea.Width() - nSummaryWidth - SAGE_CARD_PADDING,
                                SAGE_PREPAYMENT_DETAIL_HEADER_HEIGHT);
    CRect rectState(rectArea);
    if (m_bHasDetail)
        rectState.top += SAGE_PREPAYMENT_DETAIL_HEADER_HEIGHT + SAGE_PREPAYMENT_SECTION_GAP;
    m_wndDetailState.MoveWindow(rectState);
    m_wndDetailState.Invalidate();

    int nTop = rectArea.top + SAGE_PREPAYMENT_DETAIL_HEADER_HEIGHT + SAGE_PREPAYMENT_SECTION_GAP;
    int nDepositRows = static_cast<int>(m_detail.arrDeposits.size());
    if (nDepositRows < SAGE_PREPAYMENT_DEPOSIT_MIN_ROWS)
        nDepositRows = SAGE_PREPAYMENT_DEPOSIT_MIN_ROWS;
    if (nDepositRows > SAGE_PREPAYMENT_DEPOSIT_MAX_ROWS)
        nDepositRows = SAGE_PREPAYMENT_DEPOSIT_MAX_ROWS;
    int nDepositGridHeight = m_wndDepositGrid.CalcHeightForRows(nDepositRows);
    m_rectDepositCard.SetRect(rectArea.left, nTop, rectArea.right, nTop + SAGE_CARD_HEADER_HEIGHT + nDepositGridHeight + SAGE_BORDER_THICKNESS);
    m_rectSettleCard.SetRect(rectArea.left, m_rectDepositCard.bottom + SAGE_PREPAYMENT_SECTION_GAP, rectArea.right, rectArea.bottom);

    for (int nCard = 0; nCard < 2; ++nCard) {
        const CRect& rectCard = (nCard == 0) ? m_rectDepositCard : m_rectSettleCard;
        CSageLabel& wndTitle = (nCard == 0) ? m_wndDepositTitle : m_wndSettleTitle;
        CSageLabel& wndCount = (nCard == 0) ? m_wndDepositCount : m_wndSettleCount;
        CSageGridCtrl& wndGrid = (nCard == 0) ? m_wndDepositGrid : m_wndSettleGrid;
        if (nCard == 0)
            LayoutCardHeader(rectCard, wndTitle, wndCount, m_wndDepositEditBtn, m_wndDepositDeleteBtn, m_wndDepositAddBtn);
        else
            LayoutCardHeader(rectCard, wndTitle, wndCount, m_wndSettleEditBtn, m_wndSettleDeleteBtn, m_wndSettleAddBtn);
        CRect rectGrid(rectCard.left + SAGE_BORDER_THICKNESS, rectCard.top + SAGE_CARD_HEADER_HEIGHT,
                       rectCard.right - SAGE_BORDER_THICKNESS, rectCard.bottom - SAGE_BORDER_THICKNESS);
        if (nCard == 0)
            ConfigureDepositGrid(rectGrid.Width());
        else
            ConfigureSettleGrid(rectGrid.Width());
        wndGrid.MoveWindow(rectGrid);
    }
}

void SagePrepaymentPanel::LayoutCardHeader(const CRect& rectCard, CSageLabel& wndTitle, CSageLabel& wndCount, CSageButton& wndEdit,
                                           CSageButton& wndDelete, CSageButton& wndAdd) {
    int nLeft = rectCard.left + SAGE_CARD_PADDING;
    int nHeaderTop = rectCard.top + SAGE_BORDER_THICKNESS;
    int nHeaderHeight = SAGE_CARD_HEADER_HEIGHT - SAGE_BORDER_THICKNESS;
    CString strText;
    wndTitle.GetWindowText(strText);
    int nTitleWidth = MeasureText(strText, SAGE_FONT_HEADER);
    wndTitle.MoveWindow(nLeft, nHeaderTop, nTitleWidth, nHeaderHeight);
    wndCount.GetWindowText(strText);
    int nCountLeft = nLeft + nTitleWidth + SAGE_PREPAYMENT_HEADER_COUNT_GAP;
    wndCount.MoveWindow(nCountLeft, nHeaderTop, MeasureText(strText, SAGE_FONT_CAPTION), nHeaderHeight);
    wndTitle.Invalidate();
    wndCount.Invalidate();
    int nButtonTop = rectCard.top + (SAGE_CARD_HEADER_HEIGHT - SAGE_BUTTON_HEIGHT) / 2;
    int nRight = rectCard.right - SAGE_CARD_PADDING;
    for (CSageButton* pButton : { &wndAdd, &wndDelete, &wndEdit }) {
        pButton->GetWindowText(strText);
        int nWidth = MeasureHeaderButton(strText);
        pButton->MoveWindow(nRight - nWidth, nButtonTop, nWidth, SAGE_BUTTON_HEIGHT);
        nRight -= nWidth + SAGE_PREPAYMENT_HEADER_ITEM_GAP;
    }
}

BOOL SagePrepaymentPanel::OnEraseBkgnd(CDC* pDC) {
    CRect rectClient;
    GetClientRect(&rectClient);
    pDC->FillSolidRect(rectClient, SAGE_COLOR_APP_BACKGROUND);
    CBrush brushBorder(SAGE_COLOR_BORDER);
    std::vector<const CRect*> arrCards;
    arrCards.push_back(&m_rectBalanceCard);
    if (m_bHasDetail && !m_bDetailError) {
        arrCards.push_back(&m_rectDepositCard);
        arrCards.push_back(&m_rectSettleCard);
    }
    for (const CRect* pCard : arrCards) {
        if (pCard->IsRectEmpty())
            continue;
        pDC->FillSolidRect(pCard, SAGE_COLOR_PANEL);
        pDC->FrameRect(pCard, &brushBorder);
        pDC->FillSolidRect(pCard->left + SAGE_BORDER_THICKNESS, pCard->top + SAGE_CARD_HEADER_HEIGHT - SAGE_BORDER_THICKNESS,
                           pCard->Width() - SAGE_BORDER_THICKNESS * 2, SAGE_BORDER_THICKNESS, SAGE_COLOR_LIST_GRID);
    }
    return TRUE;
}

HBRUSH SagePrepaymentPanel::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    HBRUSH hBrush = CWnd::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)))
        return hBrush;
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    pDC->SetBkColor(SAGE_COLOR_PANEL);
    return SageUiResources::GetBrush(SAGE_BG_PANEL);
}

BOOL SagePrepaymentPanel::PreTranslateMessage(MSG* pMsg) {
    if (pMsg != NULL && pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_RETURN && m_wndSearch.IsEditMessage(pMsg)) {
        OnSearch();
        return TRUE;
    }
    return CWnd::PreTranslateMessage(pMsg);
}

void SagePrepaymentPanel::MarkDataChanged() {
    m_bCandidatesReady = FALSE;
}

void SagePrepaymentPanel::Activate() {
    if (IsBusy())
        return;
    StartLoadBalances();
    if (!m_bCandidatesReady)
        m_loader.SubmitLoadCandidates(GetSafeHwnd());
}

BOOL SagePrepaymentPanel::IsBusy() const {
    return (m_loader.IsBusy() || m_exporter.IsBusy()) ? TRUE : FALSE;
}

void SagePrepaymentPanel::OnExport() {
    if (IsBusy())
        return;
    if (m_arrRows.empty()) {
        ShowSageMessageBox(SAGE_UI_EXPORT_EMPTY, MB_ICONINFORMATION, this);
        return;
    }
    CString strPath;
    if (!SageExportFileDialog::AskSavePath(this, SAGE_UI_PREPAYMENT_EXPORT_TITLE, SAGE_UI_PREPAYMENT_EXPORT_FILE_NAME_FORMAT,
                                           strPath))
        return;

    SageExportTable table;
    SagePrepaymentExport::BuildTable(m_arrBalances, m_arrRows, table);
    m_wndExportBtn.EnableWindow(FALSE);
    if (!m_exporter.SubmitWrite(GetSafeHwnd(), WM_SAGE_PREPAYMENT_EXPORT_DONE, table, strPath)) {
        m_wndExportBtn.EnableWindow(TRUE);
        ShowSageMessageBox(SAGE_UI_WORKFLOW_START_FAILED, MB_ICONERROR, this);
        return;
    }
    NotifyStatus(SageExportFileDialog::FormatRunningStatus(static_cast<int>(table.arrRows.size())));
}

LRESULT SagePrepaymentPanel::OnExportDone(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    SageExportRunResult* pResult = reinterpret_cast<SageExportRunResult*>(lParam);
    if (pResult == NULL)
        return 0;
    m_wndExportBtn.EnableWindow(TRUE);
    if (!pResult->bSuccess) {
        CString strError = pResult->strError;
        delete pResult;
        NotifyStatus(CString());
        ShowSageMessageBox(strError, MB_ICONERROR, this);
        return 0;
    }
    CString strStatus = SageExportFileDialog::FormatDoneStatus(pResult->nRowCount, pResult->dwElapsedMs);
    delete pResult;
    NotifyStatus(strStatus);
    return 0;
}

void SagePrepaymentPanel::StartLoadBalances() {
    if (m_arrBalances.empty()) {
        m_nState = SAGE_PREPAYMENT_VIEW_LOADING;
        ApplyFilter();
    }
    if (!m_loader.SubmitLoadBalances(GetSafeHwnd())) {
        m_wndBalanceState.SetContent(SAGE_UI_PREPAYMENT_ERROR_TITLE, SAGE_UI_PREPAYMENT_WORKER_FAILED);
        m_nState = SAGE_PREPAYMENT_VIEW_ERROR;
        ApplyFilter();
    }
}

void SagePrepaymentPanel::OnRetry() {
    StartLoadBalances();
}

LRESULT SagePrepaymentPanel::OnBalancesLoaded(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    SagePrepaymentBalancesResult* pResult = reinterpret_cast<SagePrepaymentBalancesResult*>(lParam);
    if (pResult == NULL)
        return 0;
    if (!pResult->bSuccess) {
        m_wndBalanceState.SetContent(SAGE_UI_PREPAYMENT_ERROR_TITLE, pResult->strError);
        delete pResult;
        m_strSavedStatus.Empty();
        m_nState = SAGE_PREPAYMENT_VIEW_ERROR;
        ApplyFilter();
        return 0;
    }
    m_arrBalances = pResult->arrBalances;
    delete pResult;
    m_nState = SAGE_PREPAYMENT_VIEW_READY;
    ApplyFilter();
    CString strStatus = m_strSavedStatus;
    m_strSavedStatus.Empty();
    if (strStatus.IsEmpty())
        strStatus.Format(SAGE_UI_PREPAYMENT_STATUS_LOADED_FORMAT, static_cast<int>(m_arrBalances.size()));
    NotifyStatus(strStatus);
    if (m_bHasDetail) {
        int nIndex = FindBalanceIndex(m_strCompany, m_strProfessor);
        if (nIndex >= 0)
            SelectCustomer(nIndex);
        else
            ClearDetail();
    }
    return 0;
}

void SagePrepaymentPanel::OnSearch() {
    m_strKeyword = m_wndSearch.GetKeyword();
    ApplyFilter();
}

void SagePrepaymentPanel::OnPill() {
    int nIndex = m_wndPills.GetSelectedIndex();
    m_nFilter = (nIndex >= 0 && nIndex < SAGE_PREPAYMENT_FILTER_COUNT) ? static_cast<SagePrepaymentFilter>(nIndex)
                                                                       : SAGE_PREPAYMENT_FILTER_ALL;
    ApplyFilter();
}

void SagePrepaymentPanel::ApplyFilter() {
    if (m_nState == SAGE_PREPAYMENT_VIEW_READY)
        SagePrepaymentLedger::FilterBalances(m_arrBalances, m_strKeyword, m_nFilter, m_arrRows);
    else
        m_arrRows.clear();
    BOOL bRows = m_arrRows.empty() ? FALSE : TRUE;
    if (m_nState == SAGE_PREPAYMENT_VIEW_LOADING) {
        m_wndBalanceState.SetContent(SAGE_UI_PREPAYMENT_LOADING_TITLE, SAGE_UI_PREPAYMENT_LOADING_DESC);
        m_wndBalanceState.SetAction(CString(), 0);
    } else if (m_nState == SAGE_PREPAYMENT_VIEW_ERROR) {
        m_wndBalanceState.SetAction(SAGE_UI_PREPAYMENT_RETRY, ID_SAGE_PREPAYMENT_RETRY_CMD);
    } else if (m_arrBalances.empty()) {
        m_wndBalanceState.SetContent(SAGE_UI_PREPAYMENT_EMPTY_TITLE, SAGE_UI_PREPAYMENT_EMPTY_DESC);
        m_wndBalanceState.SetAction(CString(), 0);
    } else {
        m_wndBalanceState.SetContent(SAGE_UI_PREPAYMENT_NO_MATCH_TITLE, SAGE_UI_PREPAYMENT_NO_MATCH_DESC);
        m_wndBalanceState.SetAction(CString(), 0);
    }
    m_wndBalanceGrid.ClearSelection();
    m_wndBalanceGrid.SetRowCount(static_cast<int>(m_arrRows.size()));
    m_wndBalanceGrid.ShowWindow(bRows ? SW_SHOW : SW_HIDE);
    m_wndBalanceState.ShowWindow(bRows ? SW_HIDE : SW_SHOW);
    m_wndBalanceState.Invalidate();
    if (m_bHasDetail) {
        for (int i = 0; i < static_cast<int>(m_arrRows.size()); ++i) {
            const SagePrepaymentBalanceDto& balance = m_arrBalances[m_arrRows[i]];
            if (balance.strCompany == m_strCompany && balance.strProfessor == m_strProfessor) {
                m_wndBalanceGrid.SelectOnlyRow(i);
                m_wndBalanceGrid.ScrollRowIntoView(i);
                break;
            }
        }
    }
    UpdatePills();
    UpdateBalanceSummary();
}

void SagePrepaymentPanel::UpdatePills() {
    int arrCounts[SAGE_PREPAYMENT_FILTER_COUNT] = {};
    SagePrepaymentLedger::CountFilters(m_arrBalances, m_strKeyword, arrCounts);
    LPCWSTR arrFormats[SAGE_PREPAYMENT_FILTER_COUNT] = { SAGE_UI_PREPAYMENT_PILL_ALL_FORMAT, SAGE_UI_PREPAYMENT_PILL_POSITIVE_FORMAT,
                                                         SAGE_UI_PREPAYMENT_PILL_NEGATIVE_FORMAT };
    std::vector<CString> arrLabels;
    for (int nFilter = 0; nFilter < SAGE_PREPAYMENT_FILTER_COUNT; ++nFilter) {
        CString strLabel;
        strLabel.Format(arrFormats[nFilter], arrCounts[nFilter]);
        arrLabels.push_back(strLabel);
    }
    m_wndPills.SetLabels(arrLabels);
    m_wndPills.SetSelectedIndex(m_nFilter);
}

void SagePrepaymentPanel::UpdateBalanceSummary() {
    std::vector<SageSummaryBarItem> arrItems(SAGE_PREPAYMENT_BALANCE_SUMMARY_COUNT);
    arrItems[SAGE_PREPAYMENT_BALANCE_SUMMARY_CUSTOMERS].strLabel = SAGE_UI_PREPAYMENT_SUMMARY_CUSTOMERS;
    arrItems[SAGE_PREPAYMENT_BALANCE_SUMMARY_CUSTOMERS].strValue = SageLedgerFormatter::FormatInteger(static_cast<__int64>(m_arrRows.size()));
    arrItems[SAGE_PREPAYMENT_BALANCE_SUMMARY_CUSTOMERS].strUnit = SAGE_UI_PREPAYMENT_SUMMARY_CUSTOMERS_UNIT;
    arrItems[SAGE_PREPAYMENT_BALANCE_SUMMARY_SUM] = MakeMoneyItem(SAGE_UI_PREPAYMENT_SUMMARY_BALANCE_SUM,
        SagePrepaymentLedger::SumBalances(m_arrBalances, m_arrRows), TRUE);
    m_wndBalanceSummary.SetItems(arrItems);
}

LRESULT SagePrepaymentPanel::OnGridSelectionChanged(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    UNREFERENCED_PARAMETER(lParam);
    UpdateEditButtons();
    if (::GetFocus() != m_wndBalanceGrid.GetSafeHwnd())
        return 0;
    int nRow = m_wndBalanceGrid.GetSelection().GetFirstSelectedRow();
    if (nRow < 0 || nRow >= static_cast<int>(m_arrRows.size()))
        return 0;
    const SagePrepaymentBalanceDto& balance = m_arrBalances[m_arrRows[nRow]];
    if (m_bHasDetail && balance.strCompany == m_strCompany && balance.strProfessor == m_strProfessor)
        return 0;
    SelectCustomer(m_arrRows[nRow]);
    return 0;
}

int SagePrepaymentPanel::FindBalanceIndex(const CString& strCompany, const CString& strProfessor) const {
    for (int i = 0; i < static_cast<int>(m_arrBalances.size()); ++i) {
        if (m_arrBalances[i].strCompany == strCompany && m_arrBalances[i].strProfessor == strProfessor)
            return i;
    }
    return SAGE_GRID_NO_ROW;
}

void SagePrepaymentPanel::SelectCustomer(int nBalanceIndex) {
    const SagePrepaymentBalanceDto& balance = m_arrBalances[nBalanceIndex];
    m_strCompany = balance.strCompany;
    m_strProfessor = balance.strProfessor;
    m_bHasDetail = TRUE;
    m_bDetailError = FALSE;
    CString strTitle;
    strTitle.Format(SAGE_UI_PREPAYMENT_DETAIL_TITLE_FORMAT, m_strCompany.GetString(), m_strProfessor.GetString());
    m_wndDetailTitle.SetWindowText(strTitle);
    std::vector<SageSummaryBarItem> arrItems(SAGE_PREPAYMENT_DETAIL_SUMMARY_COUNT);
    arrItems[SAGE_PREPAYMENT_DETAIL_SUMMARY_DEPOSIT] = MakeMoneyItem(SAGE_UI_PREPAYMENT_SUMMARY_DEPOSIT, balance.nDepositTotal, FALSE);
    arrItems[SAGE_PREPAYMENT_DETAIL_SUMMARY_SETTLE] = MakeMoneyItem(SAGE_UI_PREPAYMENT_SUMMARY_SETTLE, balance.nSettleTotal, FALSE);
    arrItems[SAGE_PREPAYMENT_DETAIL_SUMMARY_BALANCE] = MakeMoneyItem(SAGE_UI_PREPAYMENT_SUMMARY_BALANCE,
        SagePrepaymentLedger::CalcBalance(balance), TRUE);
    m_wndDetailSummary.SetItems(arrItems);
    if (m_loader.SubmitLoadDetail(GetSafeHwnd(), m_strCompany, m_strProfessor))
        return;
    m_detail = SagePrepaymentDetailDto();
    m_bDetailError = TRUE;
    m_wndDetailState.SetContent(SAGE_UI_PREPAYMENT_DETAIL_ERROR_TITLE, SAGE_UI_PREPAYMENT_WORKER_FAILED);
    ShowDetail();
}

LRESULT SagePrepaymentPanel::OnDetailLoaded(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    SagePrepaymentDetailResult* pResult = reinterpret_cast<SagePrepaymentDetailResult*>(lParam);
    if (pResult == NULL)
        return 0;
    if (pResult->strCompany != m_strCompany || pResult->strProfessor != m_strProfessor) {
        delete pResult;
        return 0;
    }
    if (!pResult->bSuccess) {
        m_detail = SagePrepaymentDetailDto();
        m_bDetailError = TRUE;
        m_wndDetailState.SetContent(SAGE_UI_PREPAYMENT_DETAIL_ERROR_TITLE, pResult->strError);
    } else {
        m_detail = pResult->detail;
        m_bDetailError = FALSE;
    }
    delete pResult;
    ShowDetail();
    return 0;
}

void SagePrepaymentPanel::ShowDetail() {
    BOOL bShow = (m_bHasDetail && !m_bDetailError) ? TRUE : FALSE;
    CString strCount;
    strCount.Format(SAGE_UI_PREPAYMENT_COUNT_FORMAT, static_cast<int>(m_detail.arrDeposits.size()));
    m_wndDepositCount.SetWindowText(strCount);
    strCount.Format(SAGE_UI_PREPAYMENT_COUNT_FORMAT, static_cast<int>(m_detail.arrSettles.size()));
    m_wndSettleCount.SetWindowText(strCount);
    m_nDepositColumnsWidth = 0;
    m_nSettleColumnsWidth = 0;
    m_wndDepositGrid.ClearSelection();
    m_wndSettleGrid.ClearSelection();
    m_wndDepositGrid.SetRowCount(static_cast<int>(m_detail.arrDeposits.size()));
    m_wndSettleGrid.SetRowCount(static_cast<int>(m_detail.arrSettles.size()));
    for (CWnd* pWnd : { static_cast<CWnd*>(&m_wndDetailTitle), static_cast<CWnd*>(&m_wndDetailSummary),
                        static_cast<CWnd*>(&m_wndDepositTitle), static_cast<CWnd*>(&m_wndDepositCount),
                        static_cast<CWnd*>(&m_wndDepositGrid), static_cast<CWnd*>(&m_wndSettleTitle),
                        static_cast<CWnd*>(&m_wndSettleCount), static_cast<CWnd*>(&m_wndSettleGrid),
                        static_cast<CWnd*>(&m_wndDepositEditBtn), static_cast<CWnd*>(&m_wndDepositDeleteBtn),
                        static_cast<CWnd*>(&m_wndDepositAddBtn), static_cast<CWnd*>(&m_wndSettleEditBtn),
                        static_cast<CWnd*>(&m_wndSettleDeleteBtn), static_cast<CWnd*>(&m_wndSettleAddBtn) })
        pWnd->ShowWindow(bShow ? SW_SHOW : SW_HIDE);
    if (m_bHasDetail && m_bDetailError) {
        m_wndDetailTitle.ShowWindow(SW_SHOW);
        m_wndDetailSummary.ShowWindow(SW_SHOW);
    }
    m_wndDetailState.ShowWindow(bShow ? SW_HIDE : SW_SHOW);
    m_wndDetailState.Invalidate();
    if (!m_rectLayout.IsRectEmpty())
        Layout(m_rectLayout);
    SelectPendingRow();
    UpdateEditButtons();
}

void SagePrepaymentPanel::ClearDetail() {
    m_bHasDetail = FALSE;
    m_bDetailError = FALSE;
    m_strCompany.Empty();
    m_strProfessor.Empty();
    m_detail = SagePrepaymentDetailDto();
    m_wndDetailState.SetContent(SAGE_UI_PREPAYMENT_DETAIL_EMPTY_TITLE, SAGE_UI_PREPAYMENT_DETAIL_EMPTY_DESC);
    ShowDetail();
}

void SagePrepaymentPanel::NotifyStatus(const CString& strStatus) {
    CWnd* pParent = GetParent();
    if (pParent == NULL || !::IsWindow(pParent->GetSafeHwnd()))
        return;
    pParent->SendMessage(WM_SAGE_WORKSPACE_STATUS, 0, reinterpret_cast<LPARAM>(strStatus.GetString()));
}

int SagePrepaymentPanel::FindSelectedRow(const CSageGridCtrl& wndGrid, int nRowCount) const {
    if (wndGrid.GetSelection().GetSelectedCount() != 1)
        return SAGE_GRID_NO_ROW;
    int nRow = wndGrid.GetSelection().GetFirstSelectedRow();
    return (nRow >= 0 && nRow < nRowCount) ? nRow : SAGE_GRID_NO_ROW;
}

void SagePrepaymentPanel::UpdateEditButtons() {
    BOOL bDetailReady = (m_bHasDetail && !m_bDetailError && !m_bSaving) ? TRUE : FALSE;
    BOOL bDeposit = (bDetailReady && FindSelectedRow(m_wndDepositGrid, static_cast<int>(m_detail.arrDeposits.size())) >= 0) ? TRUE : FALSE;
    BOOL bSettle = (bDetailReady && FindSelectedRow(m_wndSettleGrid, static_cast<int>(m_detail.arrSettles.size())) >= 0) ? TRUE : FALSE;
    m_wndDepositEditBtn.EnableWindow(bDeposit);
    m_wndDepositDeleteBtn.EnableWindow(bDeposit);
    m_wndSettleEditBtn.EnableWindow(bSettle);
    m_wndSettleDeleteBtn.EnableWindow(bSettle);
    m_wndDepositAddBtn.EnableWindow(m_bSaving ? FALSE : TRUE);
    m_wndSettleAddBtn.EnableWindow(bDetailReady);
}

void SagePrepaymentPanel::OnDepositAdd() {
    if (m_bSaving)
        return;
    SagePrepaymentDepositInputDto input;
    if (m_bHasDetail) {
        input.strCompany = m_strCompany;
        input.strProfessor = m_strProfessor;
    }
    input.strDate = SageIsoDate::Today();
    OpenDepositDialog(input, 0);
}

void SagePrepaymentPanel::OnDepositEdit() {
    int nRow = FindSelectedRow(m_wndDepositGrid, static_cast<int>(m_detail.arrDeposits.size()));
    if (m_bSaving || nRow == SAGE_GRID_NO_ROW)
        return;
    const SagePrepaymentDepositDto& deposit = m_detail.arrDeposits[nRow];
    OpenDepositDialog(SagePrepaymentEditor::BuildDepositInput(m_strCompany, m_strProfessor, deposit), deposit.nId);
}

void SagePrepaymentPanel::OpenDepositDialog(const SagePrepaymentDepositInputDto& input, __int64 nId) {
    SagePrepaymentDepositDlg dlg(input, nId, m_arrBalances, this);
    if (dlg.DoModal() != IDOK)
        return;
    BeginSave(m_loader.SubmitSaveDeposit(GetSafeHwnd(), dlg.GetDeposit()), SAGE_PREPAYMENT_SAVE_DEPOSIT);
}

void SagePrepaymentPanel::OnSettleAdd() {
    if (m_bSaving || !m_bHasDetail || m_bDetailError)
        return;
    SagePrepaymentSettleInputDto input;
    input.strSettleDate = SageIsoDate::Today();
    OpenSettleDialog(input, CString(), 0);
}

void SagePrepaymentPanel::OnSettleEdit() {
    int nRow = FindSelectedRow(m_wndSettleGrid, static_cast<int>(m_detail.arrSettles.size()));
    if (m_bSaving || nRow == SAGE_GRID_NO_ROW)
        return;
    const SagePrepaymentSettleDto& settle = m_detail.arrSettles[nRow];
    OpenSettleDialog(SagePrepaymentEditor::BuildSettleInput(settle), settle.strSettleDate, settle.nId);
}

void SagePrepaymentPanel::OpenSettleDialog(const SagePrepaymentSettleInputDto& input, const CString& strStoredDate, __int64 nId) {
    SagePrepaymentSettleSaveDto target;
    target.nId = nId;
    target.strCompany = m_strCompany;
    target.strProfessor = m_strProfessor;
    SagePrepaymentSettleSources sources(m_arrCandidates, m_arrCandidateKeys, m_arrUnits);
    SagePrepaymentSettleDlg dlg(input, strStoredDate, target, sources, this);
    if (dlg.DoModal() != IDOK)
        return;
    BeginSave(m_loader.SubmitSaveSettle(GetSafeHwnd(), dlg.GetSettle()), SAGE_PREPAYMENT_SAVE_SETTLE);
}

void SagePrepaymentPanel::OnDepositDelete() {
    int nRow = FindSelectedRow(m_wndDepositGrid, static_cast<int>(m_detail.arrDeposits.size()));
    if (m_bSaving || nRow == SAGE_GRID_NO_ROW)
        return;
    const SagePrepaymentDepositDto& deposit = m_detail.arrDeposits[nRow];
    CString strQuestion;
    strQuestion.Format(SAGE_UI_PREPAYMENT_DELETE_DEPOSIT_FORMAT, SagePrepaymentLedger::FormatDepositDate(deposit).GetString(),
                       FormatMoneyNumber(deposit.total).GetString());
    SubmitDelete(deposit.nId, strQuestion);
}

void SagePrepaymentPanel::OnSettleDelete() {
    int nRow = FindSelectedRow(m_wndSettleGrid, static_cast<int>(m_detail.arrSettles.size()));
    if (m_bSaving || nRow == SAGE_GRID_NO_ROW)
        return;
    const SagePrepaymentSettleDto& settle = m_detail.arrSettles[nRow];
    CString strQuestion;
    strQuestion.Format(SAGE_UI_PREPAYMENT_DELETE_SETTLE_FORMAT, settle.strItemName.GetString(), FormatMoneyNumber(settle.total).GetString());
    SubmitDelete(settle.nId, strQuestion);
}

void SagePrepaymentPanel::SubmitDelete(__int64 nId, const CString& strQuestion) {
    if (ShowSageMessageBox(strQuestion, MB_YESNO | MB_ICONWARNING, this) != IDYES)
        return;
    BeginSave(m_loader.SubmitDelete(GetSafeHwnd(), nId), SAGE_PREPAYMENT_SAVE_DELETE);
}

void SagePrepaymentPanel::BeginSave(BOOL bSubmitted, SagePrepaymentSaveAction nAction) {
    if (!bSubmitted) {
        ShowSageMessageBox(SAGE_UI_PREPAYMENT_WORKER_FAILED, MB_ICONERROR, this);
        return;
    }
    m_bSaving = TRUE;
    m_nPendingAction = nAction;
    UpdateEditButtons();
}

LRESULT SagePrepaymentPanel::OnSaved(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    SagePrepaymentSaveResult* pResult = reinterpret_cast<SagePrepaymentSaveResult*>(lParam);
    if (pResult == NULL)
        return 0;
    m_bSaving = FALSE;
    if (!pResult->bSuccess) {
        CString strError = pResult->strError;
        delete pResult;
        UpdateEditButtons();
        ShowSageMessageBox(strError, MB_ICONERROR, this);
        return 0;
    }
    m_nPendingAction = pResult->nAction;
    m_nPendingId = pResult->nSavedId;
    if (pResult->nAction != SAGE_PREPAYMENT_SAVE_DELETE) {
        m_strCompany = pResult->strCompany;
        m_strProfessor = pResult->strProfessor;
        m_bHasDetail = TRUE;
    }
    m_strSavedStatus = (pResult->nAction == SAGE_PREPAYMENT_SAVE_DEPOSIT) ? SAGE_UI_PREPAYMENT_SAVED_DEPOSIT
        : (pResult->nAction == SAGE_PREPAYMENT_SAVE_SETTLE) ? SAGE_UI_PREPAYMENT_SAVED_SETTLE : SAGE_UI_PREPAYMENT_DELETED;
    delete pResult;
    UpdateEditButtons();
    StartLoadBalances();
    return 0;
}

void SagePrepaymentPanel::SelectPendingRow() {
    __int64 nId = m_nPendingId;
    m_nPendingId = 0;
    if (nId == 0 || !m_bHasDetail || m_bDetailError)
        return;
    BOOL bDeposit = (m_nPendingAction == SAGE_PREPAYMENT_SAVE_DEPOSIT) ? TRUE : FALSE;
    CSageGridCtrl& wndGrid = bDeposit ? m_wndDepositGrid : m_wndSettleGrid;
    int nCount = bDeposit ? static_cast<int>(m_detail.arrDeposits.size()) : static_cast<int>(m_detail.arrSettles.size());
    for (int i = 0; i < nCount; ++i) {
        __int64 nRowId = bDeposit ? m_detail.arrDeposits[i].nId : m_detail.arrSettles[i].nId;
        if (nRowId == nId) {
            wndGrid.SelectOnlyRow(i);
            wndGrid.ScrollRowIntoView(i);
            return;
        }
    }
}

LRESULT SagePrepaymentPanel::OnCandidatesLoaded(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    SagePrepaymentCandidatesResult* pResult = reinterpret_cast<SagePrepaymentCandidatesResult*>(lParam);
    if (pResult == NULL)
        return 0;
    if (pResult->bSuccess) {
        m_arrCandidates.swap(pResult->arrCandidates);
        SagePrepaymentEditor::BuildOrderSearchKeys(m_arrCandidates, m_arrCandidateKeys);
        SagePrepaymentEditor::CollectUnits(m_arrCandidates, m_arrUnits);
        m_bCandidatesReady = TRUE;
    }
    delete pResult;
    return 0;
}
