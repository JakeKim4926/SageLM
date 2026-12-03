#include "pch.h"
#include "app/ui/panels/SageStatementPanel.h"
#include "app/ui/statement/SageStatementViewDefine.h"
#include "app/ui/dialogs/SageMessageBoxDlg.h"
#include "app/ui/dialogs/SageStatementSplitDlg.h"
#include "app/ui/panels/SageStatementSheetCardPanel.h"
#include "app/ui/drawing/SagePopupMenu.h"
#include "app/ui/drawing/SageUiResources.h"
#include "app/core/statement/SageStatementDocument.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "app/common/SageIsoDate.h"

namespace {

enum SageStatementTargetColumn
{
    SAGE_STATEMENT_TARGET_COL_CHECK,
    SAGE_STATEMENT_TARGET_COL_ORDER_NO,
    SAGE_STATEMENT_TARGET_COL_ITEM_NAME,
    SAGE_STATEMENT_TARGET_COL_REMAINING,
    SAGE_STATEMENT_TARGET_COL_TOTAL,
    SAGE_STATEMENT_TARGET_COL_COUNT
};

enum SageStatementResultColumn
{
    SAGE_STATEMENT_RESULT_COL_SHEET,
    SAGE_STATEMENT_RESULT_COL_DATE,
    SAGE_STATEMENT_RESULT_COL_FILE,
    SAGE_STATEMENT_RESULT_COL_LINES,
    SAGE_STATEMENT_RESULT_COL_TOTAL,
    SAGE_STATEMENT_RESULT_COL_OPEN,
    SAGE_STATEMENT_RESULT_COL_COUNT
};

enum SageStatementSummaryItem
{
    SAGE_STATEMENT_SUMMARY_FIRST,
    SAGE_STATEMENT_SUMMARY_TOTAL,
    SAGE_STATEMENT_SUMMARY_COUNT
};

SageGridColumnSpec MakeColumn(LPCWSTR pszLabel, int nWidth, UINT nAlign) {
    SageGridColumnSpec column;
    column.pszLabel = pszLabel;
    column.nWidth = nWidth;
    column.nAlign = nAlign;
    return column;
}

std::vector<SageSummaryBarItem> BuildSummaryItems(LPCWSTR pszFirstLabel, __int64 nFirstValue, LPCWSTR pszFirstUnit, SageMoney nTotal) {
    std::vector<SageSummaryBarItem> arrItems(SAGE_STATEMENT_SUMMARY_COUNT);
    arrItems[SAGE_STATEMENT_SUMMARY_FIRST].strLabel = pszFirstLabel;
    arrItems[SAGE_STATEMENT_SUMMARY_FIRST].strValue = SageLedgerFormatter::FormatInteger(nFirstValue);
    arrItems[SAGE_STATEMENT_SUMMARY_FIRST].strUnit = pszFirstUnit;
    arrItems[SAGE_STATEMENT_SUMMARY_TOTAL].strLabel = SAGE_UI_STATEMENT_SUMMARY_TOTAL;
    arrItems[SAGE_STATEMENT_SUMMARY_TOTAL].strValue = SageLedgerFormatter::FormatMoney(nTotal);
    arrItems[SAGE_STATEMENT_SUMMARY_TOTAL].strUnit = SAGE_UI_STATEMENT_WON_UNIT;
    arrItems[SAGE_STATEMENT_SUMMARY_TOTAL].bHighlight = TRUE;
    return arrItems;
}

CString BuildQuantityText(const SageStatementItemDto& item) {
    CString strText;
    strText.Format(SAGE_UI_STATEMENT_QUANTITY_FORMAT, SageLedgerFormatter::FormatInteger(item.m_nQuantity).GetString(),
                   item.m_strUnit.GetString());
    return strText;
}

}

SageStatementTargetSource::SageStatementTargetSource()
    : m_pBoard(NULL) {
}

void SageStatementTargetSource::SetBoard(const SageStatementBoard* pBoard) {
    m_pBoard = pBoard;
}

BOOL SageStatementTargetSource::FindCell(int nRow, int nColumn, SageGridCell& cell) const {
    if (m_pBoard == NULL || nRow < 0 || nRow >= static_cast<int>(m_pBoard->GetTargets().size()))
        return FALSE;
    const SageStatementItemDto& item = m_pBoard->GetTargets()[nRow];
    switch (nColumn) {
    case SAGE_STATEMENT_TARGET_COL_CHECK:
        cell.nStyle = SAGE_GRID_CELL_CHECK_BOX;
        cell.bChecked = m_pBoard->IsIncluded(nRow);
        return TRUE;
    case SAGE_STATEMENT_TARGET_COL_ORDER_NO:
        cell.strText = item.m_strOrderNo;
        return TRUE;
    case SAGE_STATEMENT_TARGET_COL_ITEM_NAME:
        cell.strText = item.m_strItemName;
        return TRUE;
    case SAGE_STATEMENT_TARGET_COL_REMAINING:
        cell.strText = BuildQuantityText(item);
        return TRUE;
    case SAGE_STATEMENT_TARGET_COL_TOTAL:
        cell.strText = SageLedgerFormatter::FormatMoney(SageStatementBoard::CalcLineTotal(item));
        return TRUE;
    default:
        return FALSE;
    }
}

SageStatementResultSource::SageStatementResultSource()
    : m_pFiles(NULL)
    , m_pLineCounts(NULL) {
}

void SageStatementResultSource::SetResults(const std::vector<SageStatementFileResultDto>* pFiles,
                                           const std::vector<int>* pLineCounts) {
    m_pFiles = pFiles;
    m_pLineCounts = pLineCounts;
}

BOOL SageStatementResultSource::FindCell(int nRow, int nColumn, SageGridCell& cell) const {
    if (m_pFiles == NULL || nRow < 0 || nRow >= static_cast<int>(m_pFiles->size()))
        return FALSE;
    const SageStatementFileResultDto& file = (*m_pFiles)[nRow];
    switch (nColumn) {
    case SAGE_STATEMENT_RESULT_COL_SHEET:
        cell.strText.Format(SAGE_UI_STATEMENT_SHEET_TITLE_FORMAT, nRow + 1);
        return TRUE;
    case SAGE_STATEMENT_RESULT_COL_DATE:
        cell.strText = file.m_strDate;
        return TRUE;
    case SAGE_STATEMENT_RESULT_COL_FILE:
        if (file.m_bSaved)
            cell.strText = file.m_strFileName;
        else
            cell.strText.Format(SAGE_UI_STATEMENT_RESULT_FAILED_FORMAT, file.m_strError.GetString());
        return TRUE;
    case SAGE_STATEMENT_RESULT_COL_LINES:
        if (m_pLineCounts != NULL && nRow < static_cast<int>(m_pLineCounts->size()))
            cell.strText.Format(SAGE_UI_STATEMENT_RESULT_LINES_FORMAT, (*m_pLineCounts)[nRow]);
        return TRUE;
    case SAGE_STATEMENT_RESULT_COL_TOTAL:
        cell.strText = SageLedgerFormatter::FormatMoney(file.m_nTotal);
        return TRUE;
    case SAGE_STATEMENT_RESULT_COL_OPEN:
        if (!file.m_bSaved)
            return FALSE;
        cell.nStyle = SAGE_GRID_CELL_NOTE;
        cell.strText = SAGE_UI_STATEMENT_RESULT_OPEN;
        return TRUE;
    default:
        return FALSE;
    }
}

BEGIN_MESSAGE_MAP(SageStatementPanel, CWnd)
    ON_WM_CREATE()
    ON_WM_DESTROY()
    ON_WM_ERASEBKGND()
    ON_WM_CTLCOLOR()
    ON_CBN_SELCHANGE(ID_SAGE_STATEMENT_COMPANY, &SageStatementPanel::OnCompanyChanged)
    ON_CBN_SELCHANGE(ID_SAGE_STATEMENT_PROFESSOR, &SageStatementPanel::OnProfessorChanged)
    ON_BN_CLICKED(ID_SAGE_STATEMENT_FOLDER_BUTTON, &SageStatementPanel::OnChooseFolder)
    ON_BN_CLICKED(ID_SAGE_STATEMENT_SAVE_BUTTON, &SageStatementPanel::OnSave)
    ON_COMMAND(ID_SAGE_STATEMENT_OPEN_FOLDER_CMD, &SageStatementPanel::OnOpenFolder)
    ON_MESSAGE(WM_SAGE_STATEMENT_CUSTOMERS_LOADED, &SageStatementPanel::OnCustomersLoaded)
    ON_MESSAGE(WM_SAGE_STATEMENT_TARGETS_LOADED, &SageStatementPanel::OnTargetsLoaded)
    ON_MESSAGE(WM_SAGE_STATEMENT_PUBLISH_PROGRESS, &SageStatementPanel::OnPublishProgress)
    ON_MESSAGE(WM_SAGE_STATEMENT_PUBLISHED, &SageStatementPanel::OnPublished)
    ON_MESSAGE(WM_SAGE_STATEMENT_SHEET_DATE_CHANGED, &SageStatementPanel::OnSheetDateChanged)
    ON_MESSAGE(WM_SAGE_GRID_CELL_CLICKED, &SageStatementPanel::OnGridCellClicked)
    ON_MESSAGE(WM_SAGE_GRID_SORT_REQUESTED, &SageStatementPanel::OnGridSortRequested)
    ON_MESSAGE(WM_SAGE_STATEMENT_MOVE_REQUESTED, &SageStatementPanel::OnMoveRequested)
    ON_MESSAGE(WM_SAGE_STATEMENT_SHEET_DELETE_REQUESTED, &SageStatementPanel::OnSheetDeleteRequested)
    ON_BN_CLICKED(ID_SAGE_STATEMENT_ADD_SHEET, &SageStatementPanel::OnAddSheet)
