#include "pch.h"
#include "app/common/SageGridIdSelection.h"
#include "app/core/ledger/SageLedgerStatusUpdate.h"
#include "app/ui/dialogs/SageMessageBoxDlg.h"
#include "app/ui/dialogs/SageLedgerRowDlg.h"
#include "app/core/ledger/SageLedgerRowEditor.h"
#include "app/common/SageIsoDate.h"
#include "app/ui/panels/SageLedgerPanel.h"
#include "app/ui/export/SageExportFileDialog.h"
#include "app/ui/drawing/SageUiResources.h"
#include "app/core/ledger/SageLedgerColumns.h"
#include "app/core/ledger/SageLedgerDefine.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "app/core/import/SageImportDefine.h"
#include "SageDefine.h"

namespace {

enum SageLedgerBadge
{
    SAGE_LEDGER_BADGE_CONFIRMED,
    SAGE_LEDGER_BADGE_QUOTE
};

constexpr int SAGE_LEDGER_PILL_ALL = 0;
constexpr int SAGE_LEDGER_PILL_FIRST = 1;
constexpr int SAGE_LEDGER_PILL_SECOND = 2;
constexpr int SAGE_LEDGER_COMBO_ALL_INDEX = 0;

UINT ToDrawAlign(SageColumnAlign nAlign) {
    if (nAlign == SAGE_COLUMN_ALIGN_RIGHT)
        return DT_RIGHT;
    if (nAlign == SAGE_COLUMN_ALIGN_CENTER)
        return DT_CENTER;
    return DT_LEFT;
}

CString FormatPill(LPCWSTR pszLabel, int nCount) {
    CString strPill;
    strPill.Format(SAGE_UI_LEDGER_PILL_FORMAT, pszLabel, SageLedgerFormatter::FormatInteger(nCount).GetString());
    return strPill;
}

}

BEGIN_MESSAGE_MAP(SageLedgerPanel, CWnd)
	ON_WM_CREATE()
	ON_WM_DESTROY()
	ON_WM_ERASEBKGND()
	ON_WM_CTLCOLOR()
	ON_MESSAGE(WM_SAGE_LEDGER_QUERY_DONE, &SageLedgerPanel::OnQueryDone)
	ON_MESSAGE(WM_SAGE_LEDGER_PAGE_DONE, &SageLedgerPanel::OnPageDone)
	ON_MESSAGE(WM_SAGE_LEDGER_OPTIONS_DONE, &SageLedgerPanel::OnOptionsDone)
	ON_MESSAGE(WM_SAGE_GRID_SORT_REQUESTED, &SageLedgerPanel::OnGridSortRequested)
	ON_MESSAGE(WM_SAGE_GRID_SELECTION_CHANGED, &SageLedgerPanel::OnGridSelectionChanged)
	ON_MESSAGE(WM_SAGE_GRID_GROUP_CHECK_CLICKED, &SageLedgerPanel::OnGridGroupCheckClicked)
	ON_MESSAGE(WM_SAGE_GRID_VISIBLE_ROWS_CHANGED, &SageLedgerPanel::OnGridVisibleRowsChanged)
	ON_CBN_SELCHANGE(ID_SAGE_LEDGER_COMPANY, &SageLedgerPanel::OnCompanyChanged)
	ON_CBN_SELCHANGE(ID_SAGE_LEDGER_PROFESSOR, &SageLedgerPanel::OnProfessorChanged)
	ON_BN_CLICKED(ID_SAGE_LEDGER_RESET, &SageLedgerPanel::OnReset)
	ON_COMMAND(ID_SAGE_LEDGER_ITEM_SEARCH, &SageLedgerPanel::OnItemSearch)
	ON_COMMAND(ID_SAGE_LEDGER_STATUS_PILLS_CMD, &SageLedgerPanel::OnStatusPill)
	ON_COMMAND(ID_SAGE_LEDGER_RECEIVED_PILLS_CMD, &SageLedgerPanel::OnReceivedPill)
	ON_CONTROL_RANGE(BN_CLICKED, ID_SAGE_LEDGER_GROUP_CHECK_FIRST, ID_SAGE_LEDGER_GROUP_CHECK_LAST, &SageLedgerPanel::OnGroupCheck)
	ON_COMMAND(ID_SAGE_LEDGER_SELECT_ALL_CMD, &SageLedgerPanel::OnSelectAll)
	ON_COMMAND(ID_SAGE_LEDGER_CLEAR_CMD, &SageLedgerPanel::OnClearSelection)
	ON_COMMAND(ID_SAGE_LEDGER_DELIVERY_CMD, &SageLedgerPanel::OnDeliveryAction)
	ON_COMMAND(ID_SAGE_LEDGER_RECEIVE_CMD, &SageLedgerPanel::OnReceiveAction)
	ON_COMMAND(ID_SAGE_LEDGER_UNRECEIVE_CMD, &SageLedgerPanel::OnUnreceiveAction)
	ON_COMMAND(ID_SAGE_LEDGER_CONFIRM_CMD, &SageLedgerPanel::OnConfirmAction)
	ON_COMMAND(ID_SAGE_LEDGER_QUOTE_CMD, &SageLedgerPanel::OnQuoteAction)
	ON_MESSAGE(WM_SAGE_LEDGER_UPDATE_DONE, &SageLedgerPanel::OnUpdateDone)
	ON_COMMAND(ID_SAGE_LEDGER_ADD_CMD, &SageLedgerPanel::OnAddAction)
	ON_COMMAND(ID_SAGE_LEDGER_EDIT_CMD, &SageLedgerPanel::OnEditAction)
	ON_COMMAND(ID_SAGE_LEDGER_DELETE_CMD, &SageLedgerPanel::OnDeleteAction)
	ON_MESSAGE(WM_SAGE_GRID_ROW_ACTIVATED, &SageLedgerPanel::OnGridRowActivated)
	ON_MESSAGE(WM_SAGE_LEDGER_ROW_LOADED, &SageLedgerPanel::OnRowLoaded)
	ON_MESSAGE(WM_SAGE_LEDGER_ROW_SAVED, &SageLedgerPanel::OnRowSaved)
	ON_COMMAND(ID_SAGE_LEDGER_STATE_ACTION, &SageLedgerPanel::OnStateAction)
	ON_COMMAND(ID_SAGE_LEDGER_EXPORT_CMD, &SageLedgerPanel::OnExportAction)
	ON_MESSAGE(WM_SAGE_LEDGER_EXPORT_DONE, &SageLedgerPanel::OnExportDone)
END_MESSAGE_MAP()

SageLedgerPanel::SageLedgerPanel()
	: m_nGeneration(0)
	, m_bActivated(FALSE)
	, m_bFirstPagePending(FALSE)
	, m_nQueryStartTick(0)
	, m_nViewState(SAGE_LEDGER_VIEW_LOADING)
	, m_bUpdating(FALSE)
	, m_bDataChanged(FALSE)
	, m_bSelectionRowWrapped(FALSE) {
}

BOOL SageLedgerPanel::Create(CWnd* pParent, UINT nId) {
	CRect rectEmpty(0, 0, 0, 0);
	return CWnd::CreateEx(0, AfxRegisterWndClass(0), NULL, WS_CHILD | WS_CLIPCHILDREN, rectEmpty, pParent, nId);
}

int SageLedgerPanel::OnCreate(LPCREATESTRUCT lpCreateStruct) {
	if (CWnd::OnCreate(lpCreateStruct) == -1)
		return -1;
	CreateFilterControls();
	CreateResultControls();
	ConfigureGrid();
	ApplyFonts();
	return 0;
}

void SageLedgerPanel::OnDestroy() {
	m_loader.WaitForIdle();
	CWnd::OnDestroy();
}

