#pragma once

#include "app/core/statement/ISageStatementStore.h"
#include "app/core/statement/ISageStatementWriter.h"
#include "app/core/statement/ISageStatementPublishListener.h"

namespace SageStatementPublisher {
    BOOL LoadTargets(ISageStatementStore& store, const CString& strCompany, const CString& strProfessor,
                     SageStatementCustomerDto& outCustomer, SageStatementTargetsDto& outTargets, CString& strError);
    void Publish(ISageStatementStore& store, ISageStatementWriter& writer, const SageStatementPublishRequestDto& request,
                 SageStatementPublishResultDto& outResult);
    void Publish(ISageStatementStore& store, ISageStatementWriter& writer, const SageStatementPublishRequestDto& request,
                 ISageStatementPublishListener& listener, SageStatementPublishResultDto& outResult);
    void PickFreeFileName(ISageStatementWriter& writer, const SageStatementPublishRequestDto& request, const CString& strIsoDate,
                          std::map<CString, int>& mapNextFileNumbers, SageStatementFileResultDto& outFile);
    CString BuildFilePath(const CString& strFolder, const CString& strFileName);
}