END_MESSAGE_MAP()

SageStatementPanel::SageStatementPanel()
    : m_nMissingValueCount(0)
    , m_nState(SAGE_STATEMENT_VIEW_EMPTY)
    , m_bActivated(FALSE)
    , m_bKeepResultOnLoad(FALSE)
    , m_bLoadingTargets(FALSE)
    , m_nBottomBarTop(0)
    , m_nTargetColumnsWidth(0)
    , m_nResultColumnsWidth(0) {
}

BOOL SageStatementPanel::Create(CWnd* pParent, UINT nId) {
    CRect rectEmpty(0, 0, 0, 0);
    return CWnd::CreateEx(0, AfxRegisterWndClass(0), NULL, WS_CHILD | WS_CLIPCHILDREN, rectEmpty, pParent, nId);
}

int SageStatementPanel::OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;
    CreateTargetControls();
    CreateBoardControls();
    m_targetSource.SetBoard(&m_board);
    m_resultSource.SetResults(&m_arrResultFiles, &m_arrResultLineCounts);
    SetViewState(SAGE_STATEMENT_VIEW_EMPTY);
    return 0;
}

void SageStatementPanel::OnDestroy() {
    m_loader.WaitForIdle();
    CWnd::OnDestroy();
}

void SageStatementPanel::CreateTargetControls() {
    CRect r(0, 0, 0, 0);
    CFont* pFont = SageUiResources::GetFont(SAGE_FONT_CONTENT);
    m_wndTargetTitle.Create(SAGE_UI_STATEMENT_TARGET_TITLE, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this, ID_SAGE_STATEMENT_TARGET_TITLE);
    m_wndTargetTitle.SetFontRole(SAGE_FONT_HEADER);
    m_wndRuleBadge.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_STATEMENT_RULE_BADGE);
    m_wndRuleBadge.SetCornerRadius(SAGE_BADGE_RADIUS * 2);
    m_wndCompanyLabel.Create(SAGE_UI_STATEMENT_LABEL_COMPANY, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
    m_wndProfessorLabel.Create(SAGE_UI_STATEMENT_LABEL_PROFESSOR, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
    for (CSageLabel* pLabel : { &m_wndCompanyLabel, &m_wndProfessorLabel }) {
        pLabel->SetFontRole(SAGE_FONT_CONTENT);
        pLabel->SetTextColorRole(SAGE_TEXT_MUTED);
    }
    for (CSageComboBox* pCombo : { &m_wndCompany, &m_wndProfessor }) {
        UINT nId = (pCombo == &m_wndCompany) ? ID_SAGE_STATEMENT_COMPANY : ID_SAGE_STATEMENT_PROFESSOR;
        pCombo->Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, r, this, nId);
        pCombo->SetFont(pFont);
        pCombo->SetFrameVisible(TRUE);
    }
    m_wndTargetCaption.Create(SAGE_UI_STATEMENT_TARGET_CAPTION, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_ENDELLIPSIS, r, this);
    m_wndTargetCaption.SetFontRole(SAGE_FONT_CAPTION);
    m_wndTargetCaption.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndTargetGrid.Create(this, ID_SAGE_STATEMENT_TARGET_GRID);
    m_wndTargetGrid.SetGroupRowVisible(FALSE);
    m_wndTargetGrid.SetOutlineVisible(TRUE);
    m_wndTargetGrid.SetSelectionVisible(FALSE);
    m_wndTargetGrid.SetDataSource(&m_targetSource);
    m_wndTargetState.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_STATEMENT_TARGET_STATE);
    m_wndTargetSummary.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this, ID_SAGE_STATEMENT_TARGET_SUMMARY);
    m_wndTargetSummary.SetSurfaceColor(SAGE_COLOR_PANEL);
    m_wndTargetNote.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_STATEMENT_TARGET_NOTE);
    for (CSageLabel* pLabel : { &m_wndTargetTitle, &m_wndCompanyLabel, &m_wndProfessorLabel, &m_wndTargetCaption })
        pLabel->SetBackgroundRole(SAGE_BG_PANEL);
    m_wndTargetNote.SetBackgroundRole(SAGE_BG_PANEL);
}

void SageStatementPanel::CreateBoardControls() {
    CRect r(0, 0, 0, 0);
    CFont* pFont = SageUiResources::GetFont(SAGE_FONT_CONTENT);
    m_wndBoardTitle.Create(SAGE_UI_STATEMENT_BOARD_TITLE, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
    m_wndBoardTitle.SetFontRole(SAGE_FONT_HEADER);
    m_wndBoardCaption.Create(L"", WS_CHILD | WS_VISIBLE | SS_RIGHT | SS_CENTERIMAGE, r, this);
    m_wndBoardCaption.SetFontRole(SAGE_FONT_CAPTION);
    m_wndBoardCaption.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndAddSheetBtn.Create(SAGE_UI_STATEMENT_ADD_SHEET, WS_CHILD | BS_OWNERDRAW, r, this, ID_SAGE_STATEMENT_ADD_SHEET);
    m_wndAddSheetBtn.SetFont(SageUiResources::GetFont(SAGE_FONT_LIST));
    m_wndAddSheetBtn.SetVariant(SAGE_BUTTON_SECONDARY);
    m_wndAddSheetBtn.SetIcon(SAGE_BUTTON_ICON_ADD);
    m_wndRuleBar.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_STATEMENT_RULE_BAR);
    m_wndBoard.Create(this, ID_SAGE_STATEMENT_BOARD, GetSafeHwnd());
    m_wndBoardState.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_STATEMENT_BOARD_STATE);
    m_wndStatusCard.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_STATEMENT_STATUS_CARD);
    m_wndStatusCard.SetOpenFolderCommand(ID_SAGE_STATEMENT_OPEN_FOLDER_CMD);
    m_wndResultSummary.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_STATEMENT_RESULT_SUMMARY);
    m_wndResultSummary.SetSurfaceColor(SAGE_COLOR_PANEL);
    m_wndResultGrid.Create(this, ID_SAGE_STATEMENT_RESULT_GRID);
    m_wndResultGrid.SetGroupRowVisible(FALSE);
    m_wndResultGrid.SetOutlineVisible(TRUE);
    m_wndResultGrid.SetDataSource(&m_resultSource);
    m_wndResultNote.Create(SAGE_UI_STATEMENT_RESULT_NOTE, WS_CHILD | SS_LEFT | SS_CENTERIMAGE | SS_ENDELLIPSIS, r, this,
                           ID_SAGE_STATEMENT_RESULT_NOTE);
    m_wndResultNote.SetFontRole(SAGE_FONT_CAPTION);
    m_wndResultNote.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndFolderLabel.Create(SAGE_UI_STATEMENT_FOLDER_LABEL, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
    m_wndFolderLabel.SetFontRole(SAGE_FONT_CONTENT);
    m_wndFolderLabel.SetTextColorRole(SAGE_TEXT_MUTED);
    m_wndFolder.Create(WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_READONLY, r, this, ID_SAGE_STATEMENT_FOLDER_EDIT);
    m_wndFolder.SetFont(pFont);
    m_wndFolderBtn.Create(SAGE_UI_STATEMENT_FOLDER_BUTTON, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, r, this, ID_SAGE_STATEMENT_FOLDER_BUTTON);
    m_wndFolderBtn.SetFont(pFont);
    m_wndFolderBtn.SetVariant(SAGE_BUTTON_SECONDARY);
    m_wndSaveCaption.Create(L"", WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_ENDELLIPSIS, r, this);
    m_wndSaveCaption.SetFontRole(SAGE_FONT_CAPTION);
    m_wndSaveCaption.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndSaveError.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_STATEMENT_SAVE_ERROR);
    m_wndSaveBtn.Create(SAGE_UI_STATEMENT_SAVE, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, r, this, ID_SAGE_STATEMENT_SAVE_BUTTON);
    m_wndSaveBtn.SetFont(pFont);
    m_wndSaveBtn.SetVariant(SAGE_BUTTON_PRIMARY);
    for (CSageLabel* pLabel : { &m_wndBoardTitle, &m_wndBoardCaption, &m_wndResultNote, &m_wndFolderLabel, &m_wndSaveCaption })
        pLabel->SetBackgroundRole(SAGE_BG_PANEL);
    m_wndSaveError.SetBackgroundRole(SAGE_BG_PANEL);
}