void SageLedgerPanel::CreateFilterControls() {
	CRect r(0, 0, 0, 0);
	m_wndPeriodLabel.Create(SAGE_UI_LEDGER_LABEL_PERIOD, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
	m_wndDateFrom.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, r, this, ID_SAGE_LEDGER_DATE_FROM);
	m_wndTildeLabel.Create(SAGE_UI_LEDGER_LABEL_TILDE, WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE, r, this);
	m_wndDateTo.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, r, this, ID_SAGE_LEDGER_DATE_TO);
	m_wndCompanyLabel.Create(SAGE_UI_LEDGER_LABEL_COMPANY, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
	m_wndCompany.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, r, this, ID_SAGE_LEDGER_COMPANY);
	m_wndProfessorLabel.Create(SAGE_UI_LEDGER_LABEL_PROFESSOR, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
	m_wndProfessor.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, r, this, ID_SAGE_LEDGER_PROFESSOR);
	m_wndCompany.SetFrameVisible(TRUE);
	m_wndProfessor.SetFrameVisible(TRUE);
	m_wndItemLabel.Create(SAGE_UI_LEDGER_LABEL_ITEM_NAME, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
	m_wndItemSearch.CreateBox(this, ID_SAGE_LEDGER_ITEM_BOX, ID_SAGE_LEDGER_ITEM_EDIT);
	m_wndItemSearch.SetCommand(ID_SAGE_LEDGER_ITEM_SEARCH);
	m_wndItemSearch.SetPlaceholder(SAGE_UI_LEDGER_ITEM_PLACEHOLDER);
	m_wndOrderNoLabel.Create(SAGE_UI_LEDGER_LABEL_ORDER_NO, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
	m_wndOrderNo.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, r, this, ID_SAGE_LEDGER_ORDER_NO);
	m_wndResetBtn.Create(SAGE_UI_LEDGER_RESET, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, r, this, ID_SAGE_LEDGER_RESET);
	m_wndResetBtn.SetVariant(SAGE_BUTTON_GHOST);
	m_wndResetBtn.SetIcon(SAGE_BUTTON_ICON_RESET);

	m_wndStatusLabel.Create(SAGE_UI_LEDGER_LABEL_STATUS, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
	m_wndStatusPills.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW | SS_NOTIFY, r, this, ID_SAGE_LEDGER_STATUS_PILLS);
	m_wndStatusPills.SetCommand(ID_SAGE_LEDGER_STATUS_PILLS_CMD);
	m_wndReceivedLabel.Create(SAGE_UI_LEDGER_LABEL_RECEIVED, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
	m_wndReceivedPills.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW | SS_NOTIFY, r, this, ID_SAGE_LEDGER_RECEIVED_PILLS);
	m_wndReceivedPills.SetCommand(ID_SAGE_LEDGER_RECEIVED_PILLS_CMD);
	m_wndGroupLabel.Create(SAGE_UI_LEDGER_LABEL_GROUPS, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, r, this);
	for (int nGroup = 0; nGroup < SAGE_LEDGER_GROUP_COUNT; ++nGroup) {
		if (!SageLedgerColumns::IsCollapsibleGroup(nGroup))
			continue;
		m_wndGroupChecks[nGroup].Create(SageLedgerColumns::GetGroupToggleLabel(nGroup),
			WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, r, this, ID_SAGE_LEDGER_GROUP_CHECK_FIRST + nGroup);
		m_wndGroupChecks[nGroup].SetFrameVisible(FALSE);
		m_wndGroupChecks[nGroup].SetChecked(TRUE);
	}
	UpdatePills();
}

void SageLedgerPanel::CreateResultControls() {
	CRect r(0, 0, 0, 0);
	m_wndSummary.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this, ID_SAGE_LEDGER_SUMMARY);
	m_wndSelection.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this, ID_SAGE_LEDGER_SELECTION);
	m_wndSelection.SetCommands(ID_SAGE_LEDGER_SELECT_ALL_CMD, ID_SAGE_LEDGER_CLEAR_CMD);
	m_wndSelection.SetSelectAllVisible(FALSE);
	m_wndSelection.SetCountVisible(FALSE);
	m_wndSelectionCount.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this, ID_SAGE_LEDGER_SELECTION_COUNT);
	m_wndSelectionCount.SetSelectAllVisible(FALSE);
	m_wndSelectionCount.SetActionsVisible(FALSE);
	m_wndSelection.AddAction(SAGE_UI_LEDGER_ACTION_RECEIVE, ID_SAGE_LEDGER_RECEIVE_CMD, SAGE_BUTTON_PRIMARY, SAGE_SELECTION_ENABLE_ANY);
	m_wndSelection.AddAction(SAGE_UI_LEDGER_ACTION_UNRECEIVE, ID_SAGE_LEDGER_UNRECEIVE_CMD, SAGE_BUTTON_SECONDARY, SAGE_SELECTION_ENABLE_ANY);
	m_wndSelection.AddAction(SAGE_UI_LEDGER_ACTION_CONFIRM, ID_SAGE_LEDGER_CONFIRM_CMD, SAGE_BUTTON_SECONDARY, SAGE_SELECTION_ENABLE_ANY);
	m_wndSelection.AddAction(SAGE_UI_LEDGER_ACTION_QUOTE, ID_SAGE_LEDGER_QUOTE_CMD, SAGE_BUTTON_SECONDARY, SAGE_SELECTION_ENABLE_ANY);
	m_wndSelection.AddAction(SAGE_UI_DELIVERY_ACTION, ID_SAGE_LEDGER_DELIVERY_CMD, SAGE_BUTTON_SECONDARY, SAGE_SELECTION_ENABLE_ANY);
	m_wndSelection.AddAction(SAGE_UI_LEDGER_ACTION_ADD, ID_SAGE_LEDGER_ADD_CMD, SAGE_BUTTON_SECONDARY, SAGE_SELECTION_ENABLE_ALWAYS);
	m_wndSelection.AddAction(SAGE_UI_LEDGER_ACTION_EDIT, ID_SAGE_LEDGER_EDIT_CMD, SAGE_BUTTON_SECONDARY, SAGE_SELECTION_ENABLE_SINGLE);
	m_wndSelection.AddAction(SAGE_UI_LEDGER_ACTION_DELETE, ID_SAGE_LEDGER_DELETE_CMD, SAGE_BUTTON_DANGER, SAGE_SELECTION_ENABLE_ANY);
	m_wndSelection.AddAction(SAGE_UI_EXPORT_ACTION, ID_SAGE_LEDGER_EXPORT_CMD, SAGE_BUTTON_SECONDARY, SAGE_SELECTION_ENABLE_ALWAYS);
	m_wndGrid.Create(this, ID_SAGE_LEDGER_GRID);
	m_wndDetail.Create(L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, r, this, ID_SAGE_LEDGER_DETAIL);
	m_wndDetail.SetPlaceholder(SAGE_UI_LEDGER_DETAIL_PLACEHOLDER);
	m_wndState.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_LEDGER_EMPTY);
	UpdateSummary();
	UpdateSelectionBar();
}

void SageLedgerPanel::ConfigureGrid() {
	std::vector<SageGridColumnSpec> arrColumns;
	for (int i = 0; i < SageLedgerColumns::GetColumnCount(); ++i) {
		const SageLedgerColumnSpec& spec = SageLedgerColumns::GetColumn(i);
		SageGridColumnSpec column;
		column.pszLetter = spec.pszLetter;
		column.pszLabel = spec.pszLabel;
		column.nWidth = spec.nWidth;
		column.nAlign = ToDrawAlign(spec.nAlign);
		column.nGroup = spec.nGroup;
		column.bSelectionCheck = (i == SAGE_LEDGER_VIEW_COL_CHECK) ? TRUE : FALSE;
		arrColumns.push_back(column);
	}
	std::vector<CString> arrGroups;
	for (int nGroup = 0; nGroup < SAGE_LEDGER_GROUP_COUNT; ++nGroup)
		arrGroups.push_back(SageLedgerColumns::GetGroupLabel(nGroup));
	m_wndGrid.SetColumns(arrColumns, arrGroups, SageLedgerColumns::GetFrozenCount());
	m_wndGrid.SetGroupRowCheckLabel(SAGE_UI_SELECT_ALL_BUTTON);

	SageGridBadgeStyle confirmed;
	confirmed.clrBackground = SAGE_COLOR_BADGE_BG_SUCCESS;
	confirmed.clrBorder = SAGE_COLOR_STATUS_CARD_BORDER_SUCCESS;
	confirmed.clrText = SAGE_COLOR_STATUS_CARD_TEXT_SUCCESS;
	m_wndGrid.SetBadgeStyle(SAGE_LEDGER_BADGE_CONFIRMED, confirmed);
	SageGridBadgeStyle quote;
	quote.clrBackground = SAGE_COLOR_INLINE_WARN_BG;
	quote.clrBorder = SAGE_COLOR_INLINE_WARN_BORDER;
	quote.clrText = SAGE_COLOR_INLINE_WARN_TEXT;
	m_wndGrid.SetBadgeStyle(SAGE_LEDGER_BADGE_QUOTE, quote);
	m_wndGrid.SetSortState(m_sort.nColumn, m_sort.bAscending);
	m_wndGrid.SetDataSource(this);
}

