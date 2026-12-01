#pragma once

#include "app/core/statement/SageStatementPublishDto.h"

class ISageStatementStore
{
public:
    virtual ~ISageStatementStore() {}

    virtual BOOL LoadCustomer(const CString& strCompany, const CString& strProfessor,
                              SageStatementCustomerDto& outCustomer, CString& strError) = 0;
    virtual BOOL LoadSources(const CString& strCompany, const CString& strProfessor,
                             std::vector<SageStatementSourceDto>& arrSources, CString& strError) = 0;
    virtual BOOL SaveIssuedStatement(const SageStatementCustomerDto& customer, const SageStatementDocumentDto& document,
                                     const CString& strFilePath, SageMoney nTotal, CString& strError) = 0;
};
