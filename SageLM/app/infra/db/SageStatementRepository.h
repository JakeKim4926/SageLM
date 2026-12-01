#pragma once

#include "pch.h"
#include "app/core/statement/ISageStatementStore.h"
#include "app/infra/db/SqlContext.h"

class SageStatementRepository : public ISageStatementStore
{
public:
    explicit SageStatementRepository(SqlContext* pSqlContext);

private:
    SageStatementRepository(const SageStatementRepository& rhs);
    SageStatementRepository& operator=(const SageStatementRepository& rhs);

public:
    virtual BOOL LoadCustomer(const CString& strCompany, const CString& strProfessor,
                              SageStatementCustomerDto& outCustomer, CString& strError);
    virtual BOOL LoadSources(const CString& strCompany, const CString& strProfessor,
                             std::vector<SageStatementSourceDto>& arrSources, CString& strError);
    virtual BOOL SaveIssuedStatement(const SageStatementCustomerDto& customer, const SageStatementDocumentDto& document,
                                     const CString& strFilePath, SageMoney nTotal, CString& strError);

private:
    BOOL Prepare(const char* pszSql, sqlite3_stmt*& pStatement, CString& strError);
    BOOL InsertIssuedDocument(const SageStatementCustomerDto& customer, const SageStatementDocumentDto& document,
                              const CString& strFilePath, SageMoney nTotal, CString& strError);
    BOOL InsertIssuedItems(__int64 nDocumentId, const SageStatementDocumentDto& document, CString& strError);

private:
    SqlContext* m_pSqlContext;
};