void SageStatementPanel::ConfigureTargetGrid(int nTableWidth) {
    if (nTableWidth == m_nTargetColumnsWidth)
        return;
    m_nTargetColumnsWidth = nTableWidth;
    int nNameWidth = nTableWidth - SAGE_BORDER_THICKNESS * 2 - SAGE_SCROLLBAR_THICKNESS - SAGE_STATEMENT_COL_CHECK_WIDTH - SAGE_STATEMENT_COL_ORDER_NO_WIDTH
        - SAGE_STATEMENT_COL_REMAINING_WIDTH - SAGE_STATEMENT_COL_LINE_TOTAL_WIDTH;
    if (nNameWidth < SAGE_STATEMENT_COL_ITEM_NAME_MIN_WIDTH)
        nNameWidth = SAGE_STATEMENT_COL_ITEM_NAME_MIN_WIDTH;
    std::vector<SageGridColumnSpec> arrColumns(SAGE_STATEMENT_TARGET_COL_COUNT);
    arrColumns[SAGE_STATEMENT_TARGET_COL_CHECK] = MakeColumn(L"", SAGE_STATEMENT_COL_CHECK_WIDTH, DT_CENTER);
    arrColumns[SAGE_STATEMENT_TARGET_COL_CHECK].bHeaderCheck = TRUE;
    arrColumns[SAGE_STATEMENT_TARGET_COL_ORDER_NO] = MakeColumn(SAGE_UI_STATEMENT_COL_ORDER_NO, SAGE_STATEMENT_COL_ORDER_NO_WIDTH, DT_CENTER);
    arrColumns[SAGE_STATEMENT_TARGET_COL_ITEM_NAME] = MakeColumn(SAGE_UI_STATEMENT_COL_ITEM_NAME, nNameWidth, DT_LEFT);
    arrColumns[SAGE_STATEMENT_TARGET_COL_REMAINING] = MakeColumn(SAGE_UI_STATEMENT_COL_REMAINING, SAGE_STATEMENT_COL_REMAINING_WIDTH, DT_RIGHT);
    arrColumns[SAGE_STATEMENT_TARGET_COL_TOTAL] = MakeColumn(SAGE_UI_STATEMENT_COL_LINE_TOTAL, SAGE_STATEMENT_COL_LINE_TOTAL_WIDTH, DT_RIGHT);
    m_wndTargetGrid.SetColumns(arrColumns, std::vector<CString>(), 0);
    m_wndTargetGrid.SetRowCount(static_cast<int>(m_board.GetTargets().size()));
}

void SageStatementPanel::ConfigureResultGrid(int nTableWidth) {
    if (nTableWidth == m_nResultColumnsWidth)
        return;
    m_nResultColumnsWidth = nTableWidth;
    int nFileWidth = nTableWidth - SAGE_BORDER_THICKNESS * 2 - SAGE_SCROLLBAR_THICKNESS - SAGE_STATEMENT_COL_RESULT_SHEET_WIDTH - SAGE_STATEMENT_COL_RESULT_DATE_WIDTH
        - SAGE_STATEMENT_COL_RESULT_LINES_WIDTH - SAGE_STATEMENT_COL_RESULT_TOTAL_WIDTH - SAGE_STATEMENT_COL_RESULT_OPEN_WIDTH;
    if (nFileWidth < SAGE_STATEMENT_COL_RESULT_FILE_MIN_WIDTH)
        nFileWidth = SAGE_STATEMENT_COL_RESULT_FILE_MIN_WIDTH;
    std::vector<SageGridColumnSpec> arrColumns(SAGE_STATEMENT_RESULT_COL_COUNT);
    arrColumns[SAGE_STATEMENT_RESULT_COL_SHEET] = MakeColumn(SAGE_UI_STATEMENT_COL_RESULT_SHEET, SAGE_STATEMENT_COL_RESULT_SHEET_WIDTH, DT_CENTER);
    arrColumns[SAGE_STATEMENT_RESULT_COL_DATE] = MakeColumn(SAGE_UI_STATEMENT_COL_RESULT_DATE, SAGE_STATEMENT_COL_RESULT_DATE_WIDTH, DT_CENTER);
    arrColumns[SAGE_STATEMENT_RESULT_COL_FILE] = MakeColumn(SAGE_UI_STATEMENT_COL_RESULT_FILE, nFileWidth, DT_LEFT);
    arrColumns[SAGE_STATEMENT_RESULT_COL_LINES] = MakeColumn(SAGE_UI_STATEMENT_COL_RESULT_LINES, SAGE_STATEMENT_COL_RESULT_LINES_WIDTH, DT_RIGHT);
    arrColumns[SAGE_STATEMENT_RESULT_COL_TOTAL] = MakeColumn(SAGE_UI_STATEMENT_COL_RESULT_TOTAL, SAGE_STATEMENT_COL_RESULT_TOTAL_WIDTH, DT_RIGHT);
    arrColumns[SAGE_STATEMENT_RESULT_COL_OPEN] = MakeColumn(L"", SAGE_STATEMENT_COL_RESULT_OPEN_WIDTH, DT_CENTER);
    m_wndResultGrid.SetColumns(arrColumns, std::vector<CString>(), 0);
    m_wndResultGrid.SetRowCount(static_cast<int>(m_arrResultFiles.size()));
}

int SageStatementPanel::MeasureText(const CString& strText, SageFontRole nRole) {
    CClientDC dc(this);
    CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(nRole));
    int nWidth = dc.GetTextExtent(strText).cx;
    dc.SelectObject(pOldFont);
    return nWidth;
}

void SageStatementPanel::Layout(const CRect& rectPanel) {
    m_rectLayout = rectPanel;
    MoveWindow(rectPanel);
    CRect rectClient;
    GetClientRect(&rectClient);
    rectClient.DeflateRect(SAGE_CONTENT_PAD_X, SAGE_CONTENT_PAD_Y);
    m_rectTargetCard.SetRect(rectClient.left, rectClient.top, rectClient.left + SAGE_STATEMENT_TARGET_CARD_WIDTH, rectClient.bottom);
    m_rectBoardCard.SetRect(m_rectTargetCard.right + SAGE_CARD_GAP, rectClient.top, rectClient.right, rectClient.bottom);
    LayoutTargetCard(m_rectTargetCard);
    LayoutBoardCard(m_rectBoardCard);
    Invalidate();
}