void SageLedgerPanel::ApplyFonts() {
	CFont* pContent = SageUiResources::GetFont(SAGE_FONT_CONTENT);
	CSageLabel* arrLabels[] = { &m_wndPeriodLabel, &m_wndCompanyLabel, &m_wndProfessorLabel, &m_wndItemLabel,
		&m_wndOrderNoLabel, &m_wndStatusLabel, &m_wndReceivedLabel, &m_wndGroupLabel, &m_wndTildeLabel };
	for (CSageLabel* pLabel : arrLabels) {
		pLabel->SetFontRole(SAGE_FONT_CONTENT);
		pLabel->SetTextColorRole(SAGE_TEXT_MUTED);
		pLabel->SetBackgroundRole(SAGE_BG_PANEL);
	}
	m_wndTildeLabel.SetTextColorRole(SAGE_TEXT_SECONDARY);
	m_wndDateFrom.SetFont(pContent);
	m_wndDateTo.SetFont(pContent);
	m_wndOrderNo.SetFont(pContent);
	m_wndCompany.SetFont(pContent);
	m_wndProfessor.SetFont(pContent);
	m_wndItemSearch.SetFont(pContent);
	m_wndResetBtn.SetFont(pContent);
	m_wndStatusPills.SetFont(pContent);
	m_wndReceivedPills.SetFont(pContent);
	for (int nGroup = 0; nGroup < SAGE_LEDGER_GROUP_COUNT; ++nGroup) {
		if (::IsWindow(m_wndGroupChecks[nGroup].GetSafeHwnd()))
			m_wndGroupChecks[nGroup].SetFont(pContent);
	}
	m_wndDateFrom.SetMargins(SAGE_LEDGER_EDIT_TEXT_PAD_X, SAGE_LEDGER_EDIT_TEXT_PAD_X);
	m_wndDateTo.SetMargins(SAGE_LEDGER_EDIT_TEXT_PAD_X, SAGE_LEDGER_EDIT_TEXT_PAD_X);
	m_wndOrderNo.SetMargins(SAGE_LEDGER_EDIT_TEXT_PAD_X, SAGE_LEDGER_EDIT_TEXT_PAD_X);
}

void SageLedgerPanel::Layout(const CRect& rectPanel) {
	MoveWindow(rectPanel);
	CRect rectClient;
	GetClientRect(&rectClient);
	rectClient.DeflateRect(SAGE_CONTENT_PAD_X, SAGE_CONTENT_PAD_Y);
	m_rectFilterCard.SetRect(rectClient.left, rectClient.top, rectClient.right, rectClient.top + SAGE_LEDGER_FILTER_CARD_HEIGHT);
	LayoutFilterCard(m_rectFilterCard);
	CRect rectResult(rectClient.left, m_rectFilterCard.bottom + SAGE_LEDGER_SECTION_GAP, rectClient.right, rectClient.bottom);
	LayoutResultArea(rectResult);
	Invalidate();
}

int SageLedgerPanel::MeasureLabel(const CString& strText) {
	CClientDC dc(this);
	CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CONTENT));
	int nWidth = dc.GetTextExtent(strText).cx;
	dc.SelectObject(pOldFont);
	return nWidth;
}

int SageLedgerPanel::LayoutLabeledField(CWnd& wndLabel, CWnd& wndField, int nX, int nTop, int nFieldWidth, int nFieldHeight) {
	CString strLabel;
	wndLabel.GetWindowTextW(strLabel);
	int nLabelWidth = MeasureLabel(strLabel);
	wndLabel.MoveWindow(nX, nTop, nLabelWidth, nFieldHeight);
	nX += nLabelWidth + SAGE_LEDGER_LABEL_GAP;
	wndField.MoveWindow(nX, nTop, nFieldWidth, nFieldHeight);
	return nX + nFieldWidth + SAGE_LEDGER_FIELD_GAP;
}

void SageLedgerPanel::LayoutEdit(CEdit& wndEdit, const CRect& rectBox) {
	CClientDC dc(this);
	CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CONTENT));
	TEXTMETRIC tm = {};
	dc.GetTextMetrics(&tm);
	dc.SelectObject(pOldFont);
	CRect rectInner(rectBox);
	rectInner.DeflateRect(SAGE_EDIT_BORDER_WIDTH, SAGE_EDIT_BORDER_WIDTH);
	int nTop = rectInner.top + (rectInner.Height() - tm.tmHeight) / 2;
	m_arrEditBoxes.push_back(rectBox);
	wndEdit.MoveWindow(rectInner.left, nTop, rectInner.Width(), tm.tmHeight);
}

void SageLedgerPanel::LayoutFilterCard(const CRect& rectCard) {
	m_arrEditBoxes.clear();
	int nTop = rectCard.top + SAGE_LEDGER_CARD_PAD;
	int nX = rectCard.left + SAGE_LEDGER_CARD_PAD;
	int nLabelWidth = MeasureLabel(SAGE_UI_LEDGER_LABEL_PERIOD);
	m_wndPeriodLabel.MoveWindow(nX, nTop, nLabelWidth, SAGE_BUTTON_HEIGHT);
	nX += nLabelWidth + SAGE_LEDGER_LABEL_GAP;
	LayoutEdit(m_wndDateFrom, CRect(nX, nTop, nX + SAGE_LEDGER_DATE_WIDTH, nTop + SAGE_BUTTON_HEIGHT));
	nX += SAGE_LEDGER_DATE_WIDTH + SAGE_LEDGER_LABEL_GAP;
	int nTildeWidth = MeasureLabel(SAGE_UI_LEDGER_LABEL_TILDE);
	m_wndTildeLabel.MoveWindow(nX, nTop, nTildeWidth, SAGE_BUTTON_HEIGHT);
	nX += nTildeWidth + SAGE_LEDGER_LABEL_GAP;
	LayoutEdit(m_wndDateTo, CRect(nX, nTop, nX + SAGE_LEDGER_DATE_WIDTH, nTop + SAGE_BUTTON_HEIGHT));
	nX += SAGE_LEDGER_DATE_WIDTH + SAGE_LEDGER_FIELD_GAP;

	nX = LayoutLabeledField(m_wndCompanyLabel, m_wndCompany, nX, nTop, SAGE_LEDGER_COMPANY_WIDTH, SAGE_BUTTON_HEIGHT);
	m_wndCompany.ApplyFieldHeight();
	nX = LayoutLabeledField(m_wndProfessorLabel, m_wndProfessor, nX, nTop, SAGE_LEDGER_PROFESSOR_WIDTH, SAGE_BUTTON_HEIGHT);
	m_wndProfessor.ApplyFieldHeight();
	nX = LayoutLabeledField(m_wndItemLabel, m_wndItemSearch, nX, nTop, SAGE_LEDGER_ITEM_WIDTH, SAGE_BUTTON_HEIGHT);

	nLabelWidth = MeasureLabel(SAGE_UI_LEDGER_LABEL_ORDER_NO);
	m_wndOrderNoLabel.MoveWindow(nX, nTop, nLabelWidth, SAGE_BUTTON_HEIGHT);
	nX += nLabelWidth + SAGE_LEDGER_LABEL_GAP;
	LayoutEdit(m_wndOrderNo, CRect(nX, nTop, nX + SAGE_LEDGER_ORDER_NO_WIDTH, nTop + SAGE_BUTTON_HEIGHT));

	int nRight = rectCard.right - SAGE_LEDGER_CARD_PAD;
	m_wndResetBtn.MoveWindow(nRight - SAGE_LEDGER_RESET_BUTTON_WIDTH, nTop, SAGE_LEDGER_RESET_BUTTON_WIDTH, SAGE_BUTTON_HEIGHT);

	int nPillTop = nTop + SAGE_BUTTON_HEIGHT + SAGE_LEDGER_FILTER_ROW_GAP;
	nX = rectCard.left + SAGE_LEDGER_CARD_PAD;
	nX = LayoutLabeledField(m_wndStatusLabel, m_wndStatusPills, nX, nPillTop, SAGE_LEDGER_STATUS_PILLS_WIDTH, SAGE_LEDGER_PILL_HEIGHT);
	m_rectDivider.SetRect(nX - SAGE_LEDGER_FIELD_GAP, nPillTop + (SAGE_LEDGER_PILL_HEIGHT - SAGE_LEDGER_DIVIDER_HEIGHT) / 2,
		nX - SAGE_LEDGER_FIELD_GAP + SAGE_BORDER_THICKNESS, nPillTop + (SAGE_LEDGER_PILL_HEIGHT + SAGE_LEDGER_DIVIDER_HEIGHT) / 2);
	LayoutLabeledField(m_wndReceivedLabel, m_wndReceivedPills, nX, nPillTop, SAGE_LEDGER_RECEIVED_PILLS_WIDTH, SAGE_LEDGER_PILL_HEIGHT);
	LayoutGroupChecks(nRight, nPillTop);
}

