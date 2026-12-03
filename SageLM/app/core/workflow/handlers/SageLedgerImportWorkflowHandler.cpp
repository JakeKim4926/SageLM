#include "pch.h"
#include "app/core/workflow/handlers/SageLedgerImportWorkflowHandler.h"
#include "app/core/workflow/SageWorkflowResponse.h"
#include "app/core/import/SageImportDefine.h"
#include "app/core/import/SageLedgerImporter.h"
#include "app/common/SageJson.h"
#include "SageDefine.h"

namespace {

const SageWorkflowTab g_tabs[] = {
	{ SAGE_TAB_INDEX_INPUT, SAGE_UI_TAB_INPUT },
	{ SAGE_TAB_INDEX_DOCUMENT_RESULT, SAGE_UI_TAB_RESULT },
	{ SAGE_TAB_INDEX_DOCUMENT_HISTORY, SAGE_UI_TAB_HISTORY }
};

constexpr int SAGE_LEDGER_IMPORT_TAB_COUNT = sizeof(g_tabs) / sizeof(g_tabs[0]);

struct SageSheetJsonKeys
{
	LPCWSTR pszSheet;
	LPCWSTR pszRead;
	LPCWSTR pszInserted;
	LPCWSTR pszSkipped;
	LPCWSTR pszSkippedEmpty;
	LPCWSTR pszSkippedResidue;
	LPCWSTR pszSkippedOther;
	LPCWSTR pszPreserved;
};

const SageSheetJsonKeys g_ledgerKeys = {
	SAGE_UI_LEDGER_IMPORT_SHEET_LEDGER,
	SAGE_JSON_KEY_LEDGER_READ,
	SAGE_JSON_KEY_LEDGER_INSERTED,
	SAGE_JSON_KEY_LEDGER_SKIPPED,
	SAGE_JSON_KEY_LEDGER_SKIPPED_EMPTY,
	SAGE_JSON_KEY_LEDGER_SKIPPED_RESIDUE,
	SAGE_JSON_KEY_LEDGER_SKIPPED_OTHER,
	SAGE_JSON_KEY_LEDGER_PRESERVED
};

const SageSheetJsonKeys g_prepaymentKeys = {
	SAGE_UI_LEDGER_IMPORT_SHEET_PREPAYMENT,
	SAGE_JSON_KEY_PREPAYMENT_READ,
	SAGE_JSON_KEY_PREPAYMENT_INSERTED,
	SAGE_JSON_KEY_PREPAYMENT_SKIPPED,
	SAGE_JSON_KEY_PREPAYMENT_SKIPPED_EMPTY,
	SAGE_JSON_KEY_PREPAYMENT_SKIPPED_RESIDUE,
	SAGE_JSON_KEY_PREPAYMENT_SKIPPED_OTHER,
	SAGE_JSON_KEY_PREPAYMENT_PRESERVED
};

void AppendJsonCount(CString& strJson, LPCWSTR pszKey, __int64 nValue) {
	if (strJson != SAGE_JSON_OBJECT_OPEN)
		strJson += SAGE_JSON_FIELD_SEPARATOR;
	CString strField;
	strField.Format(SAGE_JSON_STRING_FIELD_FORMAT, pszKey, nValue);
	strJson += strField;
}

void AppendSheetCounts(CString& strJson, const SageSheetJsonKeys& keys, const SageSheetImportCount& count) {
	AppendJsonCount(strJson, keys.pszRead, count.nRead);
	AppendJsonCount(strJson, keys.pszInserted, count.nInserted);
	AppendJsonCount(strJson, keys.pszSkipped, count.nSkipped);
	AppendJsonCount(strJson, keys.pszSkippedEmpty, count.nSkippedEmpty);
	AppendJsonCount(strJson, keys.pszSkippedResidue, count.nSkippedResidue);
	AppendJsonCount(strJson, keys.pszSkippedOther, count.nSkippedOther);
	AppendJsonCount(strJson, keys.pszPreserved, count.nPreservedCells);
}

CString BuildSummaryPayload(const SageImportSummary& summary) {
	CString strJson = SAGE_JSON_OBJECT_OPEN;
	AppendSheetCounts(strJson, g_ledgerKeys, summary.ledger);
	AppendSheetCounts(strJson, g_prepaymentKeys, summary.prepayment);
	AppendJsonCount(strJson, SAGE_JSON_KEY_UNIQUE_ITEMS, summary.nUniqueItems);
	AppendJsonCount(strJson, SAGE_JSON_KEY_PRICE_ITEMS, summary.nPriceItems);
	AppendJsonCount(strJson, SAGE_JSON_KEY_CELL_MEMOS, summary.nCellMemos);
	AppendJsonCount(strJson, SAGE_JSON_KEY_READ_MS, summary.nReadMilliseconds);
	AppendJsonCount(strJson, SAGE_JSON_KEY_WRITE_MS, summary.nWriteMilliseconds);
	strJson += SAGE_JSON_OBJECT_CLOSE;
	return strJson;
}

__int64 ExtractCount(const CString& strResponseJson, LPCWSTR pszKey) {
	return _wtoi64(JsonExtractString(strResponseJson, pszKey));
}

CString FormatSeconds(__int64 nMilliseconds) {
	CString strSeconds;
	strSeconds.Format(
		SAGE_UI_LEDGER_IMPORT_ELAPSED_FORMAT,
		nMilliseconds / SAGE_MILLISECONDS_PER_SECOND,
		nMilliseconds % SAGE_MILLISECONDS_PER_SECOND);
	return strSeconds;
}

void AddCountRow(
	std::vector<SageResultRow>& outRows,
	LPCWSTR pszSheet,
	LPCWSTR pszLabel,
	__int64 nValue,
	LPCWSTR pszReason) {
	SageResultRow row;
	if (pszSheet == NULL)
		row.m_strField = pszLabel;
	else
		row.m_strField.Format(SAGE_UI_LEDGER_IMPORT_FIELD_FORMAT, pszSheet, pszLabel);
	row.m_strValue = SageWorkflowResultTable::FormatAmountNumber(nValue);
	row.m_strStatus = SAGE_UI_COMPLETED;
	row.m_strReason = pszReason;
	outRows.push_back(row);
}

CString FormatCount(const CString& strResponseJson, LPCWSTR pszKey) {
	return SageWorkflowResultTable::FormatAmountNumber(ExtractCount(strResponseJson, pszKey));
}

void AddSheetRows(std::vector<SageResultRow>& outRows, const CString& strResponseJson, const SageSheetJsonKeys& keys) {
	CString strSkippedReason;
	strSkippedReason.Format(SAGE_UI_LEDGER_IMPORT_SKIPPED_REASON_FORMAT,
		FormatCount(strResponseJson, keys.pszSkippedEmpty).GetString(),
		FormatCount(strResponseJson, keys.pszSkippedResidue).GetString(),
		FormatCount(strResponseJson, keys.pszSkippedOther).GetString());

	AddCountRow(outRows, keys.pszSheet, SAGE_UI_LEDGER_IMPORT_READ_ROWS, ExtractCount(strResponseJson, keys.pszRead), L"");
	AddCountRow(outRows, keys.pszSheet, SAGE_UI_LEDGER_IMPORT_INSERTED_ROWS, ExtractCount(strResponseJson, keys.pszInserted), L"");
	AddCountRow(outRows, keys.pszSheet, SAGE_UI_LEDGER_IMPORT_SKIPPED_ROWS,
		ExtractCount(strResponseJson, keys.pszSkipped), strSkippedReason.GetString());
	AddCountRow(outRows, keys.pszSheet, SAGE_UI_LEDGER_IMPORT_PRESERVED_CELLS,
		ExtractCount(strResponseJson, keys.pszPreserved), SAGE_UI_LEDGER_IMPORT_PRESERVED_REASON);
}

}