void SageStatementPanel::LayoutTargetCard(const CRect& rectCard) {
    int nLeft = rectCard.left + SAGE_CARD_PADDING;
    int nRight = rectCard.right - SAGE_CARD_PADDING;
    int nWidth = nRight - nLeft;
    int nHeaderHeight = SAGE_CARD_HEADER_HEIGHT - SAGE_BORDER_THICKNESS;
    int nBadgeWidth = m_wndRuleBadge.GetContentWidth();
    m_wndRuleBadge.MoveWindow(nRight - nBadgeWidth, rectCard.top + SAGE_BORDER_THICKNESS, nBadgeWidth, nHeaderHeight);
    m_wndTargetTitle.MoveWindow(nLeft, rectCard.top + SAGE_BORDER_THICKNESS, nWidth - nBadgeWidth - SAGE_STATEMENT_HEADER_GAP, nHeaderHeight);

    int nTop = rectCard.top + SAGE_CARD_HEADER_HEIGHT + SAGE_CARD_PADDING;
    int nFieldLeft = nLeft + SAGE_STATEMENT_FIELD_LABEL_WIDTH + SAGE_STATEMENT_FIELD_LABEL_GAP;
    m_wndCompanyLabel.MoveWindow(nLeft, nTop, SAGE_STATEMENT_FIELD_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    m_wndCompany.MoveWindow(nFieldLeft, nTop, nRight - nFieldLeft, SAGE_EDIT_HEIGHT);
    m_wndCompany.ApplyFieldHeight();
    nTop += SAGE_EDIT_HEIGHT + SAGE_CARD_ROW_GAP;
    m_wndProfessorLabel.MoveWindow(nLeft, nTop, SAGE_STATEMENT_FIELD_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    m_wndProfessor.MoveWindow(nFieldLeft, nTop, nRight - nFieldLeft, SAGE_EDIT_HEIGHT);
    m_wndProfessor.ApplyFieldHeight();
    nTop += SAGE_EDIT_HEIGHT + SAGE_CARD_ROW_GAP;
    m_wndTargetCaption.MoveWindow(nLeft, nTop, nWidth, SAGE_STATEMENT_CAPTION_HEIGHT);
    nTop += SAGE_STATEMENT_CAPTION_HEIGHT + SAGE_STATEMENT_CAPTION_GAP;

    int nSummaryTop = rectCard.bottom - SAGE_CARD_PADDING - SAGE_STATEMENT_SUMMARY_HEIGHT;
    int nSummaryWidth = m_wndTargetSummary.GetContentWidth();
    m_wndTargetSummary.MoveWindow(nLeft, nSummaryTop, nSummaryWidth, SAGE_STATEMENT_SUMMARY_HEIGHT);
    int nNoteLeft = nLeft + nSummaryWidth + SAGE_CARD_PADDING;
    m_wndTargetNote.MoveWindow(nNoteLeft, nSummaryTop + (SAGE_STATEMENT_SUMMARY_HEIGHT - SAGE_STATEMENT_NOTE_HEIGHT) / 2,
                               (nRight > nNoteLeft) ? nRight - nNoteLeft : 0, SAGE_STATEMENT_NOTE_HEIGHT);
    CRect rectTable(nLeft, nTop, nRight, nSummaryTop - SAGE_CARD_ROW_GAP);
    ConfigureTargetGrid(rectTable.Width());
    m_wndTargetGrid.MoveWindow(rectTable);
    m_wndTargetState.MoveWindow(rectTable);
    m_wndTargetState.Invalidate();
}

void SageStatementPanel::LayoutBoardCard(const CRect& rectCard) {
    int nLeft = rectCard.left + SAGE_CARD_PADDING;
    int nRight = rectCard.right - SAGE_CARD_PADDING;
    int nWidth = nRight - nLeft;
    int nHeaderHeight = SAGE_CARD_HEADER_HEIGHT - SAGE_BORDER_THICKNESS;
    CString strTitle;
    m_wndBoardTitle.GetWindowText(strTitle);
    int nTitleWidth = MeasureText(strTitle, SAGE_FONT_HEADER);
    m_wndBoardTitle.MoveWindow(nLeft, rectCard.top + SAGE_BORDER_THICKNESS, nTitleWidth, nHeaderHeight);
    int nCaptionLeft = nLeft + nTitleWidth + SAGE_STATEMENT_HEADER_GAP;
    int nAddWidth = MeasureText(SAGE_UI_STATEMENT_ADD_SHEET, SAGE_FONT_LIST) + SAGE_ICON_ADD_SIZE + SAGE_ICON_TEXT_GAP
        + SAGE_STATEMENT_ADD_SHEET_PAD * 2;
    BOOL bShowAdd = (m_nState == SAGE_STATEMENT_VIEW_READY && !m_board.GetTargets().empty()) ? TRUE : FALSE;
    m_wndAddSheetBtn.MoveWindow(nRight - nAddWidth, rectCard.top + (SAGE_CARD_HEADER_HEIGHT - SAGE_STATEMENT_ADD_SHEET_HEIGHT) / 2,
                                nAddWidth, SAGE_STATEMENT_ADD_SHEET_HEIGHT);
    m_wndAddSheetBtn.ShowWindow(bShowAdd ? SW_SHOW : SW_HIDE);
    int nCaptionRight = bShowAdd ? nRight - nAddWidth - SAGE_STATEMENT_HEADER_GAP : nRight;
    BOOL bDone = (m_nState == SAGE_STATEMENT_VIEW_DONE) ? TRUE : FALSE;
    int nSummaryWidth = bDone ? m_wndResultSummary.GetContentWidth() : 0;
    m_wndResultSummary.MoveWindow(nRight - nSummaryWidth, rectCard.top + SAGE_BORDER_THICKNESS, nSummaryWidth, nHeaderHeight);
    m_wndBoardCaption.MoveWindow(nCaptionLeft, rectCard.top + SAGE_BORDER_THICKNESS,
                                 (nCaptionRight > nCaptionLeft) ? nCaptionRight - nCaptionLeft : 0,
                                 nHeaderHeight);

    m_nBottomBarTop = bDone ? rectCard.bottom : rectCard.bottom - SAGE_STATEMENT_BOTTOM_BAR_HEIGHT;
    LayoutBottomBar(rectCard);

    int nBodyTop = rectCard.top + SAGE_CARD_HEADER_HEIGHT + SAGE_CARD_PADDING;
    CRect rectBody(rectCard.left + SAGE_BORDER_THICKNESS, nBodyTop, rectCard.right - SAGE_BORDER_THICKNESS, m_nBottomBarTop);
    m_wndBoardState.MoveWindow(rectBody);
    m_wndBoardState.Invalidate();

    int nTop = nBodyTop;
    if (m_nState == SAGE_STATEMENT_VIEW_SAVING || bDone) {
        m_wndStatusCard.MoveWindow(nLeft, nTop, nWidth, SAGE_STATEMENT_RESULT_CARD_HEIGHT);
        nTop += SAGE_STATEMENT_RESULT_CARD_HEIGHT + SAGE_STATEMENT_RULE_BAR_PAD_BOTTOM;
    } else {
        m_wndRuleBar.MoveWindow(nLeft, nTop, nWidth, SAGE_STATEMENT_RULE_BAR_HEIGHT);
        nTop += SAGE_STATEMENT_RULE_BAR_HEIGHT + SAGE_STATEMENT_RULE_BAR_PAD_BOTTOM;
    }
    m_wndBoard.Layout(CRect(rectCard.left + SAGE_BORDER_THICKNESS, nTop, rectCard.right - SAGE_BORDER_THICKNESS, m_nBottomBarTop));

    int nNoteTop = rectCard.bottom - SAGE_CARD_PADDING - SAGE_STATEMENT_RESULT_NOTE_HEIGHT;
    m_wndResultNote.MoveWindow(nLeft, nNoteTop, nWidth, SAGE_STATEMENT_RESULT_NOTE_HEIGHT);
    CRect rectResult(nLeft, nTop, nRight, nNoteTop - SAGE_CARD_ROW_GAP);
    ConfigureResultGrid(rectResult.Width());
    m_wndResultGrid.MoveWindow(rectResult);
}

void SageStatementPanel::LayoutBottomBar(const CRect& rectCard) {
    int nLeft = rectCard.left + SAGE_CARD_PADDING;
    int nRight = rectCard.right - SAGE_CARD_PADDING;
    int nCenter = m_nBottomBarTop + SAGE_STATEMENT_BOTTOM_BAR_HEIGHT / 2;
    int nFieldTop = nCenter - SAGE_EDIT_HEIGHT / 2;
    m_wndFolderLabel.MoveWindow(nLeft, nFieldTop, SAGE_STATEMENT_FIELD_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    int nX = nLeft + SAGE_STATEMENT_FIELD_LABEL_WIDTH + SAGE_STATEMENT_CONTROL_GAP;
    m_wndFolder.MoveWindow(nX, nFieldTop, SAGE_STATEMENT_FOLDER_BOX_WIDTH, SAGE_EDIT_HEIGHT);
    m_wndFolder.ApplyTextInset();
    nX += SAGE_STATEMENT_FOLDER_BOX_WIDTH + SAGE_STATEMENT_CONTROL_GAP;
    m_wndFolderBtn.MoveWindow(nX, nFieldTop, SAGE_STATEMENT_FOLDER_BUTTON_WIDTH, SAGE_BUTTON_HEIGHT);
    nX += SAGE_STATEMENT_FOLDER_BUTTON_WIDTH + SAGE_CARD_PADDING;

    CString strSave;
    m_wndSaveBtn.GetWindowText(strSave);
    int nSaveWidth = MeasureText(strSave, SAGE_FONT_CONTENT) + SAGE_STATEMENT_BUTTON_PAD * 2;
    int nSaveLeft = nRight - nSaveWidth;
    m_wndSaveBtn.MoveWindow(nSaveLeft, nCenter - SAGE_CARD_ACTION_BUTTON_HEIGHT / 2, nSaveWidth, SAGE_CARD_ACTION_BUTTON_HEIGHT);
    int nTextWidth = (nSaveLeft - SAGE_STATEMENT_CONTROL_GAP > nX) ? nSaveLeft - SAGE_STATEMENT_CONTROL_GAP - nX : 0;
    m_wndSaveCaption.MoveWindow(nX, nFieldTop, nTextWidth, SAGE_EDIT_HEIGHT);
    m_wndSaveError.MoveWindow(nX, nFieldTop, nTextWidth, SAGE_EDIT_HEIGHT);
}

BOOL SageStatementPanel::OnEraseBkgnd(CDC* pDC) {
    CRect rectClient;
    GetClientRect(&rectClient);
    pDC->FillSolidRect(rectClient, SAGE_COLOR_APP_BACKGROUND);
    CBrush brushBorder(SAGE_COLOR_BORDER);
    for (const CRect* pCard : { &m_rectTargetCard, &m_rectBoardCard }) {
        if (pCard->IsRectEmpty())
            continue;
        pDC->FillSolidRect(pCard, SAGE_COLOR_PANEL);
        pDC->FrameRect(pCard, &brushBorder);
        pDC->FillSolidRect(pCard->left + SAGE_BORDER_THICKNESS, pCard->top + SAGE_CARD_HEADER_HEIGHT,
                           pCard->Width() - SAGE_BORDER_THICKNESS * 2, SAGE_BORDER_THICKNESS, SAGE_COLOR_LIST_GRID);
    }
    if (!m_rectBoardCard.IsRectEmpty() && m_nBottomBarTop < m_rectBoardCard.bottom)
        pDC->FillSolidRect(m_rectBoardCard.left + SAGE_BORDER_THICKNESS, m_nBottomBarTop,
                           m_rectBoardCard.Width() - SAGE_BORDER_THICKNESS * 2, SAGE_BORDER_THICKNESS, SAGE_COLOR_LIST_GRID);
    return TRUE;
}

HBRUSH SageStatementPanel::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    HBRUSH hBrush = CWnd::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)) || pWnd->IsKindOf(RUNTIME_CLASS(CSageEdit)))
        return hBrush;
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    pDC->SetBkColor(SAGE_COLOR_PANEL);
    return SageUiResources::GetBrush(SAGE_BG_PANEL);
}

