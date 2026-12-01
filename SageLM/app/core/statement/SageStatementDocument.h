#pragma once

#include "app/core/statement/SageStatementPublishDto.h"

namespace SageStatementDocument {
    void BuildTargets(const std::vector<SageStatementSourceDto>& arrSources, SageStatementTargetsDto& outTargets);
    CString BuildDateText(const CString& strIsoDate);
    CString BuildRecipientText(const CString& strFormalName);
    CString BuildAmountText(SageMoney nTotal);
    CString BuildFileName(const SageStatementCustomerDto& customer, const CString& strIsoDate, int nFileNumber);
    SageStatementFileContentDto BuildFileContent(const SageStatementCustomerDto& customer, const SageStatementDocumentDto& document);
    BOOL HasCustomerNames(const SageStatementCustomerDto& customer);
}
