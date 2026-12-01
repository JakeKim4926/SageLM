#include "pch.h"
#include "app/ui/panels/SageDeliveryPanel.h"
#include "app/ui/dialogs/SageDeliveryPriceDlg.h"
#include "app/ui/dialogs/SageMessageBoxDlg.h"
#include "app/ui/drawing/SageUiResources.h"
#include "app/core/delivery/SageDeliveryPlanner.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "SageDefine.h"

namespace {

enum SageDeliveryCompanyColumn
{
    SAGE_DELIVERY_COMPANY_COL_NAME,
    SAGE_DELIVERY_COMPANY_COL_PROFESSORS,
    SAGE_DELIVERY_COMPANY_COL_ITEMS,
    SAGE_DELIVERY_COMPANY_COL_TOTAL,
    SAGE_DELIVERY_COMPANY_COL_COUNT
};

enum SageDeliveryResultColumn
{
    SAGE_DELIVERY_RESULT_COL_COMPANY,
    SAGE_DELIVERY_RESULT_COL_BLOCKS,
    SAGE_DELIVERY_RESULT_COL_ITEMS,
    SAGE_DELIVERY_RESULT_COL_PAGES,
    SAGE_DELIVERY_RESULT_COL_DATES,
    SAGE_DELIVERY_RESULT_COL_FILE,
    SAGE_DELIVERY_RESULT_COL_STATUS,
    SAGE_DELIVERY_RESULT_COL_COUNT
};

enum SageDeliverySummaryItem
{
    SAGE_DELIVERY_SUMMARY_COMPANY,
    SAGE_DELIVERY_SUMMARY_FILE,
    SAGE_DELIVERY_SUMMARY_TOTAL,
    SAGE_DELIVERY_SUMMARY_COUNT
};

SageGridColumnSpec MakeColumn(LPCWSTR pszLabel, int nWidth, UINT nAlign) {
    SageGridColumnSpec column;
    column.pszLabel = pszLabel;
    column.nWidth = nWidth;
    column.nAlign = nAlign;
    return column;
}

int CountItems(const SageDeliveryFileDto& file) {
    int nCount = 0;
    for (const SageDeliveryBlockDto& block : file.m_arrBlocks)
        nCount += static_cast<int>(block.m_arrItems.size());
    return nCount;
}

int CountPages(const SageDeliveryFileDto& file) {
    int nCount = 0;
    for (const SageDeliveryBlockDto& block : file.m_arrBlocks)
        nCount += SageDeliveryPlanner::CountPages(block);
    return nCount;
}

SageMoney SumTotal(const SageDeliveryFileDto& file) {
    SageMoney nTotal = 0;
    for (const SageDeliveryBlockDto& block : file.m_arrBlocks)
        nTotal += SageDeliveryPlanner::CalcBlockTotal(block);
    return nTotal;
}

CString JoinBlockDates(const SageDeliveryFileDto& file) {
    CString strDates;
    for (size_t i = 0; i < file.m_arrBlocks.size(); ++i) {
        if (i > 0)
            strDates += SAGE_UI_DELIVERY_NOTICE_SEPARATOR;
        strDates += file.m_arrBlocks[i].m_strDate;
    }
    return strDates;
}

CString FindFileName(const CString& strPath) {
    int nSlash = strPath.ReverseFind(SAGE_DELIVERY_PATH_SEPARATOR[0]);
    return (nSlash < 0) ? strPath : strPath.Mid(nSlash + 1);
}

void AppendNoticePart(CString& strNotice, LPCWSTR pszFormat, int nCount) {
    if (nCount <= 0)
        return;
    CString strPart;
    strPart.Format(pszFormat, nCount);
    if (!strNotice.IsEmpty())
        strNotice += SAGE_UI_DELIVERY_NOTICE_SEPARATOR;
    strNotice += strPart;
}

}

SageDeliveryCompanySource::SageDeliveryCompanySource()
    : m_pFiles(NULL) {
}

void SageDeliveryCompanySource::SetFiles(const std::vector<SageDeliveryFileDto>* pFiles) {
    m_pFiles = pFiles;
}

BOOL SageDeliveryCompanySource::FindCell(int nRow, int nColumn, SageGridCell& cell) const {
    if (m_pFiles == NULL || nRow < 0 || nRow >= static_cast<int>(m_pFiles->size()))
        return FALSE;
    const SageDeliveryFileDto& file = (*m_pFiles)[nRow];
    switch (nColumn) {
    case SAGE_DELIVERY_COMPANY_COL_NAME:
        cell.strText = file.m_strCompany;
        return TRUE;
    case SAGE_DELIVERY_COMPANY_COL_PROFESSORS:
        cell.strText.Format(SAGE_UI_DELIVERY_PROFESSOR_COUNT_FORMAT, static_cast<int>(file.m_arrBlocks.size()));
        return TRUE;
    case SAGE_DELIVERY_COMPANY_COL_ITEMS:
        cell.strText = SageLedgerFormatter::FormatInteger(CountItems(file));
        return TRUE;
    case SAGE_DELIVERY_COMPANY_COL_TOTAL:
        cell.strText = SageLedgerFormatter::FormatMoney(SumTotal(file));
        return TRUE;
    default:
        return FALSE;
    }
}

SageDeliveryResultSource::SageDeliveryResultSource()
    : m_pResults(NULL) {
}

void SageDeliveryResultSource::SetResults(const std::vector<SageDeliveryFileResultDto>* pResults) {
    m_pResults = pResults;
}

