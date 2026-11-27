#pragma once

class ISageWorkflowHandler;

struct SageResultRow
{
    SageResultRow();

    int m_nSourceRowIndex;
    CString m_strField;
    CString m_strValue;
    CString m_strStatus;
    CString m_strReason;
};

class SageWorkflowResultPresenter
{
public:
    BOOL BuildRows(
        ISageWorkflowHandler* pHandler,
        int nTaskType,
        const CString& strResponseJson,
        std::vector<SageResultRow>& outRows);

private:
    void AddRow(
        std::vector<SageResultRow>& outRows,
        const CString& strField,
        const CString& strValue,
        const CString& strStatus,
        const CString& strReason) const;

    void AddSummaryRows(
        const CString& strResponseJson,
        std::vector<SageResultRow>& outRows) const;
};