void SageLedgerPanel::LayoutGroupChecks(int nRight, int nTop) {
	int nX = nRight;
	for (int nGroup = SAGE_LEDGER_GROUP_COUNT - 1; nGroup >= 0; --nGroup) {
		if (!SageLedgerColumns::IsCollapsibleGroup(nGroup))
			continue;
		int nWidth = m_wndGroupChecks[nGroup].GetContentWidth();
		nX -= nWidth;
		m_wndGroupChecks[nGroup].MoveWindow(nX, nTop, nWidth, SAGE_LEDGER_PILL_HEIGHT);
		nX -= SAGE_LEDGER_FIELD_GAP;
	}
	int nLabelWidth = MeasureLabel(SAGE_UI_LEDGER_LABEL_GROUPS);
	m_wndGroupLabel.MoveWindow(nX - nLabelWidth, nTop, nLabelWidth, SAGE_LEDGER_PILL_HEIGHT);
}

BOOL SageLedgerPanel::NeedsSelectionRow(int nAreaWidth) {
	int nNeededWidth = m_wndSummary.GetContentWidth() + SAGE_SELECTION_BAR_GAP + m_wndSelectionCount.GetAllSelectedContentWidth()
		+ SAGE_SELECTION_BAR_GAP + m_wndSelection.GetAllSelectedContentWidth();
	return (nNeededWidth > nAreaWidth) ? TRUE : FALSE;
}

void SageLedgerPanel::LayoutResultArea(const CRect& rectArea) {
	m_rectResultArea = rectArea;
	m_bSelectionRowWrapped = NeedsSelectionRow(rectArea.Width());
	int nTableTop = rectArea.top + SAGE_LEDGER_BAR_HEIGHT + SAGE_LEDGER_TABLE_GAP;
	if (m_bSelectionRowWrapped)
		nTableTop += SAGE_LEDGER_BAR_HEIGHT + SAGE_LEDGER_TABLE_GAP;

	m_rectTableCard.SetRect(rectArea.left, nTableTop, rectArea.right, rectArea.bottom);
	CRect rectInner(m_rectTableCard);
	rectInner.DeflateRect(SAGE_BORDER_THICKNESS, SAGE_BORDER_THICKNESS);
	CRect rectGrid(rectInner.left, rectInner.top, rectInner.right, rectInner.bottom - SAGE_LEDGER_DETAIL_HEIGHT);
	m_wndGrid.MoveWindow(rectGrid);
	m_wndDetail.MoveWindow(rectInner.left, rectGrid.bottom, rectInner.Width(), SAGE_LEDGER_DETAIL_HEIGHT);
	CRect rectState(rectGrid);
	rectState.top += SAGE_GRID_GROUP_HEADER_HEIGHT + SAGE_LIST_HEADER_HEIGHT;
	m_wndState.MoveWindow(rectState);
	UpdateSelectionBar();
}

BOOL SageLedgerPanel::OnEraseBkgnd(CDC* pDC) {
	CRect rectClient;
	GetClientRect(&rectClient);
	pDC->FillSolidRect(rectClient, SAGE_COLOR_APP_BACKGROUND);
	CBrush brushBorder(SAGE_COLOR_BORDER);
	for (const CRect* pCard : { &m_rectFilterCard, &m_rectTableCard }) {
		pDC->FillSolidRect(pCard, SAGE_COLOR_PANEL);
		pDC->FrameRect(pCard, &brushBorder);
	}
	pDC->FillSolidRect(m_rectDivider, SAGE_COLOR_BORDER);
	for (size_t i = 0; i < m_arrEditBoxes.size(); ++i)
		DrawEditBorder(pDC, m_arrEditBoxes[i]);
	return TRUE;
}

void SageLedgerPanel::DrawEditBorder(CDC* pDC, const CRect& rectBox) {
	CBrush brushBorder(SAGE_COLOR_BORDER);
	pDC->FrameRect(rectBox, &brushBorder);
}

HBRUSH SageLedgerPanel::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
	HBRUSH hBrush = CWnd::OnCtlColor(pDC, pWnd, nCtlColor);
	if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)))
		return hBrush;
	pDC->SetTextColor(SAGE_COLOR_TEXT);
	pDC->SetBkColor(SAGE_COLOR_PANEL);
	return SageUiResources::GetBrush(SAGE_BG_PANEL);
}

BOOL SageLedgerPanel::PreTranslateMessage(MSG* pMsg) {
	if (pMsg != NULL && pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_RETURN) {
		BOOL bFilterEdit = m_wndItemSearch.IsEditMessage(pMsg)
			|| pMsg->hwnd == m_wndDateFrom.GetSafeHwnd()
			|| pMsg->hwnd == m_wndDateTo.GetSafeHwnd()
			|| pMsg->hwnd == m_wndOrderNo.GetSafeHwnd();
		if (bFilterEdit) {
			StartQuery();
			return TRUE;
		}
	}
	return CWnd::PreTranslateMessage(pMsg);
}

void SageLedgerPanel::Activate() {
	if (m_bActivated && !m_bDataChanged)
		return;
	m_bActivated = TRUE;
	m_bDataChanged = FALSE;
	m_loader.SubmitOptions(GetSafeHwnd(), CString());
	StartQuery();
}

void SageLedgerPanel::MarkDataChanged() {
	m_bDataChanged = TRUE;
}

BOOL SageLedgerPanel::IsValidDateText(const CString& strText) const {
	if (strText.IsEmpty())
		return TRUE;
	if (strText.GetLength() != SAGE_LEDGER_DATE_LENGTH)
		return FALSE;
	for (int i = 0; i < strText.GetLength(); ++i) {
		BOOL bDashPosition = (i == SAGE_LEDGER_DATE_FIRST_DASH || i == SAGE_LEDGER_DATE_SECOND_DASH) ? TRUE : FALSE;
		if (bDashPosition != (strText[i] == SAGE_LEDGER_DATE_DASH))
			return FALSE;
		if (!bDashPosition && wcschr(SAGE_LEDGER_DATE_PATTERN_DIGITS, strText[i]) == NULL)
			return FALSE;
	}
	return TRUE;
}

BOOL SageLedgerPanel::ReadFilterFromControls(SageLedgerFilter& filter) {
	m_wndDateFrom.GetWindowTextW(filter.strDateFrom);
	m_wndDateTo.GetWindowTextW(filter.strDateTo);
	filter.strDateFrom.Trim();
	filter.strDateTo.Trim();
	if (!IsValidDateText(filter.strDateFrom) || !IsValidDateText(filter.strDateTo))
		return FALSE;

	filter.strCompany.Empty();
	if (m_wndCompany.GetCurSel() > SAGE_LEDGER_COMBO_ALL_INDEX)
		m_wndCompany.GetLBText(m_wndCompany.GetCurSel(), filter.strCompany);
	filter.strProfessor.Empty();
	if (m_wndProfessor.GetCurSel() > SAGE_LEDGER_COMBO_ALL_INDEX)
		m_wndProfessor.GetLBText(m_wndProfessor.GetCurSel(), filter.strProfessor);
	filter.strItemName = m_wndItemSearch.GetKeyword();
	filter.strItemName.Trim();
	m_wndOrderNo.GetWindowTextW(filter.strOrderNo);
	filter.strOrderNo.Trim();

	int nStatusPill = m_wndStatusPills.GetSelectedIndex();
	filter.nStatus = (nStatusPill == SAGE_LEDGER_PILL_FIRST) ? SAGE_LEDGER_STATUS_QUOTE
		: (nStatusPill == SAGE_LEDGER_PILL_SECOND) ? SAGE_LEDGER_STATUS_CONFIRMED : SAGE_LEDGER_STATUS_ALL;
	int nReceivedPill = m_wndReceivedPills.GetSelectedIndex();
	filter.nReceived = (nReceivedPill == SAGE_LEDGER_PILL_FIRST) ? SAGE_LEDGER_RECEIVED_NO
		: (nReceivedPill == SAGE_LEDGER_PILL_SECOND) ? SAGE_LEDGER_RECEIVED_YES : SAGE_LEDGER_RECEIVED_ALL;
	return TRUE;
}