BOOL SageDeliveryResultSource::FindCell(int nRow, int nColumn, SageGridCell& cell) const {
    if (m_pResults == NULL || nRow < 0 || nRow >= static_cast<int>(m_pResults->size()))
        return FALSE;
    const SageDeliveryFileResultDto& result = (*m_pResults)[nRow];
    switch (nColumn) {
    case SAGE_DELIVERY_RESULT_COL_COMPANY:
        cell.strText = result.m_file.m_strCompany;
        return TRUE;
    case SAGE_DELIVERY_RESULT_COL_BLOCKS:
        cell.strText = SageLedgerFormatter::FormatInteger(static_cast<__int64>(result.m_file.m_arrBlocks.size()));
        return TRUE;
    case SAGE_DELIVERY_RESULT_COL_ITEMS:
        cell.strText = SageLedgerFormatter::FormatInteger(CountItems(result.m_file));
        return TRUE;
    case SAGE_DELIVERY_RESULT_COL_PAGES:
        cell.strText = SageLedgerFormatter::FormatInteger(CountPages(result.m_file));
        return TRUE;
    case SAGE_DELIVERY_RESULT_COL_DATES:
        cell.strText = JoinBlockDates(result.m_file);
        return TRUE;
    case SAGE_DELIVERY_RESULT_COL_FILE:
        cell.strText = FindFileName(result.m_strFilePath);
        return TRUE;
    case SAGE_DELIVERY_RESULT_COL_STATUS:
        if (!result.m_bSaved)
            cell.strText.Format(SAGE_UI_DELIVERY_STATUS_FAILED_FORMAT, static_cast<LPCWSTR>(result.m_strError));
        else if (!result.m_strError.IsEmpty())
            cell.strText.Format(SAGE_UI_DELIVERY_STATUS_WARN_FORMAT, static_cast<LPCWSTR>(result.m_strError));
        else
            cell.strText = SAGE_UI_DELIVERY_STATUS_SAVED;
        return TRUE;
    default:
        return FALSE;
    }
}

BEGIN_MESSAGE_MAP(SageDeliveryPanel, CWnd)
    ON_WM_CREATE()
    ON_WM_DESTROY()
    ON_WM_ERASEBKGND()
    ON_WM_CTLCOLOR()
    ON_MESSAGE(WM_SAGE_DELIVERY_PREPARED, &SageDeliveryPanel::OnPrepared)
    ON_MESSAGE(WM_SAGE_DELIVERY_ISSUED, &SageDeliveryPanel::OnIssued)
    ON_MESSAGE(WM_SAGE_GRID_SELECTION_CHANGED, &SageDeliveryPanel::OnGridSelectionChanged)
    ON_BN_CLICKED(ID_SAGE_DELIVERY_FOLDER_BUTTON, &SageDeliveryPanel::OnChooseFolder)
    ON_BN_CLICKED(ID_SAGE_DELIVERY_CREATE_BUTTON, &SageDeliveryPanel::OnCreateFiles)
    ON_COMMAND(ID_SAGE_DELIVERY_GO_LEDGER_CMD, &SageDeliveryPanel::OnGoLedger)
    ON_COMMAND(ID_SAGE_DELIVERY_OPEN_FOLDER_CMD, &SageDeliveryPanel::OnOpenFolder)
END_MESSAGE_MAP()

SageDeliveryPanel::SageDeliveryPanel()
    : m_nState(SAGE_DELIVERY_VIEW_EMPTY)
    , m_nPreviewCompany(SAGE_GRID_NO_ROW) {
}

BOOL SageDeliveryPanel::Create(CWnd* pParent, UINT nId) {
    CRect rectEmpty(0, 0, 0, 0);
    return CWnd::CreateEx(0, AfxRegisterWndClass(0), NULL, WS_CHILD | WS_CLIPCHILDREN, rectEmpty, pParent, nId);
}

int SageDeliveryPanel::OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;
    CreateCompanyControls();
    CreatePreviewControls();
    ConfigureCompanyGrid();
    ConfigureResultGrid();
    SetViewState(SAGE_DELIVERY_VIEW_EMPTY);
    return 0;
}

void SageDeliveryPanel::OnDestroy() {
    m_loader.WaitForIdle();
    CWnd::OnDestroy();
}

