#include "pch.h"
#include "app/infra/db/SageCustomerRepository.h"
#include "app/infra/db/RepositoryHelper.h"

namespace {

constexpr const char* SAGE_CUSTOMER_SQL_COMPANIES =
    "SELECT n.name, c.formal_name, c.file_short_name, n.professor_count FROM ("
    "SELECT company AS name, COUNT(DISTINCT professor) AS professor_count FROM SageOrderItem "
    "WHERE company IS NOT NULL AND trim(company) <> '' GROUP BY company "
    "UNION ALL SELECT ledger_name, 0 FROM SageCompany WHERE ledger_name NOT IN "
    "(SELECT company FROM SageOrderItem WHERE company IS NOT NULL)) n "
    "LEFT JOIN SageCompany c ON c.ledger_name = n.name";
constexpr const char* SAGE_CUSTOMER_SQL_RULES =
    "SELECT p.company, p.professor, IFNULL(cu.split_rule_enabled, 0), "
    "(SELECT MAX(d.issue_date) FROM SageIssuedDocument d WHERE d.doc_type = ? AND d.company = p.company "
    "AND IFNULL(d.professor, '') = p.professor) FROM ("
    "SELECT DISTINCT company, IFNULL(professor, '') AS professor FROM SageOrderItem "
    "WHERE company IS NOT NULL AND trim(company) <> '') p "
    "LEFT JOIN SageCompany co ON co.ledger_name = p.company "
    "LEFT JOIN SageCustomer cu ON cu.company_id = co.id AND cu.professor = p.professor";
constexpr const char* SAGE_CUSTOMER_SQL_UPSERT_COMPANY =
    "INSERT INTO SageCompany (ledger_name, formal_name, file_short_name) VALUES (?, ?, ?) "
    "ON CONFLICT(ledger_name) DO UPDATE SET formal_name = excluded.formal_name, file_short_name = excluded.file_short_name";
constexpr const char* SAGE_CUSTOMER_SQL_ENSURE_COMPANY =
    "INSERT INTO SageCompany (ledger_name) VALUES (?) ON CONFLICT(ledger_name) DO NOTHING";
constexpr const char* SAGE_CUSTOMER_SQL_UPSERT_RULE =
    "INSERT INTO SageCustomer (company_id, professor, split_rule_enabled) "
    "VALUES ((SELECT id FROM SageCompany WHERE ledger_name = ?), ?, ?) "
    "ON CONFLICT(company_id, professor) DO UPDATE SET split_rule_enabled = excluded.split_rule_enabled";
constexpr LPCWSTR SAGE_UI_CUSTOMER_DB_CLOSED = L"SQLite DB가 열려 있지 않습니다.";

enum SageCompanyColumn
{
    SAGE_COMPANY_COL_NAME,
    SAGE_COMPANY_COL_FORMAL,
    SAGE_COMPANY_COL_SHORT,
    SAGE_COMPANY_COL_PROFESSOR_COUNT
};

enum SageCustomerColumn
{
    SAGE_CUSTOMER_COL_COMPANY,
    SAGE_CUSTOMER_COL_PROFESSOR,
    SAGE_CUSTOMER_COL_SPLIT,
    SAGE_CUSTOMER_COL_LAST_DATE
};

enum SageCustomerParam
{
    SAGE_CUSTOMER_PARAM_FIRST = 1,
    SAGE_CUSTOMER_PARAM_SECOND,
    SAGE_CUSTOMER_PARAM_THIRD
};

constexpr int SAGE_CUSTOMER_DB_SPLIT_ON = 1;
constexpr int SAGE_CUSTOMER_DB_SPLIT_OFF = 0;

}

SageCustomerRepository::SageCustomerRepository(SqlContext* pSqlContext)
    : m_pSqlContext(pSqlContext) {
}