SageLedgerImportWorkflowHandler::SageLedgerImportWorkflowHandler()
	: m_pReader(NULL)
	, m_pStore(NULL) {
}

void SageLedgerImportWorkflowHandler::Connect(ISageWorkbookReader* pReader, ISageLedgerImportStore* pStore) {
	m_pReader = pReader;
	m_pStore = pStore;
}

int SageLedgerImportWorkflowHandler::GetWorkflowType() const {
	return SAGE_WORKFLOW_LEDGER_IMPORT;
}

LPCWSTR SageLedgerImportWorkflowHandler::GetHeaderTitle() const {
	return SAGE_UI_LEDGER_IMPORT_NAME;
}

LPCWSTR SageLedgerImportWorkflowHandler::GetInputSectionLabel() const {
	return SAGE_UI_SECTION_INPUT;
}

LPCWSTR SageLedgerImportWorkflowHandler::GetActionButtonLabel() const {
	return SAGE_UI_LEDGER_IMPORT_ACTION_BUTTON;
}

int SageLedgerImportWorkflowHandler::GetTabCount() const {
	return SAGE_LEDGER_IMPORT_TAB_COUNT;
}

const SageWorkflowTab& SageLedgerImportWorkflowHandler::GetTab(int nVisualTabIndex) const {
	return g_tabs[nVisualTabIndex];
}