void SageDeliveryPanel::CreateCompanyControls() {
    CRect r(0, 0, 0, 0);
    m_wndCompanyTitle.Create(SAGE_UI_DELIVERY_COMPANY_TITLE, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
    m_wndCompanyCaption.Create(SAGE_UI_DELIVERY_COMPANY_CAPTION, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
    m_wndCompanyGrid.Create(this, ID_SAGE_DELIVERY_COMPANY_GRID);
    m_wndCompanyState.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_DELIVERY_COMPANY_STATE);
    m_wndSummary.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this, ID_SAGE_DELIVERY_SUMMARY);
    m_wndFolderLabel.Create(SAGE_UI_DELIVERY_FOLDER_LABEL, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
    m_wndFolder.Create(WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_READONLY, r, this, ID_SAGE_DELIVERY_FOLDER_EDIT);
    m_wndFolderBtn.Create(SAGE_UI_DELIVERY_FOLDER_BUTTON, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, r, this, ID_SAGE_DELIVERY_FOLDER_BUTTON);
    m_wndInlineError.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this, ID_SAGE_DELIVERY_INLINE_ERROR);
    m_wndCreateBtn.Create(L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, r, this, ID_SAGE_DELIVERY_CREATE_BUTTON);

    m_wndCompanyTitle.SetFontRole(SAGE_FONT_HEADER);
    m_wndCompanyCaption.SetFontRole(SAGE_FONT_CAPTION);
    m_wndCompanyCaption.SetTextColorRole(SAGE_TEXT_SECONDARY);
    m_wndFolderLabel.SetFontRole(SAGE_FONT_CONTENT);
    m_wndFolderLabel.SetTextColorRole(SAGE_TEXT_MUTED);
    for (CSageLabel* pLabel : { &m_wndCompanyTitle, &m_wndCompanyCaption, &m_wndFolderLabel })
        pLabel->SetBackgroundRole(SAGE_BG_PANEL);
    m_wndInlineError.SetBackgroundRole(SAGE_BG_PANEL);
    m_wndFolder.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    m_wndFolder.SetMargins(SAGE_LEDGER_EDIT_TEXT_PAD_X, SAGE_LEDGER_EDIT_TEXT_PAD_X);
    m_wndFolderBtn.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    m_wndFolderBtn.SetVariant(SAGE_BUTTON_SECONDARY);
    m_wndCreateBtn.SetFont(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    m_wndCreateBtn.SetVariant(SAGE_BUTTON_PRIMARY);
}

void SageDeliveryPanel::CreatePreviewControls() {
    CRect r(0, 0, 0, 0);
    m_wndPreviewTitle.Create(SAGE_UI_DELIVERY_PREVIEW_TITLE, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_ENDELLIPSIS | SS_NOPREFIX, r, this);
    m_wndPreviewCaption.Create(L"", WS_CHILD | WS_VISIBLE | SS_RIGHT | SS_CENTERIMAGE | SS_ENDELLIPSIS, r, this);
    m_wndNotice.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_DELIVERY_NOTICE);
    m_wndPreview.Create(this, ID_SAGE_DELIVERY_PREVIEW);
    m_wndPreviewState.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_DELIVERY_PREVIEW_STATE);
    m_wndResultCard.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_DELIVERY_RESULT_CARD);
    m_wndResultCard.SetOpenFolderCommand(ID_SAGE_DELIVERY_OPEN_FOLDER_CMD);
    m_wndResultGrid.Create(this, ID_SAGE_DELIVERY_RESULT_GRID);

    m_wndPreviewTitle.SetFontRole(SAGE_FONT_HEADER);
    m_wndPreviewCaption.SetFontRole(SAGE_FONT_CAPTION);
    m_wndPreviewCaption.SetTextColorRole(SAGE_TEXT_SECONDARY);
    for (CSageLabel* pLabel : { &m_wndPreviewTitle, &m_wndPreviewCaption })
        pLabel->SetBackgroundRole(SAGE_BG_PANEL);
    m_wndNotice.SetBackgroundRole(SAGE_BG_PANEL);
}

void SageDeliveryPanel::ConfigureCompanyGrid() {
    std::vector<SageGridColumnSpec> arrColumns(SAGE_DELIVERY_COMPANY_COL_COUNT);
    arrColumns[SAGE_DELIVERY_COMPANY_COL_NAME] = MakeColumn(SAGE_UI_DELIVERY_COL_COMPANY, SAGE_DELIVERY_COL_COMPANY_WIDTH, DT_LEFT);
    arrColumns[SAGE_DELIVERY_COMPANY_COL_PROFESSORS] = MakeColumn(SAGE_UI_DELIVERY_COL_PROFESSORS, SAGE_DELIVERY_COL_PROFESSORS_WIDTH, DT_RIGHT);
    arrColumns[SAGE_DELIVERY_COMPANY_COL_ITEMS] = MakeColumn(SAGE_UI_DELIVERY_COL_ITEMS, SAGE_DELIVERY_COL_ITEMS_WIDTH, DT_RIGHT);
    arrColumns[SAGE_DELIVERY_COMPANY_COL_TOTAL] = MakeColumn(SAGE_UI_DELIVERY_COL_TOTAL, SAGE_DELIVERY_COL_TOTAL_WIDTH, DT_RIGHT);
    m_wndCompanyGrid.SetGroupRowVisible(FALSE);
    m_wndCompanyGrid.SetOutlineVisible(TRUE);
    m_wndCompanyGrid.SetColumns(arrColumns, std::vector<CString>(), 0);
    m_companySource.SetFiles(&m_prepared.m_arrFiles);
    m_wndCompanyGrid.SetDataSource(&m_companySource);
}

void SageDeliveryPanel::ConfigureResultGrid() {
    std::vector<SageGridColumnSpec> arrColumns(SAGE_DELIVERY_RESULT_COL_COUNT);
    arrColumns[SAGE_DELIVERY_RESULT_COL_COMPANY] = MakeColumn(SAGE_UI_DELIVERY_COL_COMPANY, SAGE_DELIVERY_COL_RESULT_COMPANY_WIDTH, DT_LEFT);
    arrColumns[SAGE_DELIVERY_RESULT_COL_BLOCKS] = MakeColumn(SAGE_UI_DELIVERY_COL_RESULT_BLOCKS, SAGE_DELIVERY_COL_RESULT_BLOCKS_WIDTH, DT_RIGHT);
    arrColumns[SAGE_DELIVERY_RESULT_COL_ITEMS] = MakeColumn(SAGE_UI_DELIVERY_COL_ITEMS, SAGE_DELIVERY_COL_RESULT_ITEMS_WIDTH, DT_RIGHT);
    arrColumns[SAGE_DELIVERY_RESULT_COL_PAGES] = MakeColumn(SAGE_UI_DELIVERY_COL_RESULT_PAGES, SAGE_DELIVERY_COL_RESULT_PAGES_WIDTH, DT_RIGHT);
    arrColumns[SAGE_DELIVERY_RESULT_COL_DATES] = MakeColumn(SAGE_UI_DELIVERY_COL_RESULT_DATES, SAGE_DELIVERY_COL_RESULT_DATES_WIDTH, DT_CENTER);
    arrColumns[SAGE_DELIVERY_RESULT_COL_FILE] = MakeColumn(SAGE_UI_DELIVERY_COL_RESULT_FILE, SAGE_DELIVERY_COL_RESULT_FILE_WIDTH, DT_LEFT);
    arrColumns[SAGE_DELIVERY_RESULT_COL_STATUS] = MakeColumn(SAGE_UI_DELIVERY_COL_RESULT_STATUS, SAGE_DELIVERY_COL_RESULT_STATUS_WIDTH, DT_LEFT);
    m_wndResultGrid.SetGroupRowVisible(FALSE);
    m_wndResultGrid.SetOutlineVisible(TRUE);
    m_wndResultGrid.SetColumns(arrColumns, std::vector<CString>(), 0);
    m_resultSource.SetResults(&m_arrResults);
    m_wndResultGrid.SetDataSource(&m_resultSource);
}

