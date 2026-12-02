#pragma once

#include "pch.h"
#include "app/core/customer/ISageCustomerStore.h"
#include "app/infra/db/SqlContext.h"

class SageCustomerRepository : public ISageCustomerStore
{
public:
    explicit SageCustomerRepository(SqlContext* pSqlContext);

private:
    SageCustomerRepository(const SageCustomerRepository& rhs);
    SageCustomerRepository& operator=(const SageCustomerRepository& rhs);

public:
    virtual BOOL LoadCompanyNames(std::vector<SageCompanyNameDto>& arrCompanies, CString& strError);
    virtual BOOL LoadCustomerRules(std::vector<SageCustomerRuleDto>& arrCustomers, CString& strError);
    virtual BOOL SaveCompanyNames(const std::vector<SageCompanyNameDto>& arrCompanies, CString& strError);
    virtual BOOL SaveCustomerRules(const std::vector<SageCustomerRuleDto>& arrCustomers, CString& strError);

private:
    BOOL Prepare(const char* pszSql, sqlite3_stmt*& pStatement, CString& strError);
    BOOL StepDone(sqlite3_stmt* pStatement, CString& strError);
    BOOL BindOptionalText(sqlite3_stmt* pStatement, int nIndex, const CString& strValue, CString& strError);
    BOOL SaveCompanyName(const SageCompanyNameDto& company, CString& strError);
    BOOL SaveCustomerRule(const SageCustomerRuleDto& customer, CString& strError);
    BOOL FinishTransaction(BOOL bWritten, CString& strError);

private:
    SqlContext* m_pSqlContext;
};