int SageLedgerImportWorkflowHandler::GetResultColumnCount(int nTaskType) const {
	UNREFERENCED_PARAMETER(nTaskType);
	return SageWorkflowResultTable::GetGenericColumnCount();
}

const SageWorkflowColumn& SageLedgerImportWorkflowHandler::GetResultColumn(int nTaskType, int nColumnIndex) const {
	UNREFERENCED_PARAMETER(nTaskType);
	return SageWorkflowResultTable::GetGenericColumn(nColumnIndex);
}

SageWorkflowResultStyle SageLedgerImportWorkflowHandler::GetResultStyle(int nTaskType) const {
	UNREFERENCED_PARAMETER(nTaskType);
	SageWorkflowResultStyle style;
	return style;
}

BOOL SageLedgerImportWorkflowHandler::UsesCustomResultTable(int nTaskType) const {
	UNREFERENCED_PARAMETER(nTaskType);
	return FALSE;
}

BOOL SageLedgerImportWorkflowHandler::BuildResultSummary(
	int nTaskType,
	const std::vector<SageResultRow>& arrVisibleRows,
	const CString& strResponseJson,
	std::vector<SageResultSummaryItem>& outItems) const {
	UNREFERENCED_PARAMETER(nTaskType);
	UNREFERENCED_PARAMETER(arrVisibleRows);
	UNREFERENCED_PARAMETER(strResponseJson);
	UNREFERENCED_PARAMETER(outItems);
	return FALSE;
}

BOOL SageLedgerImportWorkflowHandler::BuildResultTotals(
	int nTaskType,
	const std::vector<SageResultRow>& arrVisibleRows,
	std::vector<SageResultTotalCell>& outCells) const {
	UNREFERENCED_PARAMETER(nTaskType);
	UNREFERENCED_PARAMETER(arrVisibleRows);
	UNREFERENCED_PARAMETER(outCells);
	return FALSE;
}

int SageLedgerImportWorkflowHandler::GetFilterCriteriaCount() const {
	return 0;
}

const SageWorkflowFilterCriteria& SageLedgerImportWorkflowHandler::GetFilterCriteria(int nIndex) const {
	UNREFERENCED_PARAMETER(nIndex);
	static const SageWorkflowFilterCriteria criteria = {
		SAGE_FILTER_CRITERIA_NONE, SAGE_UI_RESULT_VALUE, SAGE_RESULT_FIELD_VALUE
	};
	return criteria;
}

LPCWSTR SageLedgerImportWorkflowHandler::GetInputDialogTitle() const {
	return SAGE_UI_LEDGER_IMPORT_INPUT_DIALOG_TITLE;
}

BOOL SageLedgerImportWorkflowHandler::UsesInputTable() const {
	return FALSE;
}

BOOL SageLedgerImportWorkflowHandler::RequiresOutputFolder() const {
	return FALSE;
}

BOOL SageLedgerImportWorkflowHandler::ChangesStoredData() const {
	return TRUE;
}

LPCWSTR SageLedgerImportWorkflowHandler::FindGenerateCompletedMessage() const {
	return SAGE_UI_LEDGER_IMPORT_COMPLETED;
}