int SageDeliveryPanel::MeasureText(const CString& strText, SageFontRole nRole) {
    CClientDC dc(this);
    CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(nRole));
    int nWidth = dc.GetTextExtent(strText).cx;
    dc.SelectObject(pOldFont);
    return nWidth;
}

void SageDeliveryPanel::Layout(const CRect& rectPanel) {
    m_rectLayout = rectPanel;
    MoveWindow(rectPanel);
    CRect rectClient;
    GetClientRect(&rectClient);
    rectClient.DeflateRect(SAGE_CONTENT_PAD_X, SAGE_CONTENT_PAD_Y);
    m_rectCompanyCard.SetRect(rectClient.left, rectClient.top,
                              rectClient.left + SAGE_DELIVERY_COMPANY_CARD_WIDTH, rectClient.bottom);
    m_rectPreviewCard.SetRect(m_rectCompanyCard.right + SAGE_CARD_GAP, rectClient.top, rectClient.right, rectClient.bottom);
    LayoutCompanyCard(m_rectCompanyCard);
    LayoutPreviewCard(m_rectPreviewCard);
    Invalidate();
}

void SageDeliveryPanel::LayoutStateArea(CSageEmptyState& wndState, const CRect& rectArea) {
    wndState.MoveWindow(rectArea);
    wndState.Invalidate();
}

void SageDeliveryPanel::LayoutCompanyCard(const CRect& rectCard) {
    int nLeft = rectCard.left + SAGE_CARD_PADDING;
    int nRight = rectCard.right - SAGE_CARD_PADDING;
    int nWidth = nRight - nLeft;
    m_wndCompanyTitle.MoveWindow(nLeft, rectCard.top + SAGE_BORDER_THICKNESS, nWidth, SAGE_CARD_HEADER_HEIGHT - SAGE_BORDER_THICKNESS);

    int nTop = rectCard.top + SAGE_CARD_HEADER_HEIGHT + SAGE_CARD_PADDING;
    m_wndCompanyCaption.MoveWindow(nLeft, nTop, nWidth, SAGE_DELIVERY_CAPTION_HEIGHT);
    int nTableTop = nTop + SAGE_DELIVERY_CAPTION_HEIGHT + SAGE_DELIVERY_CAPTION_GAP;

    int nButtonTop = rectCard.bottom - SAGE_CARD_PADDING - SAGE_CARD_ACTION_BUTTON_HEIGHT;
    CString strCreate;
    m_wndCreateBtn.GetWindowText(strCreate);
    int nCreateWidth = MeasureText(strCreate, SAGE_FONT_CONTENT) + SAGE_DELIVERY_BUTTON_PAD * 2;
    m_wndCreateBtn.MoveWindow(nRight - nCreateWidth, nButtonTop, nCreateWidth, SAGE_CARD_ACTION_BUTTON_HEIGHT);
    m_wndInlineError.MoveWindow(nLeft, nButtonTop, nWidth - nCreateWidth - SAGE_DELIVERY_CONTROL_GAP, SAGE_CARD_ACTION_BUTTON_HEIGHT);

    int nFolderTop = nButtonTop - SAGE_CARD_GAP - SAGE_EDIT_HEIGHT;
    m_wndFolderLabel.MoveWindow(nLeft, nFolderTop, SAGE_DELIVERY_FOLDER_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    int nFolderLeft = nLeft + SAGE_DELIVERY_FOLDER_LABEL_WIDTH + SAGE_DELIVERY_FOLDER_LABEL_GAP;
    int nFolderButtonLeft = nRight - SAGE_DELIVERY_FOLDER_BUTTON_WIDTH;
    m_wndFolderBtn.MoveWindow(nFolderButtonLeft, nFolderTop, SAGE_DELIVERY_FOLDER_BUTTON_WIDTH, SAGE_BUTTON_HEIGHT);
    m_rectFolderBox.SetRect(nFolderLeft, nFolderTop, nFolderButtonLeft - SAGE_DELIVERY_CONTROL_GAP, nFolderTop + SAGE_EDIT_HEIGHT);
    CClientDC dc(this);
    CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    TEXTMETRIC tm = {};
    dc.GetTextMetrics(&tm);
    dc.SelectObject(pOldFont);
    CRect rectInner(m_rectFolderBox);
    rectInner.DeflateRect(SAGE_EDIT_BORDER_WIDTH, SAGE_EDIT_BORDER_WIDTH);
    m_wndFolder.MoveWindow(rectInner.left, rectInner.top + (rectInner.Height() - tm.tmHeight) / 2, rectInner.Width(), tm.tmHeight);

    int nSummaryTop = nFolderTop - SAGE_CARD_GAP - SAGE_DELIVERY_BAR_HEIGHT;
    m_wndSummary.MoveWindow(nLeft, nSummaryTop, nWidth, SAGE_DELIVERY_BAR_HEIGHT);
    CRect rectTable(nLeft, nTableTop, nRight, nSummaryTop - SAGE_CARD_ROW_GAP);
    m_wndCompanyGrid.MoveWindow(rectTable);
    LayoutStateArea(m_wndCompanyState, rectTable);
}

void SageDeliveryPanel::LayoutPreviewCard(const CRect& rectCard) {
    int nLeft = rectCard.left + SAGE_CARD_PADDING;
    int nRight = rectCard.right - SAGE_CARD_PADDING;
    int nWidth = nRight - nLeft;
    CString strTitle;
    m_wndPreviewTitle.GetWindowText(strTitle);
    int nTitleWidth = MeasureText(strTitle, SAGE_FONT_HEADER);
    if (nTitleWidth > nWidth)
        nTitleWidth = nWidth;
    m_wndPreviewTitle.MoveWindow(nLeft, rectCard.top + SAGE_BORDER_THICKNESS, nTitleWidth, SAGE_CARD_HEADER_HEIGHT - SAGE_BORDER_THICKNESS);
    int nCaptionLeft = nLeft + nTitleWidth + SAGE_CARD_PADDING;
    m_wndPreviewCaption.MoveWindow(nCaptionLeft, rectCard.top + SAGE_BORDER_THICKNESS, (nRight > nCaptionLeft) ? nRight - nCaptionLeft : 0,
                                   SAGE_CARD_HEADER_HEIGHT - SAGE_BORDER_THICKNESS);

    int nTop = rectCard.top + SAGE_CARD_HEADER_HEIGHT + SAGE_CARD_PADDING;
    int nBottom = rectCard.bottom - SAGE_CARD_PADDING;
    CRect rectBody(nLeft, nTop, nRight, nBottom);
    LayoutStateArea(m_wndPreviewState, rectBody);

    if (m_wndNotice.HasMessage()) {
        m_wndNotice.MoveWindow(nLeft, nTop, nWidth, SAGE_DELIVERY_NOTICE_HEIGHT);
        nTop += SAGE_DELIVERY_NOTICE_HEIGHT + SAGE_CARD_ROW_GAP;
    }
    m_wndPreview.Layout(CRect(nLeft, nTop, nRight, nBottom));

    m_wndResultCard.MoveWindow(nLeft, rectBody.top, nWidth, SAGE_DELIVERY_RESULT_CARD_HEIGHT);
    int nResultTop = rectBody.top + SAGE_DELIVERY_RESULT_CARD_HEIGHT + SAGE_CARD_ROW_GAP;
    m_wndResultGrid.MoveWindow(nLeft, nResultTop, nWidth, (nBottom > nResultTop) ? nBottom - nResultTop : 0);
}

BOOL SageDeliveryPanel::OnEraseBkgnd(CDC* pDC) {
    CRect rectClient;
    GetClientRect(&rectClient);
    pDC->FillSolidRect(rectClient, SAGE_COLOR_APP_BACKGROUND);
    CBrush brushBorder(SAGE_COLOR_BORDER);
    for (const CRect* pCard : { &m_rectCompanyCard, &m_rectPreviewCard }) {
        if (pCard->IsRectEmpty())
            continue;
        pDC->FillSolidRect(pCard, SAGE_COLOR_PANEL);
        pDC->FrameRect(pCard, &brushBorder);
        pDC->FillSolidRect(pCard->left + SAGE_BORDER_THICKNESS, pCard->top + SAGE_CARD_HEADER_HEIGHT,
                           pCard->Width() - SAGE_BORDER_THICKNESS * 2, SAGE_BORDER_THICKNESS, SAGE_COLOR_LIST_GRID);
    }
    if (!m_rectFolderBox.IsRectEmpty())
        pDC->FrameRect(m_rectFolderBox, &brushBorder);
    return TRUE;
}

HBRUSH SageDeliveryPanel::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    HBRUSH hBrush = CWnd::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)))
        return hBrush;
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    pDC->SetBkColor(SAGE_COLOR_PANEL);
    return SageUiResources::GetBrush(SAGE_BG_PANEL);
}