void SageStatementPanel::MarkDataChanged() {
    m_bActivated = FALSE;
}

void SageStatementPanel::Activate() {
    if (m_bActivated)
        return;
    m_bActivated = TRUE;
    m_loader.SubmitLoadCustomers(GetSafeHwnd());
}

BOOL SageStatementPanel::IsBusy() const {
    return m_loader.IsBusy();
}

LRESULT SageStatementPanel::OnCustomersLoaded(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    SageStatementCustomersResult* pResult = reinterpret_cast<SageStatementCustomersResult*>(lParam);
    if (pResult == NULL)
        return 0;
    if (!pResult->bSuccess) {
        m_wndTargetState.SetContent(SAGE_UI_STATEMENT_ERROR_TITLE, pResult->strError);
        delete pResult;
        SetViewState(SAGE_STATEMENT_VIEW_ERROR);
        return 0;
    }
    m_arrCustomers = pResult->arrCustomers;
    delete pResult;
    FillCompanies();
    return 0;
}

void SageStatementPanel::FillCompanies() {
    m_wndCompany.ResetContent();
    CString strLast;
    for (size_t i = 0; i < m_arrCustomers.size(); ++i) {
        if (i > 0 && m_arrCustomers[i].strCompany == strLast)
            continue;
        strLast = m_arrCustomers[i].strCompany;
        m_wndCompany.AddString(strLast);
    }
    m_wndCompany.SetCurSel(-1);
    m_wndProfessor.ResetContent();
    m_wndProfessor.EnableWindow(FALSE);
}

void SageStatementPanel::FillProfessors(const CString& strCompany) {
    m_wndProfessor.ResetContent();
    for (size_t i = 0; i < m_arrCustomers.size(); ++i) {
        if (m_arrCustomers[i].strCompany != strCompany)
            continue;
        LPCWSTR pszText = m_arrCustomers[i].strProfessor.IsEmpty() ? SAGE_UI_STATEMENT_NO_PROFESSOR
                                                                   : m_arrCustomers[i].strProfessor.GetString();
        int nIndex = m_wndProfessor.AddString(pszText);
        m_wndProfessor.SetItemData(nIndex, static_cast<DWORD_PTR>(i));
    }
    m_wndProfessor.SetCurSel(-1);
    m_wndProfessor.EnableWindow(m_wndProfessor.GetCount() > 0 ? TRUE : FALSE);
}

CString SageStatementPanel::GetComboText(const CSageComboBox& wndCombo) const {
    CString strText;
    int nSel = wndCombo.GetCurSel();
    if (nSel != CB_ERR)
        wndCombo.GetLBText(nSel, strText);
    return strText;
}

void SageStatementPanel::SelectComboText(CSageComboBox& wndCombo, const CString& strText) {
    int nIndex = strText.IsEmpty() ? CB_ERR : wndCombo.FindStringExact(-1, strText);
    wndCombo.SetCurSel(nIndex);
}

BOOL SageStatementPanel::FindSplitRule(const CString& strCompany, const CString& strProfessor) const {
    for (const SageCustomerRuleDto& customer : m_arrCustomers) {
        if (customer.strCompany == strCompany && customer.strProfessor == strProfessor)
            return customer.bSplitRule;
    }
    return FALSE;
}

BOOL SageStatementPanel::ConfirmDiscard(LPCWSTR pszMessage) {
    if (m_nState != SAGE_STATEMENT_VIEW_READY || !m_board.IsDirty())
        return TRUE;
    return ShowSageConfirmBox(pszMessage, SAGE_UI_STATEMENT_LEAVE_ACCEPT, SAGE_UI_STATEMENT_LEAVE_REJECT, this);
}

void SageStatementPanel::OnCompanyChanged() {
    CString strCompany = GetComboText(m_wndCompany);
    if (strCompany == m_strCompany)
        return;
    if (IsBusy() || !ConfirmDiscard(SAGE_UI_STATEMENT_LEAVE_CUSTOMER)) {
        SelectComboText(m_wndCompany, m_strCompany);
        return;
    }
    m_strCompany = strCompany;
    m_strProfessor.Empty();
    FillProfessors(strCompany);
    m_board.Clear();
    SetViewState(SAGE_STATEMENT_VIEW_EMPTY);
    NotifyStatus(SAGE_UI_READY);
    if (m_wndProfessor.GetCount() == 1) {
        m_wndProfessor.SetCurSel(0);
        OnProfessorChanged();
    }
}

void SageStatementPanel::OnProfessorChanged() {
    int nSel = m_wndProfessor.GetCurSel();
    if (nSel == CB_ERR)
        return;
    size_t nCustomer = static_cast<size_t>(m_wndProfessor.GetItemData(nSel));
    if (nCustomer >= m_arrCustomers.size())
        return;
    CString strProfessor = m_arrCustomers[nCustomer].strProfessor;
    if (strProfessor == m_strProfessor && m_nState != SAGE_STATEMENT_VIEW_EMPTY)
        return;
    if (IsBusy() || !ConfirmDiscard(SAGE_UI_STATEMENT_LEAVE_CUSTOMER)) {
        CString strShown = m_strProfessor.IsEmpty() ? CString(SAGE_UI_STATEMENT_NO_PROFESSOR) : m_strProfessor;
        SelectComboText(m_wndProfessor, (m_nState == SAGE_STATEMENT_VIEW_EMPTY) ? CString() : strShown);
        return;
    }
    m_strProfessor = strProfessor;
    StartLoadTargets(FALSE);
}

void SageStatementPanel::StartLoadTargets(BOOL bKeepResult) {
    m_bKeepResultOnLoad = bKeepResult;
    m_bLoadingTargets = TRUE;
    if (!bKeepResult)
        SetViewState(SAGE_STATEMENT_VIEW_LOADING);
    if (!m_loader.SubmitLoadTargets(GetSafeHwnd(), m_strCompany, m_strProfessor)) {
        m_bLoadingTargets = FALSE;
        if (!bKeepResult)
            SetViewState(SAGE_STATEMENT_VIEW_ERROR);
    }
}

LRESULT SageStatementPanel::OnTargetsLoaded(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    SageStatementTargetsResult* pResult = reinterpret_cast<SageStatementTargetsResult*>(lParam);
    if (pResult == NULL)
        return 0;
    m_bLoadingTargets = FALSE;
    if (pResult->strCompany != m_strCompany || pResult->strProfessor != m_strProfessor) {
        delete pResult;
        return 0;
    }
    if (!pResult->bSuccess) {
        m_wndTargetState.SetContent(SAGE_UI_STATEMENT_ERROR_TITLE, pResult->strError);
        delete pResult;
        SetViewState(SAGE_STATEMENT_VIEW_ERROR);
        return 0;
    }
    m_customer = pResult->customer;
    m_nMissingValueCount = pResult->targets.m_nMissingValueCount;
    m_strToday = SageIsoDate::Today();
    m_board.Start(pResult->targets.m_arrItems, FindSplitRule(m_strCompany, m_strProfessor), m_strToday);
    int nTargetCount = static_cast<int>(pResult->targets.m_arrItems.size());
    delete pResult;
    if (m_bKeepResultOnLoad) {
        m_bKeepResultOnLoad = FALSE;
        SetViewState(SAGE_STATEMENT_VIEW_DONE);
        return 0;
    }
    SetViewState(SAGE_STATEMENT_VIEW_READY);
    CString strStatus;
    strStatus.Format(SAGE_UI_STATEMENT_STATUS_LOADED_FORMAT, m_strCompany.GetString(), m_strProfessor.GetString(), nTargetCount);
    NotifyStatus(strStatus);
    if (m_board.NeedsSplitQuestion())
        AskSplit();
    return 0;
}

void SageStatementPanel::AskSplit() {
    SageStatementBoardCheckDto check;
    m_board.BuildCheck(check);
    CString strMessage;
    strMessage.Format(SAGE_UI_STATEMENT_SPLIT_ASK_FORMAT, m_strCompany.GetString(), m_strProfessor.GetString(),
                      m_board.GetIncludedCount(), SageLedgerFormatter::FormatMoney(check.m_nTotal).GetString());
    int nChoice = ShowSageChoiceBox(strMessage, SAGE_UI_STATEMENT_SPLIT_ACCEPT, SAGE_UI_STATEMENT_SPLIT_REJECT, this);
    if (nChoice != IDCANCEL)
        return;
    m_strProfessor.Empty();
    m_wndProfessor.SetCurSel(-1);
    m_board.Clear();
    SetViewState(SAGE_STATEMENT_VIEW_EMPTY);
    NotifyStatus(SAGE_UI_READY);
}

