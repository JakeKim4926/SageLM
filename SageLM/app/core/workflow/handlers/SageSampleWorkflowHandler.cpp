#include "pch.h"
#include "app/core/workflow/handlers/SageSampleWorkflowHandler.h"
#include "app/core/workflow/SageWorkflowResponse.h"
#include "app/common/SageJson.h"
#include "SageDefine.h"

namespace {

const SageWorkflowTab g_tabs[] = {
	{ SAGE_TAB_INDEX_INPUT, SAGE_UI_TAB_INPUT },
	{ SAGE_TAB_INDEX_DOCUMENT_RESULT, SAGE_UI_TAB_RESULT },
	{ SAGE_TAB_INDEX_DOCUMENT_HISTORY, SAGE_UI_TAB_HISTORY }
};

constexpr int SAGE_SAMPLE_TAB_COUNT = sizeof(g_tabs) / sizeof(g_tabs[0]);

CString GetFileName(const CString& strPath) {
	int nSeparator = strPath.ReverseFind(SAGE_PATH_SEPARATOR);
	if (nSeparator < 0)
		return strPath;
	return strPath.Mid(nSeparator + 1);
}

CString GetFolderPath(const CString& strPath) {
	int nSeparator = strPath.ReverseFind(SAGE_PATH_SEPARATOR);
	if (nSeparator < 0)
		return CString();
	return strPath.Left(nSeparator);
}

}

int SageSampleWorkflowHandler::GetWorkflowType() const {
	return SAGE_WORKFLOW_SAMPLE;
}

LPCWSTR SageSampleWorkflowHandler::GetHeaderTitle() const {
	return SAGE_UI_SAMPLE_NAME;
}

LPCWSTR SageSampleWorkflowHandler::GetInputSectionLabel() const {
	return SAGE_UI_SECTION_INPUT;
}

LPCWSTR SageSampleWorkflowHandler::GetActionButtonLabel() const {
	return SAGE_UI_SAMPLE_ACTION_BUTTON;
}

int SageSampleWorkflowHandler::GetTabCount() const {
	return SAGE_SAMPLE_TAB_COUNT;
}

const SageWorkflowTab& SageSampleWorkflowHandler::GetTab(int nVisualTabIndex) const {
	return g_tabs[nVisualTabIndex];
}

int SageSampleWorkflowHandler::GetResultColumnCount(int nTaskType) const {
	UNREFERENCED_PARAMETER(nTaskType);
	return SageWorkflowResultTable::GetGenericColumnCount();
}

const SageWorkflowColumn& SageSampleWorkflowHandler::GetResultColumn(int nTaskType, int nColumnIndex) const {
	UNREFERENCED_PARAMETER(nTaskType);
	return SageWorkflowResultTable::GetGenericColumn(nColumnIndex);
}

SageWorkflowResultStyle SageSampleWorkflowHandler::GetResultStyle(int nTaskType) const {
	UNREFERENCED_PARAMETER(nTaskType);
	SageWorkflowResultStyle style;
	return style;
}

BOOL SageSampleWorkflowHandler::UsesCustomResultTable(int nTaskType) const {
	UNREFERENCED_PARAMETER(nTaskType);
	return FALSE;
}

BOOL SageSampleWorkflowHandler::BuildResultSummary(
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

BOOL SageSampleWorkflowHandler::BuildResultTotals(
	int nTaskType,
	const std::vector<SageResultRow>& arrVisibleRows,
	std::vector<SageResultTotalCell>& outCells) const {
	UNREFERENCED_PARAMETER(nTaskType);
	UNREFERENCED_PARAMETER(arrVisibleRows);
	UNREFERENCED_PARAMETER(outCells);
	return FALSE;
}

int SageSampleWorkflowHandler::GetFilterCriteriaCount() const {
	return 0;
}

const SageWorkflowFilterCriteria& SageSampleWorkflowHandler::GetFilterCriteria(int nIndex) const {
	UNREFERENCED_PARAMETER(nIndex);
	static const SageWorkflowFilterCriteria criteria = {
		SAGE_FILTER_CRITERIA_NONE, SAGE_UI_RESULT_VALUE, SAGE_RESULT_FIELD_VALUE
	};
	return criteria;
}

LPCWSTR SageSampleWorkflowHandler::GetInputDialogTitle() const {
	return SAGE_UI_SAMPLE_INPUT_DIALOG_TITLE;
}

BOOL SageSampleWorkflowHandler::UsesInputTable() const {
	return FALSE;
}

BOOL SageSampleWorkflowHandler::RequiresOutputFolder() const {
	return TRUE;
}

LPCWSTR SageSampleWorkflowHandler::FindGenerateCompletedMessage() const {
	return SAGE_UI_SAMPLE_COMPLETED;
}

BOOL SageSampleWorkflowHandler::ValidateSelectedRows(
	int nSelectedCount, BOOL bHasSelectedRowNums, CString& strError) const {
	UNREFERENCED_PARAMETER(nSelectedCount);
	UNREFERENCED_PARAMETER(bHasSelectedRowNums);
	UNREFERENCED_PARAMETER(strError);
	return TRUE;
}

BOOL SageSampleWorkflowHandler::BuildRunConfirmation(int nTaskType, CString& strMessage) const {
	UNREFERENCED_PARAMETER(nTaskType);
	UNREFERENCED_PARAMETER(strMessage);
	return FALSE;
}

LPCWSTR SageSampleWorkflowHandler::GetRequestId(int nTaskType) const {
	UNREFERENCED_PARAMETER(nTaskType);
	return SAGE_REQUEST_SAMPLE_RUN;
}

CString SageSampleWorkflowHandler::RunTask(int nTaskType, const CString& strPayloadJson) const {
	UNREFERENCED_PARAMETER(nTaskType);

	CString strInputPath = JsonExtractString(strPayloadJson, SAGE_JSON_KEY_INPUT_PATH);
	CString strOutputFolder = JsonExtractString(strPayloadJson, SAGE_JSON_KEY_OUTPUT_FOLDER);
	if (strOutputFolder.IsEmpty())
		strOutputFolder = GetFolderPath(strInputPath);

	CString strPayload;
	strPayload.Format(
		SAGE_SAMPLE_PAYLOAD_FORMAT,
		SAGE_UI_SAMPLE_STATUS_DONE,
		JsonEscapeString(GetFileName(strInputPath)).GetString(),
		JsonEscapeString(strOutputFolder).GetString());

	return BuildSuccessResponse(SAGE_REQUEST_SAMPLE_RUN, strPayload);
}

BOOL SageSampleWorkflowHandler::BuildResultRows(
	int nTaskType,
	const CString& strResponseJson,
	std::vector<SageResultRow>& outRows) const {
	UNREFERENCED_PARAMETER(nTaskType);
	UNREFERENCED_PARAMETER(strResponseJson);
	UNREFERENCED_PARAMETER(outRows);
	return FALSE;
}
