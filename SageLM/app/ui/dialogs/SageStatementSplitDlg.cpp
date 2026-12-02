#include "pch.h"
#include "app/ui/dialogs/SageStatementSplitDlg.h"
#include "app/ui/statement/SageStatementViewDefine.h"
#include "app/ui/drawing/SageUiResources.h"
#include "app/core/ledger/SageLedgerFormatter.h"

namespace {

enum SageStatementSplitColumn
{
    SAGE_STATEMENT_SPLIT_COL_RADIO,
    SAGE_STATEMENT_SPLIT_COL_SHEET,
    SAGE_STATEMENT_SPLIT_COL_NOW,
    SAGE_STATEMENT_SPLIT_COL_AFTER,
    SAGE_STATEMENT_SPLIT_COL_BADGE,
    SAGE_STATEMENT_SPLIT_COL_COUNT
};

SageGridColumnSpec MakeColumn(LPCWSTR pszLabel, int nWidth, UINT nAlign) {
    SageGridColumnSpec column;
    column.pszLabel = pszLabel;
    column.nWidth = nWidth;
    column.nAlign = nAlign;
    return column;
}

SageGridBadgeStyle MakeBadgeStyle(COLORREF clrBackground, COLORREF clrBorder, COLORREF clrText) {
    SageGridBadgeStyle style;
    style.clrBackground = clrBackground;
    style.clrBorder = clrBorder;
    style.clrText = clrText;
    return style;
}

BOOL HasViolation(const SageStatementBoardCheckDto& check) {
    return (check.m_nOverLimitSheets > 0 || check.m_nSameTotalSheets > 0 || check.m_nUnitPriceSheets > 0 ||
            check.m_nLinesOverSheets > 0) ? TRUE : FALSE;
}

}

BEGIN_MESSAGE_MAP(SageStatementSplitDlg, SageFramelessDialog)
    ON_WM_CTLCOLOR()
    ON_EN_CHANGE(ID_SAGE_STATEMENT_SPLIT_QUANTITY, &SageStatementSplitDlg::OnQuantityChanged)
    ON_MESSAGE(WM_SAGE_GRID_CELL_CLICKED, &SageStatementSplitDlg::OnGridCellClicked)
END_MESSAGE_MAP()

SageStatementSplitDlg::SageStatementSplitDlg(const SageStatementBoard& board, int nSheetIndex, int nLineIndex, CWnd* pParent)
    : SageFramelessDialog(pParent)
    , m_board(board)
    , m_nSheetIndex(nSheetIndex)
    , m_nLineIndex(nLineIndex)
    , m_nQuantity(SAGE_STATEMENT_MIN_SPLIT_QUANTITY)
    , m_nTargetSheet(SAGE_STATEMENT_NO_INDEX) {
    int nSheetCount = static_cast<int>(board.GetSheets().size());
    m_nTargetSheet = (nSheetCount - 1 != nSheetIndex) ? nSheetCount - 1 : nSheetCount;
}

INT_PTR SageStatementSplitDlg::DoModal() {
    BYTE* pTemplate = BuildFramelessTemplate(SAGE_UI_STATEMENT_SPLIT_TITLE, SAGE_MSGBOX_TEMPLATE_CX, SAGE_MSGBOX_TEMPLATE_CY);
    InitModalIndirect(reinterpret_cast<DLGTEMPLATE*>(pTemplate), m_pDlgParent);
    INT_PTR nResult = CDialog::DoModal();
    delete[] pTemplate;
    return nResult;
}

int SageStatementSplitDlg::GetQuantity() const {
    return m_nQuantity;
}

int SageStatementSplitDlg::GetTargetSheet() const {
    return m_nTargetSheet;
}

int SageStatementSplitDlg::GetMaxQuantity() const {
    return m_board.GetSheets()[m_nSheetIndex].m_arrLines[m_nLineIndex].m_nQuantity - SAGE_STATEMENT_MIN_SPLIT_QUANTITY;
}