LRESULT SageStatementPanel::OnGridCellClicked(WPARAM wParam, LPARAM lParam) {
    int nRow = static_cast<int>(wParam);
    int nColumn = static_cast<int>(lParam);
    HWND hFocus = ::GetFocus();
    if (hFocus == m_wndResultGrid.GetSafeHwnd()) {
        if (nColumn == SAGE_STATEMENT_RESULT_COL_OPEN && nRow >= 0 && nRow < static_cast<int>(m_arrResultFiles.size()) &&
            m_arrResultFiles[nRow].m_bSaved)
            ::ShellExecuteW(GetSafeHwnd(), SAGE_STATEMENT_OPEN_VERB, m_arrResultFiles[nRow].m_strFilePath, NULL, NULL, SW_SHOWNORMAL);
        return 0;
    }
    if (hFocus != m_wndTargetGrid.GetSafeHwnd() || nColumn != SAGE_STATEMENT_TARGET_COL_CHECK)
        return 0;
    if (m_nState != SAGE_STATEMENT_VIEW_READY && m_nState != SAGE_STATEMENT_VIEW_DONE)
        return 0;
    m_board.SetIncluded(nRow, m_board.IsIncluded(nRow) ? FALSE : TRUE);
    if (m_nState == SAGE_STATEMENT_VIEW_DONE)
        SetViewState(SAGE_STATEMENT_VIEW_READY);
    else
        RefreshBoard();
    return 0;
}

LRESULT SageStatementPanel::OnGridSortRequested(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    if (::GetFocus() != m_wndTargetGrid.GetSafeHwnd() || static_cast<int>(wParam) != SAGE_STATEMENT_TARGET_COL_CHECK)
        return 0;
    if (m_nState != SAGE_STATEMENT_VIEW_READY && m_nState != SAGE_STATEMENT_VIEW_DONE)
        return 0;
    m_board.SetAllIncluded(m_board.AreAllIncluded() ? FALSE : TRUE);
    if (m_nState == SAGE_STATEMENT_VIEW_DONE)
        SetViewState(SAGE_STATEMENT_VIEW_READY);
    else
        RefreshBoard();
    return 0;
}

void SageStatementPanel::OnAddSheet() {
    if (m_nState != SAGE_STATEMENT_VIEW_READY)
        return;
    m_board.AddSheet();
    RefreshBoard();
}

LRESULT SageStatementPanel::OnSheetDeleteRequested(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    if (m_nState != SAGE_STATEMENT_VIEW_READY)
        return 0;
    if (m_board.RemoveEmptySheet(static_cast<int>(wParam)))
        RefreshBoard();
    return 0;
}

LRESULT SageStatementPanel::OnMoveRequested(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    const SageStatementMoveRequest* pRequest = reinterpret_cast<const SageStatementMoveRequest*>(lParam);
    if (pRequest == NULL || m_nState != SAGE_STATEMENT_VIEW_READY)
        return 0;
    int nSheet = pRequest->nSheet;
    int nLine = pRequest->nLine;
    CPoint ptAnchor = pRequest->ptAnchor;
    const std::vector<SageStatementBoardSheetDto>& arrSheets = m_board.GetSheets();
    if (nSheet < 0 || nSheet >= static_cast<int>(arrSheets.size()) || nLine < 0 ||
        nLine >= static_cast<int>(arrSheets[nSheet].m_arrLines.size()))
        return 0;
    SageStatementBoardCheckDto check;
    m_board.BuildCheck(check);
    std::vector<SagePopupMenuItem> arrItems;
    SagePopupMenuItem header;
    header.nKind = SAGE_POPUP_MENU_HEADER;
    header.strText = SAGE_UI_STATEMENT_MOVE_HEADER;
    arrItems.push_back(header);
    for (int i = 0; i < static_cast<int>(arrSheets.size()); ++i) {
        if (i == nSheet)
            continue;
        SagePopupMenuItem item;
        item.nIcon = SAGE_POPUP_ICON_ARROW;
        item.strText.Format(SAGE_UI_STATEMENT_MOVE_TO_FORMAT, i + 1);
        item.strValue = SageLedgerFormatter::FormatMoney(check.m_arrSheets[i].m_nTotal);
        item.nCommand = ID_SAGE_STATEMENT_MOVE_TO_FIRST + static_cast<UINT>(i);
        arrItems.push_back(item);
    }
    SagePopupMenuItem separator;
    separator.nKind = SAGE_POPUP_MENU_SEPARATOR;
    arrItems.push_back(separator);
    SagePopupMenuItem newSheet;
    newSheet.nIcon = SAGE_POPUP_ICON_ADD;
    newSheet.strText = SAGE_UI_STATEMENT_MOVE_NEW_SHEET;
    newSheet.nCommand = ID_SAGE_STATEMENT_MOVE_NEW_SHEET;
    arrItems.push_back(newSheet);
    if (arrSheets[nSheet].m_arrLines[nLine].m_nQuantity > SAGE_STATEMENT_MIN_SPLIT_QUANTITY) {
        SagePopupMenuItem split;
        split.nIcon = SAGE_POPUP_ICON_SPLIT;
        split.strText = SAGE_UI_STATEMENT_MOVE_SPLIT;
        split.nCommand = ID_SAGE_STATEMENT_MOVE_SPLIT;
        arrItems.push_back(split);
    }
    CSagePopupMenu menu;
    UINT nCommand = menu.Track(this, ptAnchor, arrItems);
    if (nCommand == ID_SAGE_STATEMENT_MOVE_SPLIT) {
        OpenSplitDialog(nSheet, nLine);
        return 0;
    }
    if (nCommand == ID_SAGE_STATEMENT_MOVE_NEW_SHEET)
        m_board.MoveLine(nSheet, nLine, static_cast<int>(arrSheets.size()));
    else if (nCommand >= ID_SAGE_STATEMENT_MOVE_TO_FIRST)
        m_board.MoveLine(nSheet, nLine, static_cast<int>(nCommand - ID_SAGE_STATEMENT_MOVE_TO_FIRST));
    else
        return 0;
    RefreshBoard();
    return 0;
}

void SageStatementPanel::OpenSplitDialog(int nSheet, int nLine) {
    SageStatementSplitDlg dlg(m_board, nSheet, nLine, this);
    if (dlg.DoModal() != IDOK)
        return;
    if (m_board.SplitLine(nSheet, nLine, dlg.GetQuantity(), dlg.GetTargetSheet()))
        RefreshBoard();
}

LRESULT SageStatementPanel::OnSheetDateChanged(WPARAM wParam, LPARAM lParam) {
    LPCWSTR pszDate = reinterpret_cast<LPCWSTR>(lParam);
    if (pszDate == NULL || m_nState != SAGE_STATEMENT_VIEW_READY)
        return 0;
    m_board.SetSheetDate(static_cast<int>(wParam), pszDate);
    RefreshBoard();
    return 0;
}