void SageLedgerPanel::StartQuery() {
	SageLedgerFilter filter;
	if (!ReadFilterFromControls(filter)) {
		::MessageBeep(MB_ICONWARNING);
		return;
	}
	m_filter = filter;
	++m_nGeneration;
	m_arrIds.clear();
	m_mapPages.clear();
	m_setPendingPages.clear();
	m_arrPageOrder.clear();
	m_wndGrid.SetRowCount(0);
	m_nQueryStartTick = ::GetTickCount64();
	m_bFirstPagePending = TRUE;
	SetViewState(SAGE_LEDGER_VIEW_LOADING, CString());
	if (!m_loader.SubmitQuery(GetSafeHwnd(), m_nGeneration, m_filter, m_sort))
		SetViewState(SAGE_LEDGER_VIEW_ERROR, SAGE_UI_WORKFLOW_START_FAILED);
}

LRESULT SageLedgerPanel::OnQueryDone(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(wParam);
	SageLedgerQueryResult* pResult = reinterpret_cast<SageLedgerQueryResult*>(lParam);
	if (pResult == NULL)
		return 0;
	if (pResult->nGeneration != m_nGeneration) {
		delete pResult;
		return 0;
	}
	if (!pResult->bSuccess) {
		SetViewState(SAGE_LEDGER_VIEW_ERROR, pResult->strError);
		delete pResult;
		return 0;
	}
	m_arrIds.swap(pResult->arrIds);
	m_summary = pResult->summary;
	if (!pResult->arrFirstPage.empty())
		StorePage(0, pResult->arrFirstPage);
	delete pResult;

	UpdatePills();
	m_wndGrid.SetRowCount(static_cast<int>(m_arrIds.size()));
	RestoreSelection();
	SetViewState(m_arrIds.empty() ? SAGE_LEDGER_VIEW_EMPTY : SAGE_LEDGER_VIEW_READY, CString());
	if (m_arrIds.empty())
		m_bFirstPagePending = FALSE;
	SageGridRowRange visible = m_wndGrid.GetVisibleRows();
	if (visible.nFirst != SAGE_GRID_NO_ROW)
		RequestVisiblePages(visible.nFirst, visible.nLast);
	if (m_mapPages.find(0) != m_mapPages.end())
		ReportFirstPaint();
	if (!m_strPendingStatus.IsEmpty()) {
		NotifyStatus(m_strPendingStatus);
		m_strPendingStatus.Empty();
	}
	return 0;
}

void SageLedgerPanel::RestoreSelection() {
	if (m_setRestoreIds.empty())
		return;
	std::vector<int> arrRows;
	SageGridIdSelection::FindRows(m_arrIds, m_setRestoreIds, arrRows);
	m_setRestoreIds.clear();
	m_wndGrid.SelectRows(arrRows);
	UpdateSelectionBar();
}

void SageLedgerPanel::RequestVisiblePages(int nFirstRow, int nLastRow) {
	if (nFirstRow < 0 || m_arrIds.empty())
		return;
	int nFirstPage = nFirstRow / SAGE_LEDGER_PAGE_SIZE - SAGE_LEDGER_PAGE_PREFETCH;
	int nLastPage = nLastRow / SAGE_LEDGER_PAGE_SIZE + SAGE_LEDGER_PAGE_PREFETCH;
	int nMaxPage = (static_cast<int>(m_arrIds.size()) - 1) / SAGE_LEDGER_PAGE_SIZE;
	for (int nPage = (nFirstPage < 0 ? 0 : nFirstPage); nPage <= nLastPage && nPage <= nMaxPage; ++nPage)
		RequestPage(nPage);
}

void SageLedgerPanel::RequestPage(int nPage) {
	if (m_mapPages.find(nPage) != m_mapPages.end() || m_setPendingPages.find(nPage) != m_setPendingPages.end())
		return;
	size_t nBegin = static_cast<size_t>(nPage) * SAGE_LEDGER_PAGE_SIZE;
	if (nBegin >= m_arrIds.size())
		return;
	size_t nEnd = nBegin + SAGE_LEDGER_PAGE_SIZE;
	if (nEnd > m_arrIds.size())
		nEnd = m_arrIds.size();
	std::vector<__int64> arrPageIds(m_arrIds.begin() + nBegin, m_arrIds.begin() + nEnd);
	if (m_loader.SubmitPage(GetSafeHwnd(), m_nGeneration, nPage, arrPageIds))
		m_setPendingPages.insert(nPage);
}

LRESULT SageLedgerPanel::OnPageDone(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(wParam);
	SageLedgerPageResult* pResult = reinterpret_cast<SageLedgerPageResult*>(lParam);
	if (pResult == NULL)
		return 0;
	if (pResult->nGeneration != m_nGeneration) {
		delete pResult;
		return 0;
	}
	int nPage = pResult->nPage;
	m_setPendingPages.erase(nPage);
	if (!pResult->bSuccess) {
		SetViewState(SAGE_LEDGER_VIEW_ERROR, pResult->strError);
		delete pResult;
		return 0;
	}
	StorePage(nPage, pResult->arrRecords);
	delete pResult;
	ReportFirstPaint();
	return 0;
}

void SageLedgerPanel::StorePage(int nPage, std::vector<SageLedgerRecord>& arrRecords) {
	m_mapPages[nPage].swap(arrRecords);
	m_arrPageOrder.push_back(nPage);
	EvictPages(nPage);
	int nFirstRow = nPage * SAGE_LEDGER_PAGE_SIZE;
	m_wndGrid.InvalidateRows(nFirstRow, nFirstRow + SAGE_LEDGER_PAGE_SIZE - 1);
	UpdateDetailLine();
}

void SageLedgerPanel::ReportFirstPaint() {
	if (m_bFirstPagePending) {
		m_bFirstPagePending = FALSE;
		m_wndGrid.UpdateWindow();
		ULONGLONG nElapsed = ::GetTickCount64() - m_nQueryStartTick;
		CString strStatus;
		strStatus.Format(SAGE_UI_LEDGER_STATUS_DONE_FORMAT,
			SageLedgerFormatter::FormatInteger(static_cast<__int64>(m_arrIds.size())).GetString(),
			static_cast<unsigned long>(nElapsed / SAGE_LEDGER_MS_PER_SECOND),
			static_cast<unsigned long>((nElapsed % SAGE_LEDGER_MS_PER_SECOND) / SAGE_LEDGER_CENTISECOND_MS));
		NotifyStatus(strStatus);
	}
}

void SageLedgerPanel::EvictPages(int nKeepPage) {
	while (static_cast<int>(m_arrPageOrder.size()) > SAGE_LEDGER_PAGE_CACHE_LIMIT) {
		int nOldest = m_arrPageOrder.front();
		m_arrPageOrder.pop_front();
		if (nOldest != nKeepPage)
			m_mapPages.erase(nOldest);
	}
}

const SageLedgerRecord* SageLedgerPanel::FindRecord(int nRow) const {
	if (nRow < 0)
		return NULL;
	std::map<int, std::vector<SageLedgerRecord>>::const_iterator it = m_mapPages.find(nRow / SAGE_LEDGER_PAGE_SIZE);
	if (it == m_mapPages.end())
		return NULL;
	size_t nIndex = static_cast<size_t>(nRow % SAGE_LEDGER_PAGE_SIZE);
	if (nIndex >= it->second.size())
		return NULL;
	return &it->second[nIndex];
}