CString SageDeliveryPanel::BuildToday() const {
    SYSTEMTIME now = {};
    ::GetLocalTime(&now);
    CString strToday;
    strToday.Format(SAGE_DELIVERY_DATE_FORMAT, now.wYear, now.wMonth, now.wDay);
    return strToday;
}

void SageDeliveryPanel::StartWithItems(const std::vector<__int64>& arrOrderItemIds) {
    if (IsBusy())
        return;
    m_strToday = BuildToday();
    m_wndPreview.Clear();
    m_nPreviewCompany = SAGE_GRID_NO_ROW;
    m_prepared = SageDeliveryPreparedDto();
    m_arrResults.clear();
    m_wndInlineError.ClearMessage();
    SetViewState(SAGE_DELIVERY_VIEW_LOADING);
    if (!m_loader.SubmitPrepare(GetSafeHwnd(), arrOrderItemIds, m_strToday))
        SetViewState(SAGE_DELIVERY_VIEW_ERROR);
}

BOOL SageDeliveryPanel::IsBusy() const {
    return m_loader.IsBusy();
}

LRESULT SageDeliveryPanel::OnPrepared(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    SageDeliveryPrepareResult* pResult = reinterpret_cast<SageDeliveryPrepareResult*>(lParam);
    if (pResult == NULL)
        return 0;
    if (!pResult->bSuccess) {
        m_wndCompanyState.SetContent(SAGE_UI_DELIVERY_ERROR_TITLE, pResult->strError);
        delete pResult;
        SetViewState(SAGE_DELIVERY_VIEW_ERROR);
        return 0;
    }
    m_prepared = pResult->prepared;
    delete pResult;
    SetViewState(m_prepared.m_arrFiles.empty() ? SAGE_DELIVERY_VIEW_EMPTY : SAGE_DELIVERY_VIEW_READY);
    return 0;
}