void SageStatementPanel::SetViewState(SageStatementViewState nState) {
    m_nState = nState;
    BOOL bHasBoard = (nState == SAGE_STATEMENT_VIEW_READY || nState == SAGE_STATEMENT_VIEW_SAVING) ? TRUE : FALSE;
    BOOL bHasTargets = (bHasBoard || nState == SAGE_STATEMENT_VIEW_DONE) ? TRUE : FALSE;
    BOOL bDone = (nState == SAGE_STATEMENT_VIEW_DONE) ? TRUE : FALSE;

    if (nState == SAGE_STATEMENT_VIEW_EMPTY)
        m_wndTargetState.SetContent(SAGE_UI_STATEMENT_EMPTY_TITLE, SAGE_UI_STATEMENT_EMPTY_DESC);
    else if (nState == SAGE_STATEMENT_VIEW_LOADING)
        m_wndTargetState.SetContent(SAGE_UI_STATEMENT_LOADING_TITLE, SAGE_UI_STATEMENT_LOADING_DESC);
    else if (bHasTargets && m_board.GetTargets().empty())
        m_wndTargetState.SetContent(SAGE_UI_STATEMENT_NO_TARGET_TITLE, SAGE_UI_STATEMENT_NO_TARGET_DESC);
    BOOL bTargetRows = (bHasTargets && !m_board.GetTargets().empty()) ? TRUE : FALSE;
    m_wndTargetGrid.SetRowCount(bTargetRows ? static_cast<int>(m_board.GetTargets().size()) : 0);
    m_wndTargetGrid.ClearSelection();
    m_wndTargetGrid.ShowWindow(bTargetRows ? SW_SHOW : SW_HIDE);
    m_wndTargetState.ShowWindow(bTargetRows ? SW_HIDE : SW_SHOW);
    m_wndTargetState.Invalidate();

    if (bHasTargets) {
        BOOL bRuleOn = m_board.IsSplitRuleEnabled();
        m_wndRuleBadge.SetBadge(bRuleOn ? SAGE_UI_STATEMENT_RULE_ON : SAGE_UI_STATEMENT_RULE_OFF, SAGE_COLOR_LIST_HEADER,
                                SAGE_COLOR_LIST_HEADER_BORDER, bRuleOn ? SAGE_COLOR_PRIMARY : SAGE_COLOR_TEXT_MUTED);
    }
    m_wndRuleBadge.ShowWindow(bHasTargets ? SW_SHOW : SW_HIDE);

    BOOL bBoardRows = (bHasBoard && !m_board.GetTargets().empty()) ? TRUE : FALSE;
    m_wndBoardState.SetContent(SAGE_UI_STATEMENT_BOARD_EMPTY_TITLE, SAGE_UI_STATEMENT_BOARD_EMPTY_DESC);
    m_wndBoardState.ShowWindow((bBoardRows || bDone) ? SW_HIDE : SW_SHOW);
    m_wndBoardState.Invalidate();
    m_wndRuleBar.ShowWindow((bBoardRows && nState == SAGE_STATEMENT_VIEW_READY) ? SW_SHOW : SW_HIDE);
    m_wndBoard.ShowWindow(bBoardRows ? SW_SHOW : SW_HIDE);
    m_wndBoard.SetEditable((nState == SAGE_STATEMENT_VIEW_READY) ? TRUE : FALSE);
    if (!bBoardRows)
        m_wndBoard.Clear();
    m_wndStatusCard.ShowWindow((nState == SAGE_STATEMENT_VIEW_SAVING || bDone) ? SW_SHOW : SW_HIDE);
    m_wndResultSummary.ShowWindow(bDone ? SW_SHOW : SW_HIDE);
    m_wndResultGrid.ShowWindow(bDone ? SW_SHOW : SW_HIDE);
    m_wndResultNote.ShowWindow(bDone ? SW_SHOW : SW_HIDE);
    m_wndBoardTitle.SetWindowText(bDone ? SAGE_UI_STATEMENT_RESULT_TITLE : SAGE_UI_STATEMENT_BOARD_TITLE);
    for (CWnd* pWnd : { static_cast<CWnd*>(&m_wndFolderLabel), static_cast<CWnd*>(&m_wndFolder), static_cast<CWnd*>(&m_wndFolderBtn),
                        static_cast<CWnd*>(&m_wndSaveCaption), static_cast<CWnd*>(&m_wndSaveBtn) })
        pWnd->ShowWindow(bDone ? SW_HIDE : SW_SHOW);
    if (bDone)
        m_wndSaveError.ShowWindow(SW_HIDE);
    m_wndFolderBtn.EnableWindow((nState == SAGE_STATEMENT_VIEW_SAVING) ? FALSE : TRUE);
    m_wndCompany.EnableWindow((nState == SAGE_STATEMENT_VIEW_SAVING) ? FALSE : TRUE);
    m_wndProfessor.EnableWindow((nState != SAGE_STATEMENT_VIEW_SAVING && m_wndProfessor.GetCount() > 0) ? TRUE : FALSE);

    RefreshBoard();
    if (!m_rectLayout.IsRectEmpty())
        Layout(m_rectLayout);
}

void SageStatementPanel::RefreshBoard() {
    SageStatementBoardCheckDto check;
    m_board.BuildCheck(check);
    if (m_nState == SAGE_STATEMENT_VIEW_READY || m_nState == SAGE_STATEMENT_VIEW_SAVING) {
        if (!m_board.GetTargets().empty())
            m_wndBoard.ShowBoard(m_board, check);
    }
    m_wndTargetGrid.SetHeaderChecked(m_board.AreAllIncluded());
    m_wndTargetGrid.Invalidate();
    UpdateTargetSummary();
    UpdateRuleBar(check);
    UpdateBoardHeader(check);
    UpdateSaveBar(check);
}

void SageStatementPanel::UpdateTargetSummary() {
    BOOL bHasTargets = (m_nState == SAGE_STATEMENT_VIEW_READY || m_nState == SAGE_STATEMENT_VIEW_SAVING ||
                        m_nState == SAGE_STATEMENT_VIEW_DONE) ? TRUE : FALSE;
    SageMoney nTotal = 0;
    for (int i = 0; i < static_cast<int>(m_board.GetTargets().size()); ++i) {
        if (m_board.IsIncluded(i))
            nTotal += SageStatementBoard::CalcLineTotal(m_board.GetTargets()[i]);
    }
    if (m_nState == SAGE_STATEMENT_VIEW_READY || m_nState == SAGE_STATEMENT_VIEW_SAVING) {
        SageStatementBoardCheckDto check;
        m_board.BuildCheck(check);
        nTotal = check.m_nTotal;
    }
    m_wndTargetSummary.SetItems(BuildSummaryItems(SAGE_UI_STATEMENT_SUMMARY_ITEMS, bHasTargets ? m_board.GetIncludedCount() : 0,
                                                  SAGE_UI_STATEMENT_SUMMARY_ITEMS_UNIT, bHasTargets ? nTotal : 0));
    CString strNote;
    int nLeftOut = bHasTargets ? m_board.GetLeftOutOverLimitCount() : 0;
    if (nLeftOut > 0)
        strNote.Format(SAGE_UI_STATEMENT_LEFT_OUT_FORMAT, nLeftOut);
    if (bHasTargets && m_nMissingValueCount > 0) {
        CString strMissing;
        strMissing.Format(SAGE_UI_STATEMENT_MISSING_FORMAT, m_nMissingValueCount);
        if (!strNote.IsEmpty())
            strNote += SAGE_UI_STATEMENT_NOTE_SEPARATOR;
        strNote += strMissing;
    }
    if (strNote.IsEmpty()) {
        m_wndTargetNote.ClearMessage();
        m_wndTargetNote.ShowWindow(SW_HIDE);
    } else {
        m_wndTargetNote.SetMessage(strNote, SAGE_INLINE_WARNING);
        m_wndTargetNote.ShowWindow(SW_SHOW);
    }
}

void SageStatementPanel::UpdateRuleBar(const SageStatementBoardCheckDto& check) {
    struct RuleSpec {
        LPCWSTR pszLabel;
        int nWeight;
        int nCount;
        BOOL bForbidden;
        BOOL bApplied;
    };
    const RuleSpec arrSpecs[] = {
        { SAGE_UI_STATEMENT_RULE_OVER_LIMIT, SAGE_STATEMENT_RULE_WEIGHT_OVER_LIMIT, check.m_nOverLimitSheets, TRUE, check.m_bRulesApplied },
        { SAGE_UI_STATEMENT_RULE_SAME_TOTAL, SAGE_STATEMENT_RULE_WEIGHT_SAME_TOTAL, check.m_nSameTotalSheets, TRUE, check.m_bRulesApplied },
        { SAGE_UI_STATEMENT_RULE_UNIT_PRICE, SAGE_STATEMENT_RULE_WEIGHT_UNIT_PRICE, check.m_nUnitPriceSheets, TRUE, check.m_bRulesApplied },
        { SAGE_UI_STATEMENT_RULE_LINES, SAGE_STATEMENT_RULE_WEIGHT_LINES, check.m_nLinesOverSheets, TRUE, TRUE },
        { SAGE_UI_STATEMENT_RULE_TARGET, SAGE_STATEMENT_RULE_WEIGHT_TARGET, check.m_nOutsideTargetSheets, FALSE, check.m_bRulesApplied },
    };
    std::vector<SageRuleCheckItem> arrItems;
    for (const RuleSpec& spec : arrSpecs) {
        SageRuleCheckItem item;
        item.strLabel = spec.pszLabel;
        item.nWeight = spec.nWeight;
        if (!spec.bApplied) {
            item.nState = SAGE_RULE_CHECK_OFF;
            item.strStatus = SAGE_UI_STATEMENT_RULE_NOT_APPLIED;
        } else if (!spec.bForbidden) {
            item.nState = SAGE_RULE_CHECK_INFO;
            item.strStatus.Format(SAGE_UI_STATEMENT_RULE_COUNT_FORMAT, spec.nCount);
        } else if (spec.nCount > 0) {
            item.nState = SAGE_RULE_CHECK_FAIL;
            item.strStatus.Format(SAGE_UI_STATEMENT_RULE_FAIL_FORMAT, spec.nCount);
        } else {
            item.nState = SAGE_RULE_CHECK_PASS;
            item.strStatus = SAGE_UI_STATEMENT_RULE_PASS;
        }
        arrItems.push_back(item);
    }
    m_wndRuleBar.SetItems(arrItems);
}