BOOL SageLedgerPanel::FindCell(int nRow, int nColumn, SageGridCell& cell) const {
	const SageLedgerRecord* pRecord = FindRecord(nRow);
	if (pRecord == NULL)
		return FALSE;
	if (nColumn == SAGE_LEDGER_VIEW_COL_STATUS) {
		cell.nStyle = SAGE_GRID_CELL_BADGE;
		cell.nBadge = (pRecord->nStatus == SAGE_ORDER_STATUS_QUOTE) ? SAGE_LEDGER_BADGE_QUOTE : SAGE_LEDGER_BADGE_CONFIRMED;
		cell.strText = SageLedgerFormatter::GetStatusText(pRecord->nStatus);
		return TRUE;
	}
	if (nColumn == SAGE_LEDGER_VIEW_COL_RECEIVED) {
		cell.nStyle = SageLedgerFormatter::IsReceived(*pRecord) ? SAGE_GRID_CELL_CHECK_MARK : SAGE_GRID_CELL_EMPTY_MARK;
		return TRUE;
	}
	cell.strText = SageLedgerFormatter::FormatField(*pRecord, nColumn);
	return TRUE;
}

LRESULT SageLedgerPanel::OnOptionsDone(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(wParam);
	SageLedgerOptionsResult* pResult = reinterpret_cast<SageLedgerOptionsResult*>(lParam);
	if (pResult == NULL)
		return 0;
	if (pResult->bSuccess)
		ApplyCustomerOptions(pResult->options, pResult->strCompany.IsEmpty());
	delete pResult;
	return 0;
}

void SageLedgerPanel::FillCombo(CComboBox& wndCombo, const std::vector<CString>& arrItems, const CString& strSelected) {
	wndCombo.ResetContent();
	wndCombo.AddString(SAGE_UI_LEDGER_ALL);
	int nSelect = SAGE_LEDGER_COMBO_ALL_INDEX;
	for (size_t i = 0; i < arrItems.size(); ++i) {
		int nIndex = wndCombo.AddString(arrItems[i]);
		if (arrItems[i] == strSelected)
			nSelect = nIndex;
	}
	wndCombo.SetCurSel(nSelect);
}

void SageLedgerPanel::ApplyCustomerOptions(const SageLedgerCustomerOptions& options, BOOL bCompanies) {
	if (bCompanies)
		FillCombo(m_wndCompany, options.arrCompanies, m_filter.strCompany);
	FillCombo(m_wndProfessor, options.arrProfessors, m_filter.strProfessor);
}

void SageLedgerPanel::OnCompanyChanged() {
	CString strCompany;
	if (m_wndCompany.GetCurSel() > SAGE_LEDGER_COMBO_ALL_INDEX)
		m_wndCompany.GetLBText(m_wndCompany.GetCurSel(), strCompany);
	m_wndProfessor.SetCurSel(SAGE_LEDGER_COMBO_ALL_INDEX);
	m_loader.SubmitOptions(GetSafeHwnd(), strCompany);
	StartQuery();
}

void SageLedgerPanel::OnProfessorChanged() {
	StartQuery();
}

void SageLedgerPanel::OnReset() {
	m_wndDateFrom.SetWindowTextW(L"");
	m_wndDateTo.SetWindowTextW(L"");
	m_wndCompany.SetCurSel(SAGE_LEDGER_COMBO_ALL_INDEX);
	m_wndProfessor.SetCurSel(SAGE_LEDGER_COMBO_ALL_INDEX);
	m_wndItemSearch.SetKeyword(CString());
	m_wndOrderNo.SetWindowTextW(L"");
	m_wndStatusPills.SetSelectedIndex(SAGE_LEDGER_PILL_ALL);
	m_wndReceivedPills.SetSelectedIndex(SAGE_LEDGER_PILL_ALL);
	m_loader.SubmitOptions(GetSafeHwnd(), CString());
	StartQuery();
}

void SageLedgerPanel::OnItemSearch() {
	StartQuery();
}

void SageLedgerPanel::OnStatusPill() {
	StartQuery();
}

void SageLedgerPanel::OnReceivedPill() {
	StartQuery();
}

void SageLedgerPanel::OnGroupCheck(UINT nId) {
	int nGroup = static_cast<int>(nId - ID_SAGE_LEDGER_GROUP_CHECK_FIRST);
	if (!SageLedgerColumns::IsCollapsibleGroup(nGroup))
		return;
	m_wndGrid.SetGroupVisible(nGroup, m_wndGroupChecks[nGroup].IsChecked());
}

LRESULT SageLedgerPanel::OnGridSortRequested(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(lParam);
	int nColumn = static_cast<int>(wParam);
	if (nColumn == m_sort.nColumn)
		m_sort.bAscending = m_sort.bAscending ? FALSE : TRUE;
	else {
		m_sort.nColumn = nColumn;
		m_sort.bAscending = TRUE;
	}
	m_wndGrid.SetSortState(m_sort.nColumn, m_sort.bAscending);
	StartQuery();
	return 0;
}

LRESULT SageLedgerPanel::OnGridSelectionChanged(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(wParam);
	UNREFERENCED_PARAMETER(lParam);
	UpdateSelectionBar();
	UpdateDetailLine();
	return 0;
}

LRESULT SageLedgerPanel::OnGridVisibleRowsChanged(WPARAM wParam, LPARAM lParam) {
	RequestVisiblePages(static_cast<int>(wParam), static_cast<int>(lParam));
	return 0;
}

void SageLedgerPanel::OnSelectAll() {
	m_wndGrid.SelectAll();
}

LRESULT SageLedgerPanel::OnGridGroupCheckClicked(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(wParam);
	UNREFERENCED_PARAMETER(lParam);
	if (m_bUpdating)
		return 0;
	int nRowCount = m_wndGrid.GetRowCount();
	if (nRowCount > 0 && m_wndGrid.GetSelection().GetSelectedCount() == nRowCount)
		OnClearSelection();
	else
		OnSelectAll();
	return 0;
}

void SageLedgerPanel::OnClearSelection() {
	m_wndGrid.ClearSelection();
}

void SageLedgerPanel::CollectSelectedIds(std::vector<__int64>& arrIds) const {
	std::vector<int> arrRows;
	m_wndGrid.GetSelection().GetSelectedRows(arrRows);
	SageGridIdSelection::CollectIds(m_arrIds, arrRows, arrIds);
}

void SageLedgerPanel::OnReceiveAction() {
	StartUpdate(SAGE_LEDGER_UPDATE_RECEIVE);
}

void SageLedgerPanel::OnUnreceiveAction() {
	StartUpdate(SAGE_LEDGER_UPDATE_UNRECEIVE);
}

void SageLedgerPanel::OnConfirmAction() {
	StartUpdate(SAGE_LEDGER_UPDATE_CONFIRM);
}

void SageLedgerPanel::OnQuoteAction() {
	StartUpdate(SAGE_LEDGER_UPDATE_QUOTE);
}

void SageLedgerPanel::StartUpdate(SageLedgerUpdateKind nKind) {
	std::vector<__int64> arrIds;
	CollectSelectedIds(arrIds);
	StartUpdateIds(nKind, arrIds);
}

BOOL SageLedgerPanel::ConfirmUpdate(SageLedgerUpdateKind nKind, int nCount) {
	if (!SageLedgerStatusUpdate::NeedsConfirmation(nKind))
		return TRUE;
	CString strQuestion;
	if (nKind == SAGE_LEDGER_UPDATE_DELETE) {
		strQuestion.Format(SAGE_UI_LEDGER_DELETE_QUESTION_FORMAT, nCount);
		return (ShowSageMessageBox(strQuestion, MB_YESNO | MB_ICONWARNING) == IDYES) ? TRUE : FALSE;
	}
	strQuestion.Format(SAGE_UI_LEDGER_CONFIRM_QUESTION_FORMAT, nCount);
	return (ShowSageMessageBox(strQuestion, MB_OKCANCEL) == IDOK) ? TRUE : FALSE;
}

BOOL SageLedgerPanel::IsBusy() const {
	return m_bUpdating;
}

void SageLedgerPanel::SetBusy(BOOL bBusy) {
	m_bUpdating = bBusy;
	m_wndSelection.EnableControls(bBusy ? FALSE : TRUE);
}

void SageLedgerPanel::StartUpdateIds(SageLedgerUpdateKind nKind, const std::vector<__int64>& arrIds) {
	if (m_bUpdating || arrIds.empty())
		return;
	if (!ConfirmUpdate(nKind, static_cast<int>(arrIds.size())))
		return;
	SetBusy(TRUE);
	if (m_loader.SubmitUpdate(GetSafeHwnd(), nKind, arrIds))
		return;
	SetBusy(FALSE);
	ShowSageMessageBox(SAGE_UI_WORKFLOW_START_FAILED, MB_ICONERROR);
}

