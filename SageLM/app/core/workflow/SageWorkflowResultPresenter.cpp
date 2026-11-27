#include "pch.h"
#include "app/core/workflow/SageWorkflowResultPresenter.h"
#include "SageDefine.h"
#include "app/common/SageJson.h"
#include "app/core/workflow/ISageWorkflowHandler.h"

namespace
{
	CString JsonExtractIntText(const CString& strJson, const CString& strKey) {
		std::string json = WideToUtf8(strJson);
		std::string key = WideToUtf8(strKey);
		std::string token = "\"" + key + "\"";
		size_t nKeyPos = json.find(token);
		if (nKeyPos == std::string::npos)
			return L"";

		size_t nColon = json.find(':', nKeyPos + token.size());
		if (nColon == std::string::npos)
			return L"";

		size_t nStart = nColon + 1;
		while (nStart < json.size() && (json[nStart] == ' ' || json[nStart] == '\t'))
			++nStart;

		size_t nEnd = nStart;
		while (nEnd < json.size() && json[nEnd] >= '0' && json[nEnd] <= '9')
			++nEnd;

		if (nEnd == nStart)
			return L"";
		return Utf8ToWide(json.substr(nStart, nEnd - nStart));
	}

}

SageResultRow::SageResultRow()
	: m_nSourceRowIndex(0) {}

BOOL SageWorkflowResultPresenter::BuildRows(
	ISageWorkflowHandler* pHandler,
	int nTaskType,
	const CString& strResponseJson,
	std::vector<SageResultRow>& outRows) {
	outRows.clear();

	BOOL bSuccess = JsonExtractBool(strResponseJson, L"success");

	if (!bSuccess) {
		AddRow(outRows, SAGE_UI_RESULT_STATUS, SAGE_UI_FAILED, SAGE_RESULT_STATUS_FAILED, L"");
		CString strCode = JsonExtractString(strResponseJson, L"code");
		CString strMessage = JsonExtractString(strResponseJson, L"message");
		AddRow(outRows, SAGE_UI_RESULT_ERROR, strCode, SAGE_RESULT_STATUS_ERROR, strMessage);
		return FALSE;
	}

	if (pHandler != NULL && pHandler->BuildResultRows(nTaskType, strResponseJson, outRows))
		return TRUE;

	AddRow(outRows, SAGE_UI_RESULT_STATUS, SAGE_UI_COMPLETED, SAGE_RESULT_STATUS_SUCCESS, L"");
	AddSummaryRows(strResponseJson, outRows);
	return TRUE;
}

void SageWorkflowResultPresenter::AddRow(
	std::vector<SageResultRow>& outRows,
	const CString& strField,
	const CString& strValue,
	const CString& strStatus,
	const CString& strReason) const {
	SageResultRow row;
	row.m_strField = strField;
	row.m_strValue = strValue;
	row.m_strStatus = strStatus;
	row.m_strReason = strReason;
	outRows.push_back(row);
}

void SageWorkflowResultPresenter::AddSummaryRows(
	const CString& strResponseJson,
	std::vector<SageResultRow>& outRows) const {
	CString strStatus = JsonExtractString(strResponseJson, L"status");
	CString strFileName = JsonExtractString(strResponseJson, L"fileName");
	CString strFolder = JsonExtractString(strResponseJson, L"outputFolder");
	CString strTotal = JsonExtractIntText(strResponseJson, L"totalFiles");
	CString strPassed = JsonExtractIntText(strResponseJson, L"passedFiles");
	CString strFailed = JsonExtractIntText(strResponseJson, L"failedFiles");

	if (!strStatus.IsEmpty())
		AddRow(outRows, SAGE_UI_RESULT_RESULT_LABEL, strStatus, strStatus, L"");
	if (!strTotal.IsEmpty())
		AddRow(outRows, SAGE_UI_RESULT_TOTAL_LABEL, strTotal, SAGE_RESULT_STATUS_SUMMARY, CString(SAGE_UI_RESULT_PASSED_PREFIX) + strPassed + SAGE_UI_RESULT_FAILED_SUFFIX + strFailed);
	if (!strFileName.IsEmpty())
		AddRow(outRows, SAGE_UI_RESULT_FILE, strFileName, SAGE_RESULT_STATUS_OUTPUT, L"");
	if (!strFolder.IsEmpty())
		AddRow(outRows, SAGE_UI_RESULT_FOLDER, strFolder, SAGE_RESULT_STATUS_OUTPUT, L"");
}