void SageDeliveryPanel::SetViewState(SageDeliveryViewState nState) {
    m_nState = nState;
    BOOL bHasFiles = (nState == SAGE_DELIVERY_VIEW_READY || nState == SAGE_DELIVERY_VIEW_ISSUING) ? TRUE : FALSE;
    BOOL bDone = (nState == SAGE_DELIVERY_VIEW_DONE || nState == SAGE_DELIVERY_VIEW_ISSUING) ? TRUE : FALSE;

    if (nState == SAGE_DELIVERY_VIEW_EMPTY) {
        m_wndCompanyState.SetContent(SAGE_UI_DELIVERY_EMPTY_TITLE, SAGE_UI_DELIVERY_EMPTY_DESC);
        m_wndCompanyState.SetAction(SAGE_UI_DELIVERY_GO_LEDGER, ID_SAGE_DELIVERY_GO_LEDGER_CMD);
    }
    else if (nState == SAGE_DELIVERY_VIEW_LOADING) {
        m_wndCompanyState.SetContent(SAGE_UI_DELIVERY_LOADING_TITLE, SAGE_UI_DELIVERY_LOADING_DESC);
        m_wndCompanyState.SetAction(CString(), 0);
    }
    else if (nState == SAGE_DELIVERY_VIEW_ERROR) {
        m_wndCompanyState.SetAction(SAGE_UI_DELIVERY_GO_LEDGER, ID_SAGE_DELIVERY_GO_LEDGER_CMD);
    }
    else if (nState == SAGE_DELIVERY_VIEW_DONE) {
        m_wndCompanyState.SetContent(SAGE_UI_DELIVERY_DONE_TITLE, SAGE_UI_DELIVERY_DONE_DESC);
        m_wndCompanyState.SetAction(SAGE_UI_DELIVERY_GO_LEDGER, ID_SAGE_DELIVERY_GO_LEDGER_CMD);
    }
    m_wndPreviewState.SetContent(SAGE_UI_DELIVERY_PREVIEW_EMPTY_TITLE, SAGE_UI_DELIVERY_PREVIEW_EMPTY_DESC);

    m_wndCompanyGrid.SetRowCount(bHasFiles ? static_cast<int>(m_prepared.m_arrFiles.size()) : 0);
    m_wndCompanyGrid.ShowWindow(bHasFiles ? SW_SHOW : SW_HIDE);
    m_wndCompanyState.ShowWindow(bHasFiles ? SW_HIDE : SW_SHOW);
    m_wndCompanyState.Invalidate();
    m_wndFolderBtn.EnableWindow((nState == SAGE_DELIVERY_VIEW_ISSUING) ? FALSE : TRUE);

    m_wndPreview.ShowWindow((nState == SAGE_DELIVERY_VIEW_READY) ? SW_SHOW : SW_HIDE);
    m_wndPreviewState.ShowWindow((bHasFiles || bDone) ? SW_HIDE : SW_SHOW);
    m_wndPreviewState.Invalidate();
    m_wndResultCard.ShowWindow(bDone ? SW_SHOW : SW_HIDE);
    m_wndResultGrid.ShowWindow((nState == SAGE_DELIVERY_VIEW_DONE) ? SW_SHOW : SW_HIDE);

    m_nPreviewCompany = SAGE_GRID_NO_ROW;
    if (nState == SAGE_DELIVERY_VIEW_READY) {
        m_wndCompanyGrid.SelectOnlyRow(0);
        ShowSelectedCompany();
    }
    else if (nState != SAGE_DELIVERY_VIEW_ISSUING) {
        m_wndPreview.Clear();
    }
    UpdateSummary();
    UpdateNotice();
    UpdateCreateButton();
    UpdatePreviewHeader();
    if (!m_rectLayout.IsRectEmpty())
        Layout(m_rectLayout);
}

int SageDeliveryPanel::FindSelectedCompany() const {
    return m_wndCompanyGrid.GetSelection().GetFirstSelectedRow();
}

void SageDeliveryPanel::ShowSelectedCompany() {
    int nCompany = FindSelectedCompany();
    if (nCompany < 0 || nCompany >= static_cast<int>(m_prepared.m_arrFiles.size())) {
        m_nPreviewCompany = SAGE_GRID_NO_ROW;
        m_wndPreview.Clear();
        m_wndPreviewState.ShowWindow(SW_SHOW);
        m_wndPreview.ShowWindow(SW_HIDE);
        UpdatePreviewHeader();
        return;
    }
    if (nCompany == m_nPreviewCompany)
        return;
    m_nPreviewCompany = nCompany;
    m_wndPreview.ShowFile(&m_prepared.m_arrFiles[nCompany], m_strToday);
    m_wndPreviewState.ShowWindow(SW_HIDE);
    m_wndPreview.ShowWindow(SW_SHOW);
    UpdatePreviewHeader();
}

LRESULT SageDeliveryPanel::OnGridSelectionChanged(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    UNREFERENCED_PARAMETER(lParam);
    if (m_nState != SAGE_DELIVERY_VIEW_READY)
        return 0;
    ShowSelectedCompany();
    return 0;
}

void SageDeliveryPanel::UpdatePreviewHeader() {
    if (m_nState == SAGE_DELIVERY_VIEW_DONE) {
        m_wndPreviewTitle.SetWindowText(SAGE_UI_DELIVERY_RESULT_TITLE);
        m_wndPreviewCaption.SetWindowText(L"");
    }
    else if (m_nPreviewCompany == SAGE_GRID_NO_ROW) {
        m_wndPreviewTitle.SetWindowText(SAGE_UI_DELIVERY_PREVIEW_TITLE);
        m_wndPreviewCaption.SetWindowText(L"");
    }
    else {
        const SageDeliveryFileDto& file = m_prepared.m_arrFiles[m_nPreviewCompany];
        CString strTitle;
        strTitle.Format(SAGE_UI_DELIVERY_PREVIEW_TITLE_FORMAT, static_cast<LPCWSTR>(file.m_strCompany));
        CString strCaption;
        strCaption.Format(SAGE_UI_DELIVERY_PREVIEW_CAPTION_FORMAT, static_cast<int>(file.m_arrBlocks.size()),
                          CountItems(file), CountPages(file), SAGE_DELIVERY_LINES_PER_PAGE);
        m_wndPreviewTitle.SetWindowText(strTitle);
        m_wndPreviewCaption.SetWindowText(strCaption);
    }
    m_wndPreviewTitle.Invalidate();
    m_wndPreviewCaption.Invalidate();
}