void SageLedgerPanel::OnAddAction() {
	StartRowLoad(0);
}

void SageLedgerPanel::OnEditAction() {
	std::vector<__int64> arrIds;
	CollectSelectedIds(arrIds);
	if (arrIds.size() == 1)
		StartRowLoad(arrIds[0]);
}

void SageLedgerPanel::OnDeleteAction() {
	StartUpdate(SAGE_LEDGER_UPDATE_DELETE);
}

void SageLedgerPanel::OnExportAction() {
	if (m_bUpdating)
		return;
	if (m_nViewState != SAGE_LEDGER_VIEW_READY || m_arrIds.empty()) {
		ShowSageMessageBox(SAGE_UI_EXPORT_EMPTY, MB_ICONINFORMATION);
		return;
	}
	CString strPath;
	if (!SageExportFileDialog::AskSavePath(this, SAGE_UI_LEDGER_EXPORT_TITLE, SAGE_UI_LEDGER_EXPORT_FILE_NAME_FORMAT, strPath))
		return;

	SetBusy(TRUE);
	if (!m_loader.SubmitExport(GetSafeHwnd(), m_arrIds, strPath)) {
		SetBusy(FALSE);
		ShowSageMessageBox(SAGE_UI_WORKFLOW_START_FAILED, MB_ICONERROR);
		return;
	}
	NotifyStatus(SageExportFileDialog::FormatRunningStatus(static_cast<int>(m_arrIds.size())));
}

LRESULT SageLedgerPanel::OnExportDone(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(wParam);
	SageLedgerExportResult* pResult = reinterpret_cast<SageLedgerExportResult*>(lParam);
	if (pResult == NULL)
		return 0;
	SetBusy(FALSE);
	if (!pResult->bSuccess) {
		CString strError = pResult->strError;
		delete pResult;
		NotifyStatus(CString());
		ShowSageMessageBox(strError, MB_ICONERROR);
		return 0;
	}
	CString strStatus = SageExportFileDialog::FormatDoneStatus(pResult->nExportedRows, pResult->dwElapsedMs);
	delete pResult;
	NotifyStatus(strStatus);
	return 0;
}

LRESULT SageLedgerPanel::OnGridRowActivated(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(lParam);
	int nRow = static_cast<int>(wParam);
	if (nRow >= 0 && nRow < static_cast<int>(m_arrIds.size()))
		StartRowLoad(m_arrIds[nRow]);
	return 0;
}

void SageLedgerPanel::StartRowLoad(__int64 nId) {
	if (m_bUpdating)
		return;
	SetBusy(TRUE);
	if (m_loader.SubmitRowLoad(GetSafeHwnd(), nId))
		return;
	SetBusy(FALSE);
	ShowSageMessageBox(SAGE_UI_WORKFLOW_START_FAILED, MB_ICONERROR);
}

LRESULT SageLedgerPanel::OnRowLoaded(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(wParam);
	SageLedgerRowLoadResult* pResult = reinterpret_cast<SageLedgerRowLoadResult*>(lParam);
	if (pResult == NULL)
		return 0;
	SetBusy(FALSE);
	if (!pResult->bSuccess) {
		CString strError = pResult->strError;
		delete pResult;
		ShowSageMessageBox(strError, MB_ICONERROR);
		return 0;
	}
	if (pResult->nRequestedId != 0 && !pResult->bFound) {
		delete pResult;
		ShowSageMessageBox(SAGE_UI_LEDGER_ROW_MISSING, MB_ICONWARNING);
		return 0;
	}
	SageLedgerRecord record = pResult->bFound ? pResult->record : SageLedgerRowEditor::CreateNewRecord(SageIsoDate::Today());
	SageLedgerEditOptions options = pResult->options;
	delete pResult;

	SageLedgerRowDlg dlg(record, options, AfxGetMainWnd());
	INT_PTR nResult = dlg.DoModal();
	if (nResult == SAGE_ROW_DLG_RESULT_DELETE) {
		StartUpdateIds(SAGE_LEDGER_UPDATE_DELETE, std::vector<__int64>(1, record.nId));
		return 0;
	}
	if (nResult != IDOK)
		return 0;
	SetBusy(TRUE);
	if (!m_loader.SubmitRowSave(GetSafeHwnd(), dlg.GetRecord())) {
		SetBusy(FALSE);
		ShowSageMessageBox(SAGE_UI_WORKFLOW_START_FAILED, MB_ICONERROR);
	}
	return 0;
}

LRESULT SageLedgerPanel::OnRowSaved(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(wParam);
	SageLedgerRowSaveResult* pResult = reinterpret_cast<SageLedgerRowSaveResult*>(lParam);
	if (pResult == NULL)
		return 0;
	SetBusy(FALSE);
	if (!pResult->bSuccess) {
		CString strError = pResult->strError;
		delete pResult;
		ShowSageMessageBox(strError, MB_ICONERROR);
		return 0;
	}
	m_setRestoreIds.clear();
	m_setRestoreIds.insert(pResult->nSavedId);
	m_strPendingStatus = SAGE_UI_LEDGER_DONE_SAVE;
	delete pResult;
	StartQuery();
	return 0;
}

LRESULT SageLedgerPanel::OnUpdateDone(WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(wParam);
	SageLedgerUpdateResult* pResult = reinterpret_cast<SageLedgerUpdateResult*>(lParam);
	if (pResult == NULL)
		return 0;
	SetBusy(FALSE);
	if (!pResult->bSuccess) {
		CString strError = pResult->strError;
		delete pResult;
		ShowSageMessageBox(strError, MB_ICONERROR);
		return 0;
	}
	m_setRestoreIds.clear();
	m_setRestoreIds.insert(pResult->arrIds.begin(), pResult->arrIds.end());
	m_strPendingStatus = BuildUpdateDoneText(pResult->nKind, static_cast<int>(pResult->arrIds.size()));
	AppendConfirmOutcome(pResult->confirmOutcome, m_strPendingStatus);
	delete pResult;
	StartQuery();
	return 0;
}

void SageLedgerPanel::AppendConfirmOutcome(const SageOrderConfirmOutcomeDto& outcome, CString& strStatus) const {
	CString strPart;
	if (outcome.nNumberedCount > 0) {
		strPart.Format(SAGE_UI_LEDGER_DONE_NUMBERED_FORMAT, outcome.nNumberedCount);
		strStatus += strPart;
	}
	if (outcome.nNoDateCount > 0) {
		strPart.Format(SAGE_UI_LEDGER_DONE_NO_DATE_FORMAT, outcome.nNoDateCount);
		strStatus += strPart;
	}
}

CString SageLedgerPanel::BuildUpdateDoneText(SageLedgerUpdateKind nKind, int nCount) const {
	LPCWSTR pszFormat = SAGE_UI_LEDGER_DONE_RECEIVE_FORMAT;
	if (nKind == SAGE_LEDGER_UPDATE_UNRECEIVE)
		pszFormat = SAGE_UI_LEDGER_DONE_UNRECEIVE_FORMAT;
	else if (nKind == SAGE_LEDGER_UPDATE_CONFIRM)
		pszFormat = SAGE_UI_LEDGER_DONE_CONFIRM_FORMAT;
	else if (nKind == SAGE_LEDGER_UPDATE_QUOTE)
		pszFormat = SAGE_UI_LEDGER_DONE_QUOTE_FORMAT;
	else if (nKind == SAGE_LEDGER_UPDATE_DELETE)
		pszFormat = SAGE_UI_LEDGER_DONE_DELETE_FORMAT;
	CString strText;
	strText.Format(pszFormat, nCount);
	return strText;
}

void SageLedgerPanel::OnDeliveryAction() {
	std::vector<__int64> arrIds;
	CollectSelectedIds(arrIds);
	CWnd* pParent = GetParent();
	if (arrIds.empty() || pParent == NULL || !::IsWindow(pParent->GetSafeHwnd()))
		return;
	pParent->SendMessage(WM_SAGE_DELIVERY_REQUESTED, 0, reinterpret_cast<LPARAM>(&arrIds));
}

void SageLedgerPanel::OnStateAction() {
	if (m_nViewState == SAGE_LEDGER_VIEW_EMPTY)
		OnReset();
	else
		StartQuery();
}