BOOL SageStatementSplitDlg::OnInitDialog() {
    CDialog::OnInitDialog();
    SetWindowText(SAGE_UI_STATEMENT_SPLIT_TITLE);
    m_brushBackground.CreateSolidBrush(SAGE_COLOR_PANEL);
    CreateCaptionBar(SAGE_UI_STATEMENT_SPLIT_TITLE);
    CreateControls();
    UpdatePreview();
    SizeFramelessClient(SAGE_STATEMENT_SPLIT_DIALOG_WIDTH, LayoutControls());
    m_wndQuantity.SetFocus();
    m_wndQuantity.SetSel(0, -1);
    return FALSE;
}

void SageStatementSplitDlg::CreateControls() {
    CRect r(0, 0, 0, 0);
    CFont* pFont = SageUiResources::GetFont(SAGE_FONT_CONTENT);
    const SageStatementItemDto& line = m_board.GetSheets()[m_nSheetIndex].m_arrLines[m_nLineIndex];
    CString strDetail;
    strDetail.Format(SAGE_UI_STATEMENT_SPLIT_DETAIL_FORMAT, line.m_strOrderNo.GetString(),
                     SageLedgerFormatter::FormatMoney(line.m_nUnitPrice).GetString(), m_nSheetIndex + 1, line.m_nQuantity,
                     line.m_strUnit.GetString(), m_board.GetTargetQuantity(line.m_nOrderItemId), line.m_strUnit.GetString());
    m_wndName.Create(line.m_strItemName, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_ENDELLIPSIS | SS_NOPREFIX, r, this);
    m_wndName.SetFontRole(SAGE_FONT_CONTENT_SEMIBOLD);
    m_wndDetail.Create(strDetail, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_ENDELLIPSIS | SS_NOPREFIX, r, this);
    m_wndDetail.SetFontRole(SAGE_FONT_CAPTION);
    m_wndDetail.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndQuantityLabel.Create(SAGE_UI_STATEMENT_SPLIT_QUANTITY_LABEL, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
    m_wndTargetLabel.Create(SAGE_UI_STATEMENT_SPLIT_TARGET_LABEL, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
    for (CSageLabel* pLabel : { &m_wndQuantityLabel, &m_wndTargetLabel }) {
        pLabel->SetFontRole(SAGE_FONT_CONTENT);
        pLabel->SetTextColorRole(SAGE_TEXT_MUTED);
    }
    m_wndQuantity.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | ES_CENTER | ES_NUMBER, r, this,
                         ID_SAGE_STATEMENT_SPLIT_QUANTITY);
    m_wndQuantity.SetFont(pFont);
    CString strQuantity;
    strQuantity.Format(SAGE_UI_NUMBER_FORMAT, static_cast<__int64>(SAGE_STATEMENT_MIN_SPLIT_QUANTITY));
    m_wndQuantity.SetWindowText(strQuantity);
    m_wndUnit.Create(line.m_strUnit, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndUnit.SetFontRole(SAGE_FONT_CONTENT);
    m_wndUnit.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndLeft.Create(L"", WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndLeft.SetFontRole(SAGE_FONT_LIST);
    m_wndLeft.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndSource.Create(L"", WS_CHILD | WS_VISIBLE | SS_RIGHT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndSource.SetFontRole(SAGE_FONT_CAPTION);
    m_wndSource.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndSourceBadge.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this);
    m_wndSourceBadge.SetCornerRadius(SAGE_BADGE_RADIUS * 2);
    for (CSageLabel* pLabel : { &m_wndName, &m_wndDetail, &m_wndQuantityLabel, &m_wndTargetLabel, &m_wndUnit, &m_wndLeft, &m_wndSource })
        pLabel->SetBackgroundRole(SAGE_BG_PANEL);

    m_wndGrid.Create(this, ID_SAGE_STATEMENT_SPLIT_GRID);
    m_wndGrid.SetGroupRowVisible(FALSE);
    m_wndGrid.SetOutlineVisible(TRUE);
    m_wndGrid.SetDataSource(this);
    m_wndGrid.SetBadgeStyle(SAGE_STATEMENT_BADGE_STYLE_SUCCESS, MakeBadgeStyle(SAGE_COLOR_BADGE_BG_SUCCESS,
        SAGE_COLOR_STATUS_CARD_BORDER_SUCCESS, SAGE_COLOR_STATUS_CARD_TEXT_SUCCESS));
    m_wndGrid.SetBadgeStyle(SAGE_STATEMENT_BADGE_STYLE_NEUTRAL, MakeBadgeStyle(SAGE_COLOR_LIST_HEADER,
        SAGE_COLOR_LIST_HEADER_BORDER, SAGE_COLOR_TEXT_MUTED));
    m_wndGrid.SetBadgeStyle(SAGE_STATEMENT_BADGE_STYLE_ERROR, MakeBadgeStyle(SAGE_COLOR_STATUS_BG_ERROR,
        SAGE_COLOR_DANGER_BORDER, SAGE_COLOR_INLINE_ERROR_TEXT));
    m_wndStatus.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this);
    m_wndStatus.SetBackgroundRole(SAGE_BG_PANEL);
    m_wndCancelBtn.Create(SAGE_UI_STATEMENT_SPLIT_CANCEL, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, r, this, IDCANCEL);
    m_wndCancelBtn.SetVariant(SAGE_BUTTON_SECONDARY);
    m_wndSplitBtn.Create(SAGE_UI_STATEMENT_SPLIT_CONFIRM, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, r, this, IDOK);
    m_wndSplitBtn.SetVariant(SAGE_BUTTON_PRIMARY);
    m_wndCancelBtn.SetFont(pFont);
    m_wndSplitBtn.SetFont(pFont);
}

void SageStatementSplitDlg::ConfigureGrid(int nWidth) {
    int nBadgeWidth = nWidth - SAGE_BORDER_THICKNESS * 2 - SAGE_SCROLLBAR_THICKNESS - SAGE_STATEMENT_COL_SPLIT_RADIO_WIDTH
        - SAGE_STATEMENT_COL_SPLIT_SHEET_WIDTH - SAGE_STATEMENT_COL_SPLIT_AMOUNT_WIDTH * 2;
    if (nBadgeWidth < SAGE_STATEMENT_COL_SPLIT_BADGE_MIN_WIDTH)
        nBadgeWidth = SAGE_STATEMENT_COL_SPLIT_BADGE_MIN_WIDTH;
    std::vector<SageGridColumnSpec> arrColumns(SAGE_STATEMENT_SPLIT_COL_COUNT);
    arrColumns[SAGE_STATEMENT_SPLIT_COL_RADIO] = MakeColumn(L"", SAGE_STATEMENT_COL_SPLIT_RADIO_WIDTH, DT_CENTER);
    arrColumns[SAGE_STATEMENT_SPLIT_COL_SHEET] = MakeColumn(SAGE_UI_STATEMENT_SPLIT_COL_SHEET, SAGE_STATEMENT_COL_SPLIT_SHEET_WIDTH, DT_LEFT);
    arrColumns[SAGE_STATEMENT_SPLIT_COL_NOW] = MakeColumn(SAGE_UI_STATEMENT_SPLIT_COL_NOW, SAGE_STATEMENT_COL_SPLIT_AMOUNT_WIDTH, DT_RIGHT);
    arrColumns[SAGE_STATEMENT_SPLIT_COL_AFTER] = MakeColumn(SAGE_UI_STATEMENT_SPLIT_COL_AFTER, SAGE_STATEMENT_COL_SPLIT_AMOUNT_WIDTH, DT_RIGHT);
    arrColumns[SAGE_STATEMENT_SPLIT_COL_BADGE] = MakeColumn(L"", nBadgeWidth, DT_RIGHT);
    m_wndGrid.SetColumns(arrColumns, std::vector<CString>(), 0);
    m_wndGrid.SetRowCount(static_cast<int>(m_arrRows.size()));
}

int SageStatementSplitDlg::LayoutControls() {
    int nLeft = SAGE_MARGIN;
    int nRight = SAGE_STATEMENT_SPLIT_DIALOG_WIDTH - SAGE_MARGIN;
    int nWidth = nRight - nLeft;
    int nTop = GetContentTop() + SAGE_STATEMENT_SPLIT_CONTENT_TOP;
    m_wndName.MoveWindow(nLeft, nTop, nWidth, SAGE_STATEMENT_SPLIT_NAME_HEIGHT);
    nTop += SAGE_STATEMENT_SPLIT_NAME_HEIGHT;
    m_wndDetail.MoveWindow(nLeft, nTop, nWidth, SAGE_STATEMENT_SPLIT_DETAIL_HEIGHT);
    nTop += SAGE_STATEMENT_SPLIT_DETAIL_HEIGHT + SAGE_STATEMENT_SPLIT_ROW_GAP;

    int nX = nLeft;
    m_wndQuantityLabel.MoveWindow(nX, nTop, SAGE_STATEMENT_SPLIT_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    nX += SAGE_STATEMENT_SPLIT_LABEL_WIDTH + SAGE_STATEMENT_SPLIT_BUTTON_GAP;
    m_wndQuantity.MoveWindow(nX, nTop, SAGE_STATEMENT_SPLIT_QUANTITY_WIDTH, SAGE_EDIT_HEIGHT);
    m_wndQuantity.ApplyTextInset();
    nX += SAGE_STATEMENT_SPLIT_QUANTITY_WIDTH + SAGE_STATEMENT_SPLIT_BUTTON_GAP;
    CString strUnit;
    m_wndUnit.GetWindowText(strUnit);
    CClientDC dc(this);
    CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    int nUnitWidth = dc.GetTextExtent(strUnit).cx;
    dc.SelectObject(pOldFont);
    m_wndUnit.MoveWindow(nX, nTop, nUnitWidth, SAGE_EDIT_HEIGHT);
    nX += nUnitWidth + SAGE_STATEMENT_SPLIT_BUTTON_GAP * 2;
    m_wndLeft.MoveWindow(nX, nTop, nRight - nX, SAGE_EDIT_HEIGHT);
    nTop += SAGE_EDIT_HEIGHT + SAGE_STATEMENT_SPLIT_ROW_GAP;

    m_wndTargetLabel.MoveWindow(nLeft, nTop, SAGE_STATEMENT_SPLIT_LABEL_WIDTH, SAGE_BADGE_HEIGHT);
    int nBadgeWidth = m_wndSourceBadge.GetContentWidth();
    m_wndSourceBadge.MoveWindow(nRight - nBadgeWidth, nTop, nBadgeWidth, SAGE_BADGE_HEIGHT);
    int nSourceLeft = nLeft + SAGE_STATEMENT_SPLIT_LABEL_WIDTH;
    m_wndSource.MoveWindow(nSourceLeft, nTop, nRight - nBadgeWidth - SAGE_STATEMENT_SPLIT_BUTTON_GAP - nSourceLeft, SAGE_BADGE_HEIGHT);
    nTop += SAGE_BADGE_HEIGHT + SAGE_STATEMENT_SPLIT_TABLE_GAP;

    int nVisibleRows = static_cast<int>(m_arrRows.size());
    if (nVisibleRows > SAGE_STATEMENT_SPLIT_MAX_VISIBLE_ROWS)
        nVisibleRows = SAGE_STATEMENT_SPLIT_MAX_VISIBLE_ROWS;
    ConfigureGrid(nWidth);
    m_wndGrid.SetScrollBarsVisible((static_cast<int>(m_arrRows.size()) > SAGE_STATEMENT_SPLIT_MAX_VISIBLE_ROWS) ? TRUE : FALSE);
    int nGridHeight = m_wndGrid.CalcHeightForRows(nVisibleRows) + SAGE_BORDER_THICKNESS * 2;
    m_wndGrid.MoveWindow(nLeft, nTop, nWidth, nGridHeight);
    nTop += nGridHeight + SAGE_STATEMENT_SPLIT_ROW_GAP;
    m_wndStatus.MoveWindow(nLeft, nTop, nWidth, SAGE_STATEMENT_SPLIT_STATUS_HEIGHT);
    nTop += SAGE_STATEMENT_SPLIT_STATUS_HEIGHT + SAGE_STATEMENT_SPLIT_ROW_GAP;

    m_wndSplitBtn.MoveWindow(nRight - SAGE_STATEMENT_SPLIT_BUTTON_WIDTH, nTop, SAGE_STATEMENT_SPLIT_BUTTON_WIDTH, SAGE_BUTTON_HEIGHT);
    m_wndCancelBtn.MoveWindow(nRight - SAGE_STATEMENT_SPLIT_BUTTON_WIDTH * 2 - SAGE_STATEMENT_SPLIT_BUTTON_GAP, nTop,
                              SAGE_STATEMENT_SPLIT_BUTTON_WIDTH, SAGE_BUTTON_HEIGHT);
    return nTop + SAGE_BUTTON_HEIGHT + SAGE_MARGIN;
}

BOOL SageStatementSplitDlg::ReadQuantity(int& nQuantity) const {
    CString strText;
    m_wndQuantity.GetWindowText(strText);
    strText.Trim();
    if (strText.IsEmpty())
        return FALSE;
    nQuantity = _wtoi(strText);
    return (nQuantity >= SAGE_STATEMENT_MIN_SPLIT_QUANTITY && nQuantity <= GetMaxQuantity()) ? TRUE : FALSE;
}

void SageStatementSplitDlg::ApplyBadge(const SageStatementSheetStateDto& state, BOOL bNewSheet, CString& strBadge, int& nStyle) const {
    nStyle = SAGE_STATEMENT_BADGE_STYLE_NEUTRAL;
    if (state.m_bOverLimit) {
        strBadge = SAGE_UI_STATEMENT_BADGE_OVER_LIMIT;
        nStyle = SAGE_STATEMENT_BADGE_STYLE_ERROR;
    } else if (state.m_nSameTotalSheet != SAGE_STATEMENT_NO_INDEX) {
        strBadge.Format(SAGE_UI_STATEMENT_BADGE_SAME_TOTAL_FORMAT, state.m_nSameTotalSheet + 1);
        nStyle = SAGE_STATEMENT_BADGE_STYLE_ERROR;
    } else if (bNewSheet) {
        strBadge = SAGE_UI_STATEMENT_BADGE_NEW;
    } else if (state.m_nBadge == SAGE_STATEMENT_BADGE_TARGET) {
        strBadge = SAGE_UI_STATEMENT_BADGE_TARGET;
        nStyle = SAGE_STATEMENT_BADGE_STYLE_SUCCESS;
    } else if (state.m_nBadge == SAGE_STATEMENT_BADGE_OUTSIDE) {
        strBadge = SAGE_UI_STATEMENT_BADGE_TARGET_OUTSIDE;
    } else if (state.m_nBadge == SAGE_STATEMENT_BADGE_REMAINDER) {
        strBadge = SAGE_UI_STATEMENT_BADGE_REMAINDER;
    } else if (state.m_nBadge == SAGE_STATEMENT_BADGE_EMPTY) {
        strBadge = SAGE_UI_STATEMENT_BADGE_EMPTY;
    } else {
        strBadge.Empty();
    }
}

void SageStatementSplitDlg::UpdatePreview() {
    SageStatementBoardCheckDto nowCheck;
    m_board.BuildCheck(nowCheck);
    int nQuantity = 0;
    BOOL bValid = ReadQuantity(nQuantity);
    int nSheetCount = static_cast<int>(m_board.GetSheets().size());
    m_arrRows.clear();
    BOOL bSelectedViolation = FALSE;
    SageStatementBoardCheckDto selectedCheck;
    BOOL bHasSelected = FALSE;
    for (int nSheet = 0; nSheet <= nSheetCount; ++nSheet) {
        if (nSheet == m_nSheetIndex)
            continue;
        SageStatementSplitRow row;
        row.nSheet = nSheet;
        row.bNewSheet = (nSheet == nSheetCount) ? TRUE : FALSE;
        row.nNowTotal = row.bNewSheet ? 0 : nowCheck.m_arrSheets[nSheet].m_nTotal;
        SageStatementBoardCheckDto preview;
        if (bValid && m_board.PreviewSplit(m_nSheetIndex, m_nLineIndex, nQuantity, nSheet, preview)) {
            row.bHasAfter = TRUE;
            row.nAfterTotal = preview.m_arrSheets[nSheet].m_nTotal;
            ApplyBadge(preview.m_arrSheets[nSheet], row.bNewSheet, row.strBadge, row.nBadgeStyle);
            if (nSheet == m_nTargetSheet) {
                selectedCheck = preview;
                bHasSelected = TRUE;
                bSelectedViolation = HasViolation(preview);
            }
        }
        m_arrRows.push_back(row);
    }

    CString strLeft;
    const SageStatementItemDto& line = m_board.GetSheets()[m_nSheetIndex].m_arrLines[m_nLineIndex];
    if (bValid)
        strLeft.Format(SAGE_UI_STATEMENT_SPLIT_LEFT_FORMAT, m_nSheetIndex + 1, line.m_nQuantity - nQuantity, line.m_strUnit.GetString(),
                       GetMaxQuantity());
    else
        strLeft.Format(SAGE_UI_STATEMENT_SPLIT_QUANTITY_BAD_FORMAT, GetMaxQuantity());
    m_wndLeft.SetWindowText(strLeft);
    m_wndLeft.Invalidate();
    m_wndQuantity.SetState(bValid ? SAGE_EDIT_NORMAL : SAGE_EDIT_ERROR);

    CString strSource;
    CString strBadge;
    int nStyle = SAGE_STATEMENT_BADGE_STYLE_NEUTRAL;
    if (bHasSelected) {
        const SageStatementSheetStateDto& source = selectedCheck.m_arrSheets[m_nSheetIndex];
        strSource.Format(SAGE_UI_STATEMENT_SPLIT_SOURCE_FORMAT, m_nSheetIndex + 1,
                         SageLedgerFormatter::FormatMoney(nowCheck.m_arrSheets[m_nSheetIndex].m_nTotal).GetString(),
                         SageLedgerFormatter::FormatMoney(source.m_nTotal).GetString());
        ApplyBadge(source, FALSE, strBadge, nStyle);
    }
    m_wndSource.SetWindowText(strSource);
    m_wndSource.Invalidate();
    COLORREF clrBack = SAGE_COLOR_LIST_HEADER;
    COLORREF clrBorder = SAGE_COLOR_LIST_HEADER_BORDER;
    COLORREF clrText = SAGE_COLOR_TEXT_MUTED;
    if (nStyle == SAGE_STATEMENT_BADGE_STYLE_ERROR) {
        clrBack = SAGE_COLOR_STATUS_BG_ERROR;
        clrBorder = SAGE_COLOR_DANGER_BORDER;
        clrText = SAGE_COLOR_INLINE_ERROR_TEXT;
    } else if (nStyle == SAGE_STATEMENT_BADGE_STYLE_SUCCESS) {
        clrBack = SAGE_COLOR_BADGE_BG_SUCCESS;
        clrBorder = SAGE_COLOR_STATUS_CARD_BORDER_SUCCESS;
        clrText = SAGE_COLOR_STATUS_CARD_TEXT_SUCCESS;
    }
    m_wndSourceBadge.SetBadge(strBadge, clrBack, clrBorder, clrText);

    if (!bHasSelected)
        m_wndStatus.ClearMessage();
    else if (bSelectedViolation)
        m_wndStatus.SetMessage(SAGE_UI_STATEMENT_SPLIT_RULES_BAD, SAGE_INLINE_ERROR);
    else
        m_wndStatus.SetMessage(SAGE_UI_STATEMENT_SPLIT_RULES_OK, SAGE_INLINE_SUCCESS);
    m_wndSplitBtn.EnableWindow(bHasSelected ? TRUE : FALSE);
    m_wndGrid.SetRowCount(static_cast<int>(m_arrRows.size()));
    m_wndGrid.Invalidate();
}

BOOL SageStatementSplitDlg::FindCell(int nRow, int nColumn, SageGridCell& cell) const {
    if (nRow < 0 || nRow >= static_cast<int>(m_arrRows.size()))
        return FALSE;
    const SageStatementSplitRow& row = m_arrRows[nRow];
    switch (nColumn) {
    case SAGE_STATEMENT_SPLIT_COL_RADIO:
        cell.nStyle = SAGE_GRID_CELL_RADIO;
        cell.bChecked = (row.nSheet == m_nTargetSheet) ? TRUE : FALSE;
        return TRUE;
    case SAGE_STATEMENT_SPLIT_COL_SHEET:
        if (row.bNewSheet)
            cell.strText.Format(SAGE_UI_STATEMENT_SPLIT_NEW_SHEET_FORMAT, row.nSheet + 1);
        else
            cell.strText.Format(SAGE_UI_STATEMENT_SHEET_TITLE_FORMAT, row.nSheet + 1);
        return TRUE;
    case SAGE_STATEMENT_SPLIT_COL_NOW:
        if (row.bNewSheet) {
            cell.nStyle = SAGE_GRID_CELL_EMPTY_MARK;
            return TRUE;
        }
        cell.strText = SageLedgerFormatter::FormatMoney(row.nNowTotal);
        return TRUE;
    case SAGE_STATEMENT_SPLIT_COL_AFTER:
        if (!row.bHasAfter) {
            cell.nStyle = SAGE_GRID_CELL_EMPTY_MARK;
            return TRUE;
        }
        cell.strText = SageLedgerFormatter::FormatMoney(row.nAfterTotal);
        return TRUE;
    case SAGE_STATEMENT_SPLIT_COL_BADGE:
        if (row.strBadge.IsEmpty())
            return FALSE;
        cell.nStyle = SAGE_GRID_CELL_BADGE;
        cell.nBadge = row.nBadgeStyle;
        cell.strText = row.strBadge;
        return TRUE;
    default:
        return FALSE;
    }
}

void SageStatementSplitDlg::OnQuantityChanged() {
    if (!::IsWindow(m_wndGrid.GetSafeHwnd()))
        return;
    UpdatePreview();
    LayoutControls();
}

LRESULT SageStatementSplitDlg::OnGridCellClicked(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    int nRow = static_cast<int>(wParam);
    if (nRow < 0 || nRow >= static_cast<int>(m_arrRows.size()))
        return 0;
    m_nTargetSheet = m_arrRows[nRow].nSheet;
    UpdatePreview();
    LayoutControls();
    return 0;
}

void SageStatementSplitDlg::OnOK() {
    int nQuantity = 0;
    if (!ReadQuantity(nQuantity))
        return;
    m_nQuantity = nQuantity;
    CDialog::OnOK();
}

HBRUSH SageStatementSplitDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    HBRUSH hBrush = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)) || pWnd->IsKindOf(RUNTIME_CLASS(CSageEdit)))
        return hBrush;
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    pDC->SetBkColor(SAGE_COLOR_PANEL);
    return m_brushBackground;
}