BOOL SageLedgerImportWorkflowHandler::ValidateSelectedRows(
	int nSelectedCount, BOOL bHasSelectedRowNums, CString& strError) const {
	UNREFERENCED_PARAMETER(nSelectedCount);
	UNREFERENCED_PARAMETER(bHasSelectedRowNums);
	UNREFERENCED_PARAMETER(strError);
	return TRUE;
}

BOOL SageLedgerImportWorkflowHandler::BuildRunConfirmation(int nTaskType, CString& strMessage) const {
	UNREFERENCED_PARAMETER(nTaskType);
	if (m_pStore == NULL)
		return FALSE;

	BOOL bHasData = FALSE;
	CString strError;
	if (m_pStore->HasLedgerData(bHasData, strError) && !bHasData)
		return FALSE;
	strMessage = SAGE_UI_LEDGER_IMPORT_CONFIRM_REPLACE;
	return TRUE;
}

LPCWSTR SageLedgerImportWorkflowHandler::GetRequestId(int nTaskType) const {
	UNREFERENCED_PARAMETER(nTaskType);
	return SAGE_REQUEST_LEDGER_IMPORT;
}

CString SageLedgerImportWorkflowHandler::RunTask(int nTaskType, const CString& strPayloadJson) const {
	UNREFERENCED_PARAMETER(nTaskType);
	if (m_pReader == NULL || m_pStore == NULL) {
		return BuildErrorResponse(
			SAGE_REQUEST_LEDGER_IMPORT,
			SAGE_ERROR_CODE_LEDGER_IMPORT_NOT_CONNECTED,
			SAGE_UI_LEDGER_IMPORT_NOT_CONNECTED);
	}

	CString strInputPath = JsonExtractString(strPayloadJson, SAGE_JSON_KEY_INPUT_PATH);
	SageLedgerImporter importer(*m_pReader, *m_pStore);
	SageImportSummary summary;
	CString strError;
	if (!importer.Run(strInputPath, summary, strError))
		return BuildErrorResponse(SAGE_REQUEST_LEDGER_IMPORT, SAGE_ERROR_CODE_LEDGER_IMPORT_FAILED, strError);

	return BuildSuccessResponse(SAGE_REQUEST_LEDGER_IMPORT, BuildSummaryPayload(summary));
}

BOOL SageLedgerImportWorkflowHandler::BuildResultRows(
	int nTaskType,
	const CString& strResponseJson,
	std::vector<SageResultRow>& outRows) const {
	UNREFERENCED_PARAMETER(nTaskType);
	AddSheetRows(outRows, strResponseJson, g_ledgerKeys);
	AddSheetRows(outRows, strResponseJson, g_prepaymentKeys);
	AddCountRow(outRows, NULL, SAGE_UI_LEDGER_IMPORT_UNIQUE_ITEMS,
		ExtractCount(strResponseJson, SAGE_JSON_KEY_UNIQUE_ITEMS), L"");
	AddCountRow(outRows, NULL, SAGE_UI_LEDGER_IMPORT_PRICE_ITEMS,
		ExtractCount(strResponseJson, SAGE_JSON_KEY_PRICE_ITEMS), SAGE_UI_LEDGER_IMPORT_PRICE_REASON);
	AddCountRow(outRows, NULL, SAGE_UI_LEDGER_IMPORT_CELL_MEMOS,
		ExtractCount(strResponseJson, SAGE_JSON_KEY_CELL_MEMOS), L"");

	__int64 nReadMs = ExtractCount(strResponseJson, SAGE_JSON_KEY_READ_MS);
	__int64 nWriteMs = ExtractCount(strResponseJson, SAGE_JSON_KEY_WRITE_MS);
	SageResultRow elapsedRow;
	elapsedRow.m_strField = SAGE_UI_LEDGER_IMPORT_ELAPSED;
	elapsedRow.m_strValue = FormatSeconds(nReadMs + nWriteMs);
	elapsedRow.m_strStatus = SAGE_UI_COMPLETED;
	elapsedRow.m_strReason.Format(SAGE_UI_LEDGER_IMPORT_ELAPSED_DETAIL_FORMAT,
		FormatSeconds(nReadMs).GetString(), FormatSeconds(nWriteMs).GetString());
	outRows.push_back(elapsedRow);
	return TRUE;
}