void SageDeliveryPanel::UpdateSummary() {
    BOOL bHasFiles = (m_nState == SAGE_DELIVERY_VIEW_READY || m_nState == SAGE_DELIVERY_VIEW_ISSUING) ? TRUE : FALSE;
    SageMoney nTotal = 0;
    for (const SageDeliveryFileDto& file : m_prepared.m_arrFiles)
        nTotal += SumTotal(file);
    int nFiles = bHasFiles ? static_cast<int>(m_prepared.m_arrFiles.size()) : 0;
    std::vector<SageSummaryBarItem> arrItems(SAGE_DELIVERY_SUMMARY_COUNT);
    arrItems[SAGE_DELIVERY_SUMMARY_COMPANY].strLabel = SAGE_UI_DELIVERY_SUMMARY_COMPANY;
    arrItems[SAGE_DELIVERY_SUMMARY_COMPANY].strValue = SageLedgerFormatter::FormatInteger(nFiles);
    arrItems[SAGE_DELIVERY_SUMMARY_COMPANY].strUnit = SAGE_UI_DELIVERY_SUMMARY_COMPANY_UNIT;
    arrItems[SAGE_DELIVERY_SUMMARY_FILE].strLabel = SAGE_UI_DELIVERY_SUMMARY_FILE;
    arrItems[SAGE_DELIVERY_SUMMARY_FILE].strValue = SageLedgerFormatter::FormatInteger(nFiles);
    arrItems[SAGE_DELIVERY_SUMMARY_FILE].strUnit = SAGE_UI_DELIVERY_SUMMARY_FILE_UNIT;
    arrItems[SAGE_DELIVERY_SUMMARY_TOTAL].strLabel = SAGE_UI_DELIVERY_SUMMARY_TOTAL;
    arrItems[SAGE_DELIVERY_SUMMARY_TOTAL].strValue = SageLedgerFormatter::FormatMoney(bHasFiles ? nTotal : 0);
    arrItems[SAGE_DELIVERY_SUMMARY_TOTAL].strUnit = SAGE_UI_DELIVERY_WON_UNIT;
    arrItems[SAGE_DELIVERY_SUMMARY_TOTAL].bHighlight = TRUE;
    m_wndSummary.SetItems(arrItems);
}

void SageDeliveryPanel::UpdateNotice() {
    CString strNotice;
    if (m_nState == SAGE_DELIVERY_VIEW_READY) {
        CString strMixed;
        AppendNoticePart(strMixed, SAGE_UI_DELIVERY_NOTICE_QUOTE_FORMAT, m_prepared.m_notice.m_nQuoteCount);
        AppendNoticePart(strMixed, SAGE_UI_DELIVERY_NOTICE_NOT_RECEIVED_FORMAT, m_prepared.m_notice.m_nNotReceivedCount);
        AppendNoticePart(strMixed, SAGE_UI_DELIVERY_NOTICE_ISSUED_FORMAT, m_prepared.m_notice.m_nIssuedCount);
        if (!strMixed.IsEmpty())
            strNotice = strMixed + SAGE_UI_DELIVERY_NOTICE_MIXED_SUFFIX;
        int nDifferent = 0;
        for (const SageDeliveryPriceCheckDto& check : m_prepared.m_arrPriceChecks) {
            if (check.m_nChange == SAGE_DELIVERY_PRICE_DIFFERENT)
                ++nDifferent;
        }
        if (nDifferent > 0) {
            CString strPrice;
            strPrice.Format(SAGE_UI_DELIVERY_NOTICE_PRICE_FORMAT, nDifferent);
            if (!strNotice.IsEmpty())
                strNotice += SAGE_UI_DELIVERY_NOTICE_LINE_SEPARATOR;
            strNotice += strPrice;
        }
    }
    if (strNotice.IsEmpty()) {
        m_wndNotice.ClearMessage();
        m_wndNotice.ShowWindow(SW_HIDE);
        return;
    }
    m_wndNotice.SetMessage(strNotice, SAGE_INLINE_WARNING);
    m_wndNotice.ShowWindow(SW_SHOW);
}

void SageDeliveryPanel::UpdateCreateButton() {
    int nFiles = (m_nState == SAGE_DELIVERY_VIEW_READY || m_nState == SAGE_DELIVERY_VIEW_ISSUING)
        ? static_cast<int>(m_prepared.m_arrFiles.size()) : 0;
    CString strLabel;
    strLabel.Format(SAGE_UI_DELIVERY_CREATE_FORMAT, nFiles);
    m_wndCreateBtn.SetWindowText(strLabel);
    m_wndCreateBtn.EnableWindow((m_nState == SAGE_DELIVERY_VIEW_READY && nFiles > 0) ? TRUE : FALSE);
    m_wndCreateBtn.Invalidate();
}

void SageDeliveryPanel::OnChooseFolder() {
    IFileOpenDialog* pDialog = NULL;
    if (FAILED(::CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pDialog))) || pDialog == NULL)
        return;
    DWORD dwOptions = 0;
    pDialog->GetOptions(&dwOptions);
    pDialog->SetOptions(dwOptions | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    pDialog->SetTitle(SAGE_UI_DELIVERY_FOLDER_DIALOG_TITLE);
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
    if (!m_strFolder.IsEmpty())
        m_wndInlineError.ClearMessage();
}