void SageStatementPanel::UpdateBoardHeader(const SageStatementBoardCheckDto& check) {
    CString strCaption;
    if (m_nState == SAGE_STATEMENT_VIEW_READY || m_nState == SAGE_STATEMENT_VIEW_SAVING)
        strCaption.Format(SAGE_UI_STATEMENT_BOARD_CAPTION_FORMAT, static_cast<int>(m_board.GetSheets().size()),
                          SageLedgerFormatter::FormatMoney(check.m_nTotal).GetString());
    m_wndBoardCaption.SetWindowText((m_nState == SAGE_STATEMENT_VIEW_DONE) ? CString() : strCaption);
    m_wndBoardCaption.Invalidate();
    m_wndBoardTitle.Invalidate();
}

void SageStatementPanel::UpdateSaveBar(const SageStatementBoardCheckDto& check) {
    int nSheets = (m_nState == SAGE_STATEMENT_VIEW_READY || m_nState == SAGE_STATEMENT_VIEW_SAVING)
        ? static_cast<int>(m_board.GetSheets().size()) : 0;
    CString strSave = SAGE_UI_STATEMENT_SAVE;
    if (nSheets > 0)
        strSave.Format(SAGE_UI_STATEMENT_SAVE_FORMAT, nSheets);
    m_wndSaveBtn.SetWindowText(strSave);
    CString strCaption;
    if (nSheets > 0)
        strCaption.Format(SAGE_UI_STATEMENT_SAVE_CAPTION_FORMAT, nSheets);
    m_wndSaveCaption.SetWindowText(strCaption);
    m_wndSaveCaption.Invalidate();

    BOOL bNamesReady = SageStatementDocument::HasCustomerNames(m_customer);
    if (m_nState == SAGE_STATEMENT_VIEW_READY && !bNamesReady)
        m_wndSaveError.SetMessage(SAGE_UI_STATEMENT_NAMES_MISSING, SAGE_INLINE_ERROR);
    else if (m_wndSaveError.HasMessage() && bNamesReady && !m_strFolder.IsEmpty())
        m_wndSaveError.ClearMessage();
    BOOL bShowError = (m_nState == SAGE_STATEMENT_VIEW_READY && m_wndSaveError.HasMessage()) ? TRUE : FALSE;
    m_wndSaveError.ShowWindow(bShowError ? SW_SHOW : SW_HIDE);
    if (m_nState != SAGE_STATEMENT_VIEW_DONE)
        m_wndSaveCaption.ShowWindow(bShowError ? SW_HIDE : SW_SHOW);
    m_wndSaveBtn.EnableWindow((m_nState == SAGE_STATEMENT_VIEW_READY && check.m_bCanSave && bNamesReady) ? TRUE : FALSE);
    m_wndSaveBtn.Invalidate();
    if (!m_rectBoardCard.IsRectEmpty())
        LayoutBottomBar(m_rectBoardCard);
}

void SageStatementPanel::OnChooseFolder() {
    IFileOpenDialog* pDialog = NULL;
    if (FAILED(::CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pDialog))) || pDialog == NULL)
        return;
    DWORD dwOptions = 0;
    pDialog->GetOptions(&dwOptions);
    pDialog->SetOptions(dwOptions | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    pDialog->SetTitle(SAGE_UI_STATEMENT_FOLDER_DIALOG_TITLE);
    if (SUCCEEDED(pDialog->Show(GetSafeHwnd()))) {
        IShellItem* pItem = NULL;
        if (SUCCEEDED(pDialog->GetResult(&pItem)) && pItem != NULL) {
            PWSTR pszPath = NULL;
            if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszPath)) && pszPath != NULL) {
                m_strFolder = pszPath;
                ::CoTaskMemFree(pszPath);
            }
            pItem->Release();
        }
    }
    pDialog->Release();
    m_wndFolder.SetWindowText(m_strFolder);
    RefreshBoard();
}

void SageStatementPanel::OnSave() {
    SageStatementBoardCheckDto check;
    m_board.BuildCheck(check);
    if (m_nState != SAGE_STATEMENT_VIEW_READY || !check.m_bCanSave)
        return;
    if (m_strFolder.IsEmpty()) {
        m_wndSaveError.SetMessage(SAGE_UI_STATEMENT_NEED_FOLDER, SAGE_INLINE_ERROR);
        RefreshBoard();
        return;
    }
    SageStatementPublishRequestDto request;
    request.m_customer = m_customer;
    request.m_strFolder = m_strFolder;
    m_board.BuildDocuments(request.m_arrDocuments);
    m_arrResultLineCounts.clear();
    for (const SageStatementDocumentDto& document : request.m_arrDocuments)
        m_arrResultLineCounts.push_back(static_cast<int>(document.m_arrLines.size()));
    if (!m_loader.SubmitPublish(GetSafeHwnd(), request))
        return;
    CString strRunning;
    strRunning.Format(SAGE_UI_STATEMENT_SAVING_FORMAT, 0, static_cast<int>(request.m_arrDocuments.size()));
    m_wndStatusCard.SetRunning(strRunning);
    m_wndStatusCard.SetProgressPercent(0);
    NotifyStatus(strRunning);
    SetViewState(SAGE_STATEMENT_VIEW_SAVING);
}

LRESULT SageStatementPanel::OnPublishProgress(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    SageStatementPublishProgress* pProgress = reinterpret_cast<SageStatementPublishProgress*>(lParam);
    if (pProgress == NULL)
        return 0;
    if (m_nState == SAGE_STATEMENT_VIEW_SAVING && pProgress->nFileCount > 0) {
        CString strRunning;
        strRunning.Format(SAGE_UI_STATEMENT_SAVING_FORMAT, pProgress->nFileIndex + 1, pProgress->nFileCount);
        m_wndStatusCard.SetRunning(strRunning);
        m_wndStatusCard.SetProgressPercent(pProgress->nFileIndex * SAGE_STATEMENT_PERCENT_FULL / pProgress->nFileCount);
        NotifyStatus(strRunning);
    }
    delete pProgress;
    return 0;
}

LRESULT SageStatementPanel::OnPublished(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    SageStatementPublishedResult* pResult = reinterpret_cast<SageStatementPublishedResult*>(lParam);
    if (pResult == NULL)
        return 0;
    ShowPublishResult(*pResult);
    delete pResult;
    return 0;
}

void SageStatementPanel::ShowPublishResult(const SageStatementPublishedResult& published) {
    m_arrResultFiles = published.result.m_arrFiles;
    int nSaved = 0;
    SageMoney nTotal = 0;
    for (const SageStatementFileResultDto& file : m_arrResultFiles) {
        if (!file.m_bSaved)
            continue;
        ++nSaved;
        nTotal += file.m_nTotal;
    }
    int nFiles = static_cast<int>(m_arrResultFiles.size());
    CString strTitle;
    if (!published.bSuccess)
        strTitle = published.strError;
    else if (nSaved == nFiles)
        strTitle.Format(SAGE_UI_STATEMENT_RESULT_SUCCESS_FORMAT, nSaved);
    else
        strTitle.Format(SAGE_UI_STATEMENT_RESULT_PARTIAL_FORMAT, nFiles, nFiles - nSaved);
    CString strDetail;
    strDetail.Format(SAGE_UI_STATEMENT_RESULT_DETAIL_FORMAT, published.strFolder.GetString());
    m_wndStatusCard.SetResult((published.bSuccess && nSaved == nFiles) ? TRUE : FALSE, strTitle, (nSaved > 0) ? strDetail : CString());
    m_wndResultSummary.SetItems(BuildSummaryItems(SAGE_UI_STATEMENT_RESULT_FILES, nSaved, SAGE_UI_STATEMENT_RESULT_FILES_UNIT, nTotal));
    m_nResultColumnsWidth = 0;
    m_wndResultGrid.ClearSelection();
    m_wndResultGrid.SetRowCount(nFiles);
    CString strStatus;
    strStatus.Format(SAGE_UI_STATEMENT_STATUS_DONE_FORMAT, nSaved);
    NotifyStatus(strStatus);
    SetViewState(SAGE_STATEMENT_VIEW_DONE);
    StartLoadTargets(TRUE);
}

BOOL SageStatementPanel::RequestLeave(DWORD_PTR nTarget, BOOL bClosing) {
    UNREFERENCED_PARAMETER(nTarget);
    if (m_nState == SAGE_STATEMENT_VIEW_SAVING)
        return FALSE;
    return ConfirmDiscard(bClosing ? SAGE_UI_STATEMENT_LEAVE_CLOSE : SAGE_UI_STATEMENT_LEAVE_SCREEN);
}

void SageStatementPanel::OnOpenFolder() {
    if (!m_strFolder.IsEmpty())
        ::ShellExecuteW(GetSafeHwnd(), SAGE_STATEMENT_OPEN_VERB, m_strFolder, NULL, NULL, SW_SHOWNORMAL);
}

void SageStatementPanel::NotifyStatus(const CString& strStatus) {
    CWnd* pParent = GetParent();
    if (pParent == NULL || !::IsWindow(pParent->GetSafeHwnd()))
        return;
    pParent->SendMessage(WM_SAGE_WORKSPACE_STATUS, 0, reinterpret_cast<LPARAM>(strStatus.GetString()));
}