BOOL SageCustomerRepository::Prepare(const char* pszSql, sqlite3_stmt*& pStatement, CString& strError) {
    pStatement = NULL;
    if (m_pSqlContext == NULL || !m_pSqlContext->IsOpened()) {
        strError = SAGE_UI_CUSTOMER_DB_CLOSED;
        return FALSE;
    }
    if (sqlite3_prepare_v2(m_pSqlContext->GetDb(), pszSql, -1, &pStatement, NULL) != SQLITE_OK) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageCustomerRepository::StepDone(sqlite3_stmt* pStatement, CString& strError) {
    int nResult = sqlite3_step(pStatement);
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageCustomerRepository::BindOptionalText(sqlite3_stmt* pStatement, int nIndex, const CString& strValue, CString& strError) {
    if (strValue.IsEmpty())
        return RepositoryHelper::BindNull(pStatement, nIndex, strError);
    return RepositoryHelper::BindText(pStatement, nIndex, strValue, strError);
}

BOOL SageCustomerRepository::LoadCompanyNames(std::vector<SageCompanyNameDto>& arrCompanies, CString& strError) {
    arrCompanies.clear();
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_CUSTOMER_SQL_COMPANIES, pStatement, strError))
        return FALSE;
    int nResult = SQLITE_ROW;
    while ((nResult = sqlite3_step(pStatement)) == SQLITE_ROW) {
        SageCompanyNameDto company;
        company.strLedgerName = RepositoryHelper::GetColumnText(pStatement, SAGE_COMPANY_COL_NAME);
        company.strFormalName = RepositoryHelper::GetColumnText(pStatement, SAGE_COMPANY_COL_FORMAL);
        company.strFileShortName = RepositoryHelper::GetColumnText(pStatement, SAGE_COMPANY_COL_SHORT);
        company.nProfessorCount = sqlite3_column_int(pStatement, SAGE_COMPANY_COL_PROFESSOR_COUNT);
        arrCompanies.push_back(company);
    }
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageCustomerRepository::LoadCustomerRules(std::vector<SageCustomerRuleDto>& arrCustomers, CString& strError) {
    arrCustomers.clear();
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_CUSTOMER_SQL_RULES, pStatement, strError))
        return FALSE;
    if (!RepositoryHelper::BindInt(pStatement, SAGE_CUSTOMER_PARAM_FIRST, SAGE_ISSUED_DOC_STATEMENT, strError)) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    int nResult = SQLITE_ROW;
    while ((nResult = sqlite3_step(pStatement)) == SQLITE_ROW) {
        SageCustomerRuleDto customer;
        customer.strCompany = RepositoryHelper::GetColumnText(pStatement, SAGE_CUSTOMER_COL_COMPANY);
        customer.strProfessor = RepositoryHelper::GetColumnText(pStatement, SAGE_CUSTOMER_COL_PROFESSOR);
        customer.bSplitRule = (sqlite3_column_int(pStatement, SAGE_CUSTOMER_COL_SPLIT) == SAGE_CUSTOMER_DB_SPLIT_ON) ? TRUE : FALSE;
        customer.strLastStatementDate = RepositoryHelper::GetColumnText(pStatement, SAGE_CUSTOMER_COL_LAST_DATE);
        arrCustomers.push_back(customer);
    }
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageCustomerRepository::FinishTransaction(BOOL bWritten, CString& strError) {
    CString strRollbackError;
    if (!bWritten || !m_pSqlContext->Commit(strError)) {
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }
    return TRUE;
}

BOOL SageCustomerRepository::SaveCompanyName(const SageCompanyNameDto& company, CString& strError) {
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_CUSTOMER_SQL_UPSERT_COMPANY, pStatement, strError))
        return FALSE;
    if (!RepositoryHelper::BindText(pStatement, SAGE_CUSTOMER_PARAM_FIRST, company.strLedgerName, strError)
        || !BindOptionalText(pStatement, SAGE_CUSTOMER_PARAM_SECOND, company.strFormalName, strError)
        || !BindOptionalText(pStatement, SAGE_CUSTOMER_PARAM_THIRD, company.strFileShortName, strError)) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    return StepDone(pStatement, strError);
}

BOOL SageCustomerRepository::SaveCompanyNames(const std::vector<SageCompanyNameDto>& arrCompanies, CString& strError) {
    if (arrCompanies.empty())
        return TRUE;
    if (m_pSqlContext == NULL || !m_pSqlContext->IsOpened() || !m_pSqlContext->BeginTransaction(strError))
        return FALSE;
    BOOL bWritten = TRUE;
    for (size_t i = 0; i < arrCompanies.size() && bWritten; ++i)
        bWritten = SaveCompanyName(arrCompanies[i], strError);
    return FinishTransaction(bWritten, strError);
}

BOOL SageCustomerRepository::SaveCustomerRule(const SageCustomerRuleDto& customer, CString& strError) {
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_CUSTOMER_SQL_ENSURE_COMPANY, pStatement, strError))
        return FALSE;
    if (!RepositoryHelper::BindText(pStatement, SAGE_CUSTOMER_PARAM_FIRST, customer.strCompany, strError)) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    if (!StepDone(pStatement, strError) || !Prepare(SAGE_CUSTOMER_SQL_UPSERT_RULE, pStatement, strError))
        return FALSE;
    if (!RepositoryHelper::BindText(pStatement, SAGE_CUSTOMER_PARAM_FIRST, customer.strCompany, strError)
        || !RepositoryHelper::BindText(pStatement, SAGE_CUSTOMER_PARAM_SECOND, customer.strProfessor, strError)
        || !RepositoryHelper::BindInt(pStatement, SAGE_CUSTOMER_PARAM_THIRD,
                                      customer.bSplitRule ? SAGE_CUSTOMER_DB_SPLIT_ON : SAGE_CUSTOMER_DB_SPLIT_OFF, strError)) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    return StepDone(pStatement, strError);
}

BOOL SageCustomerRepository::SaveCustomerRules(const std::vector<SageCustomerRuleDto>& arrCustomers, CString& strError) {
    if (arrCustomers.empty())
        return TRUE;
    if (m_pSqlContext == NULL || !m_pSqlContext->IsOpened() || !m_pSqlContext->BeginTransaction(strError))
        return FALSE;
    BOOL bWritten = TRUE;
    for (size_t i = 0; i < arrCustomers.size() && bWritten; ++i)
        bWritten = SaveCustomerRule(arrCustomers[i], strError);
    return FinishTransaction(bWritten, strError);
}