BOOL SageDeliveryPanel::ValidateBeforeIssue() {
    if (m_strFolder.IsEmpty()) {
        m_wndInlineError.SetMessage(SAGE_UI_DELIVERY_NEED_FOLDER, SAGE_INLINE_ERROR);
        return FALSE;
    }
    for (const SageDeliveryFileDto& file : m_prepared.m_arrFiles) {
        for (const SageDeliveryBlockDto& block : file.m_arrBlocks) {
            if (!SageDeliveryPlanner::IsValidDate(block.m_strDate)) {
                m_wndInlineError.SetMessage(SAGE_UI_DELIVERY_INVALID_DATE, SAGE_INLINE_ERROR);
                return FALSE;
            }
        }
    }
    m_wndInlineError.ClearMessage();
    return TRUE;
}

BOOL SageDeliveryPanel::ConfirmPrices() {
    for (SageDeliveryPriceCheckDto& check : m_prepared.m_arrPriceChecks)
        check.m_bApply = (check.m_nChange == SAGE_DELIVERY_PRICE_NEW) ? TRUE : FALSE;
    BOOL bHasDifferent = FALSE;
    for (const SageDeliveryPriceCheckDto& check : m_prepared.m_arrPriceChecks) {
        if (check.m_nChange == SAGE_DELIVERY_PRICE_DIFFERENT)
            bHasDifferent = TRUE;
    }
    if (!bHasDifferent)
        return TRUE;
    SageDeliveryPriceDlg dlg(m_prepared.m_arrPriceChecks, AfxGetMainWnd());
    return (dlg.DoModal() == IDOK) ? TRUE : FALSE;
}

void SageDeliveryPanel::OnCreateFiles() {
    if (m_nState != SAGE_DELIVERY_VIEW_READY || !ValidateBeforeIssue() || !ConfirmPrices())
        return;
    SageDeliveryIssueRequestDto request;
    request.m_arrFiles = m_prepared.m_arrFiles;
    request.m_arrPriceChecks = m_prepared.m_arrPriceChecks;
    request.m_strFolder = m_strFolder;
    request.m_strCreatedDate = m_strToday;
    if (!m_loader.SubmitIssue(GetSafeHwnd(), request))
        return;
    CString strRunning;
    strRunning.Format(SAGE_UI_DELIVERY_ISSUING_FORMAT, static_cast<int>(request.m_arrFiles.size()));
    m_wndResultCard.SetRunning(strRunning);
    NotifyStatus(strRunning);
    SetViewState(SAGE_DELIVERY_VIEW_ISSUING);
}

LRESULT SageDeliveryPanel::OnIssued(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    SageDeliveryIssueResult* pResult = reinterpret_cast<SageDeliveryIssueResult*>(lParam);
    if (pResult == NULL)
        return 0;
    ShowIssueResult(*pResult);
    delete pResult;
    return 0;
}

void SageDeliveryPanel::ShowIssueResult(const SageDeliveryIssueResult& issued) {
    m_arrResults = issued.result.m_arrFiles;
    int nSaved = 0;
    for (const SageDeliveryFileResultDto& result : m_arrResults) {
        if (result.m_bSaved)
            ++nSaved;
    }
    int nTotal = static_cast<int>(m_arrResults.size());
    CString strTitle;
    if (!issued.bSuccess)
        strTitle = issued.strError;
    else if (nSaved == nTotal)
        strTitle.Format(SAGE_UI_DELIVERY_RESULT_SUCCESS_FORMAT, nSaved);
    else
        strTitle.Format(SAGE_UI_DELIVERY_RESULT_PARTIAL_FORMAT, nTotal, nTotal - nSaved);
    CString strDetail;
    strDetail.Format(SAGE_UI_DELIVERY_RESULT_DETAIL_FORMAT, static_cast<LPCWSTR>(issued.strFolder), issued.result.m_nSavedPriceCount);
    if (!issued.result.m_strPriceError.IsEmpty())
        strDetail.Format(SAGE_UI_DELIVERY_RESULT_PRICE_ERROR_FORMAT, static_cast<LPCWSTR>(issued.strFolder),
                         static_cast<LPCWSTR>(issued.result.m_strPriceError));
    m_wndResultCard.SetResult((issued.bSuccess && nSaved == nTotal) ? TRUE : FALSE, strTitle,
                              (nSaved > 0) ? strDetail : CString());
    m_wndResultGrid.ClearSelection();
    m_wndResultGrid.SetRowCount(nTotal);
    NotifyStatus(strTitle);
    SetViewState(SAGE_DELIVERY_VIEW_DONE);
}

void SageDeliveryPanel::OnGoLedger() {
    CWnd* pParent = GetParent();
    if (pParent != NULL && ::IsWindow(pParent->GetSafeHwnd()))
        pParent->SendMessage(WM_SAGE_SCREEN_REQUESTED, static_cast<WPARAM>(SAGE_SIDEBAR_SCREEN_LEDGER), 0);
}

void SageDeliveryPanel::OnOpenFolder() {
    if (!m_strFolder.IsEmpty())
        ::ShellExecuteW(GetSafeHwnd(), SAGE_DELIVERY_OPEN_VERB, m_strFolder, NULL, NULL, SW_SHOWNORMAL);
}

void SageDeliveryPanel::NotifyStatus(const CString& strStatus) {
    CWnd* pParent = GetParent();
    if (pParent == NULL || !::IsWindow(pParent->GetSafeHwnd()))
        return;
    pParent->SendMessage(WM_SAGE_WORKSPACE_STATUS, 0, reinterpret_cast<LPARAM>(strStatus.GetString()));
}