void SageLedgerPanel::SetViewState(SageLedgerViewState nState, const CString& strError) {
	m_nViewState = nState;
	switch (nState) {
	case SAGE_LEDGER_VIEW_LOADING:
		m_wndState.SetContent(SAGE_UI_LEDGER_LOADING_TITLE, CString());
		m_wndState.SetAction(CString(), 0);
		NotifyStatus(SAGE_UI_LEDGER_STATUS_LOADING);
		break;
	case SAGE_LEDGER_VIEW_EMPTY:
		m_wndState.SetContent(SAGE_UI_LEDGER_EMPTY_TITLE, SAGE_UI_LEDGER_EMPTY_DESC);
		m_wndState.SetAction(SAGE_UI_LEDGER_EMPTY_ACTION, ID_SAGE_LEDGER_STATE_ACTION);
		NotifyStatus(SAGE_UI_LEDGER_STATUS_READY);
		break;
	case SAGE_LEDGER_VIEW_ERROR:
		m_wndState.SetContent(SAGE_UI_LEDGER_ERROR_TITLE, strError);
		m_wndState.SetAction(SAGE_UI_LEDGER_ERROR_ACTION, ID_SAGE_LEDGER_STATE_ACTION);
		NotifyStatus(SAGE_UI_LEDGER_STATUS_ERROR);
		break;
	default:
		break;
	}
	m_wndState.ShowWindow((nState == SAGE_LEDGER_VIEW_READY) ? SW_HIDE : SW_SHOW);
	if (nState != SAGE_LEDGER_VIEW_READY)
		m_wndState.Invalidate();
	UpdateSummary();
	UpdateSelectionBar();
	UpdateDetailLine();
}

void SageLedgerPanel::UpdateSummary() {
	BOOL bLoaded = (m_nViewState == SAGE_LEDGER_VIEW_READY || m_nViewState == SAGE_LEDGER_VIEW_EMPTY) ? TRUE : FALSE;
	std::vector<SageSummaryBarItem> arrItems(3);
	arrItems[0].strLabel = SAGE_UI_LEDGER_SUMMARY_RESULT;
	arrItems[0].strValue = bLoaded ? SageLedgerFormatter::FormatInteger(m_summary.nCount) : CString(SAGE_UI_AMOUNT_EMPTY_MARK);
	arrItems[0].strUnit = SAGE_UI_LEDGER_UNIT_COUNT;
	arrItems[1].strLabel = SAGE_UI_LEDGER_SUMMARY_SUPPLY;
	arrItems[1].strValue = bLoaded ? SageLedgerFormatter::FormatMoney(m_summary.nSupplySum) : CString(SAGE_UI_AMOUNT_EMPTY_MARK);
	arrItems[1].strUnit = SAGE_UI_LEDGER_UNIT_WON;
	arrItems[2].strLabel = SAGE_UI_LEDGER_SUMMARY_TOTAL;
	arrItems[2].strValue = bLoaded ? SageLedgerFormatter::FormatMoney(m_summary.nTotalSum) : CString(SAGE_UI_AMOUNT_EMPTY_MARK);
	arrItems[2].strUnit = SAGE_UI_LEDGER_UNIT_WON;
	m_wndSummary.SetItems(arrItems);
}

void SageLedgerPanel::UpdatePills() {
	std::vector<CString> arrStatus;
	arrStatus.push_back(FormatPill(SAGE_UI_LEDGER_ALL, m_summary.nQuoteCount + m_summary.nConfirmedCount));
	arrStatus.push_back(FormatPill(SAGE_UI_LEDGER_STATUS_QUOTE, m_summary.nQuoteCount));
	arrStatus.push_back(FormatPill(SAGE_UI_LEDGER_STATUS_CONFIRMED, m_summary.nConfirmedCount));
	int nStatusIndex = m_wndStatusPills.GetSelectedIndex();
	m_wndStatusPills.SetLabels(arrStatus);
	m_wndStatusPills.SetSelectedIndex(nStatusIndex < 0 ? SAGE_LEDGER_PILL_ALL : nStatusIndex);

	std::vector<CString> arrReceived;
	arrReceived.push_back(SAGE_UI_LEDGER_ALL);
	arrReceived.push_back(FormatPill(SAGE_UI_LEDGER_RECEIVED_NO, m_summary.nNotReceivedCount));
	arrReceived.push_back(FormatPill(SAGE_UI_LEDGER_RECEIVED_YES, m_summary.nReceivedCount));
	int nReceivedIndex = m_wndReceivedPills.GetSelectedIndex();
	m_wndReceivedPills.SetLabels(arrReceived);
	m_wndReceivedPills.SetSelectedIndex(nReceivedIndex < 0 ? SAGE_LEDGER_PILL_ALL : nReceivedIndex);
}

void SageLedgerPanel::UpdateSelectionBar() {
	m_wndSelection.SetCounts(m_wndGrid.GetRowCount(), m_wndGrid.GetSelection().GetSelectedCount());
	m_wndSelectionCount.SetCounts(m_wndGrid.GetRowCount(), m_wndGrid.GetSelection().GetSelectedCount());
	if (m_rectTableCard.IsRectEmpty())
		return;
	int nRowCount = m_wndGrid.GetRowCount();
	m_wndGrid.SetHeaderChecked((nRowCount > 0 && m_wndGrid.GetSelection().GetSelectedCount() == nRowCount) ? TRUE : FALSE);
	if (NeedsSelectionRow(m_rectResultArea.Width()) != m_bSelectionRowWrapped) {
		LayoutResultArea(m_rectResultArea);
		Invalidate();
		return;
	}
	int nActionsWidth = m_wndSelection.GetContentWidth();
	int nActionsTop = m_rectTableCard.top - SAGE_LEDGER_TABLE_GAP - SAGE_LEDGER_BAR_HEIGHT;
	m_wndSelection.MoveWindow(m_rectTableCard.right - nActionsWidth, nActionsTop, nActionsWidth, SAGE_LEDGER_BAR_HEIGHT);

	int nCountWidth = m_wndSelectionCount.GetContentWidth();
	int nCountRight = m_bSelectionRowWrapped ? m_rectTableCard.right : m_rectTableCard.right - nActionsWidth - SAGE_SELECTION_BAR_GAP;
	int nCountLeft = nCountRight - nCountWidth;
	m_wndSelectionCount.MoveWindow(nCountLeft, m_rectResultArea.top, nCountWidth, SAGE_LEDGER_BAR_HEIGHT);
	m_wndSummary.MoveWindow(m_rectResultArea.left, m_rectResultArea.top,
		nCountLeft - SAGE_SELECTION_BAR_GAP - m_rectResultArea.left, SAGE_LEDGER_BAR_HEIGHT);
}

void SageLedgerPanel::UpdateDetailLine() {
	int nRow = m_wndGrid.GetSelection().GetAnchorRow();
	const SageLedgerRecord* pRecord = m_wndGrid.GetSelection().IsSelected(nRow) ? FindRecord(nRow) : NULL;
	if (pRecord == NULL) {
		m_wndDetail.ClearContent();
		return;
	}
	std::vector<SageDetailLineItem> arrItems(3);
	arrItems[0].strLabel = SAGE_UI_LEDGER_LABEL_ITEM_NAME;
	arrItems[0].strValue = SageLedgerFormatter::FormatField(*pRecord, SAGE_LEDGER_VIEW_COL_ITEM_NAME);
	arrItems[0].bStretch = TRUE;
	arrItems[1].strLabel = SAGE_UI_LEDGER_LABEL_RECEIVING_NOTE;
	arrItems[1].strValue = SageLedgerFormatter::FormatField(*pRecord, SAGE_LEDGER_VIEW_COL_RECEIVING_NOTE);
	arrItems[2].strLabel = SAGE_UI_LEDGER_LABEL_MEMO;
	arrItems[2].strValue = SageLedgerFormatter::FormatField(*pRecord, SAGE_LEDGER_VIEW_COL_MEMO);
	m_wndDetail.SetContent(SageLedgerFormatter::FormatField(*pRecord, SAGE_LEDGER_VIEW_COL_ORDER_NO), arrItems);
}

void SageLedgerPanel::NotifyStatus(const CString& strStatus) {
	CWnd* pParent = GetParent();
	if (pParent == NULL || !::IsWindow(pParent->GetSafeHwnd()))
		return;
	pParent->SendMessage(WM_SAGE_WORKSPACE_STATUS, 0, reinterpret_cast<LPARAM>(strStatus.GetString()));
}
