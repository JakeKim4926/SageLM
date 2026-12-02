#include "pch.h"
#include "app/infra/db/SageStatementRepository.h"
#include "app/infra/db/RepositoryHelper.h"
#include "app/core/import/SageImportDefine.h"

namespace {

constexpr const char* SAGE_STATEMENT_SQL_CUSTOMER =
    "SELECT formal_name, file_short_name FROM SageCompany WHERE ledger_name = ?";
constexpr const char* SAGE_STATEMENT_SQL_SOURCES =
    "SELECT o.id, o.order_no, o.item_name, o.unit, o.quantity, o.unit_price, "
    "IFNULL((SELECT SUM(di.quantity) FROM SageIssuedDocumentItem di "
    "JOIN SageIssuedDocument d ON d.id = di.document_id "
    "WHERE di.order_item_id = o.id AND d.doc_type = ?), 0) "
    "FROM SageOrderItem o WHERE o.status = ? AND o.company = ? AND IFNULL(o.professor, '') = ?";
constexpr const char* SAGE_STATEMENT_SQL_INSERT_DOCUMENT =
    "INSERT INTO SageIssuedDocument (doc_type, issue_date, company, professor, total, file_path) "
    "VALUES (?, ?, ?, ?, ?, ?)";
constexpr const char* SAGE_STATEMENT_SQL_INSERT_ITEM =
    "INSERT INTO SageIssuedDocumentItem (document_id, order_item_id, order_no, quantity) VALUES (?, ?, ?, ?)";
constexpr LPCWSTR SAGE_UI_STATEMENT_DB_CLOSED = L"SQLite DB가 열려 있지 않습니다.";

enum SageStatementCustomerColumn
{
    SAGE_STATEMENT_CUSTOMER_COL_FORMAL,
    SAGE_STATEMENT_CUSTOMER_COL_SHORT
};

enum SageStatementSourceColumn
{
    SAGE_STATEMENT_SOURCE_COL_ID,
    SAGE_STATEMENT_SOURCE_COL_ORDER_NO,
    SAGE_STATEMENT_SOURCE_COL_ITEM_NAME,
    SAGE_STATEMENT_SOURCE_COL_UNIT,
    SAGE_STATEMENT_SOURCE_COL_QUANTITY,
    SAGE_STATEMENT_SOURCE_COL_UNIT_PRICE,
    SAGE_STATEMENT_SOURCE_COL_ISSUED
};

enum SageStatementSourceParam
{
    SAGE_STATEMENT_SOURCE_PARAM_DOC_TYPE = 1,
    SAGE_STATEMENT_SOURCE_PARAM_STATUS,
    SAGE_STATEMENT_SOURCE_PARAM_COMPANY,
    SAGE_STATEMENT_SOURCE_PARAM_PROFESSOR
};

enum SageStatementDocumentParam
{
    SAGE_STATEMENT_DOC_PARAM_TYPE = 1,
    SAGE_STATEMENT_DOC_PARAM_DATE,
    SAGE_STATEMENT_DOC_PARAM_COMPANY,
    SAGE_STATEMENT_DOC_PARAM_PROFESSOR,
    SAGE_STATEMENT_DOC_PARAM_TOTAL,
    SAGE_STATEMENT_DOC_PARAM_PATH
};

enum SageStatementItemParam
{
    SAGE_STATEMENT_ITEM_PARAM_DOCUMENT = 1,
    SAGE_STATEMENT_ITEM_PARAM_ORDER_ITEM,
    SAGE_STATEMENT_ITEM_PARAM_ORDER_NO,
    SAGE_STATEMENT_ITEM_PARAM_QUANTITY
};

constexpr int SAGE_STATEMENT_CUSTOMER_PARAM_COMPANY = 1;

void ReadSource(sqlite3_stmt* pStatement, SageStatementSourceDto& source) {
    source.m_nOrderItemId = sqlite3_column_int64(pStatement, SAGE_STATEMENT_SOURCE_COL_ID);
    source.m_strOrderNo = RepositoryHelper::GetColumnText(pStatement, SAGE_STATEMENT_SOURCE_COL_ORDER_NO);
    source.m_strItemName = RepositoryHelper::GetColumnText(pStatement, SAGE_STATEMENT_SOURCE_COL_ITEM_NAME);
    source.m_strUnit = RepositoryHelper::GetColumnText(pStatement, SAGE_STATEMENT_SOURCE_COL_UNIT);
    source.m_bHasQuantity = RepositoryHelper::IsColumnNull(pStatement, SAGE_STATEMENT_SOURCE_COL_QUANTITY) ? FALSE : TRUE;
    source.m_nQuantity = sqlite3_column_int(pStatement, SAGE_STATEMENT_SOURCE_COL_QUANTITY);
    source.m_bHasUnitPrice = RepositoryHelper::IsColumnNull(pStatement, SAGE_STATEMENT_SOURCE_COL_UNIT_PRICE) ? FALSE : TRUE;
    source.m_nUnitPrice = sqlite3_column_int64(pStatement, SAGE_STATEMENT_SOURCE_COL_UNIT_PRICE);
    source.m_nIssuedQuantity = sqlite3_column_int(pStatement, SAGE_STATEMENT_SOURCE_COL_ISSUED);
}

}

SageStatementRepository::SageStatementRepository(SqlContext* pSqlContext)
    : m_pSqlContext(pSqlContext) {
}

BOOL SageStatementRepository::Prepare(const char* pszSql, sqlite3_stmt*& pStatement, CString& strError) {
    pStatement = NULL;
    if (m_pSqlContext == NULL || !m_pSqlContext->IsOpened()) {
        strError = SAGE_UI_STATEMENT_DB_CLOSED;
        return FALSE;
    }
    if (sqlite3_prepare_v2(m_pSqlContext->GetDb(), pszSql, -1, &pStatement, NULL) != SQLITE_OK) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageStatementRepository::LoadCustomer(const CString& strCompany, const CString& strProfessor,
                                           SageStatementCustomerDto& outCustomer, CString& strError) {
    outCustomer = SageStatementCustomerDto();
    outCustomer.m_strCompany = strCompany;
    outCustomer.m_strProfessor = strProfessor;
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_STATEMENT_SQL_CUSTOMER, pStatement, strError))
        return FALSE;
    if (!RepositoryHelper::BindText(pStatement, SAGE_STATEMENT_CUSTOMER_PARAM_COMPANY, strCompany, strError)) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    int nResult = sqlite3_step(pStatement);
    if (nResult == SQLITE_ROW) {
        outCustomer.m_strFormalName = RepositoryHelper::GetColumnText(pStatement, SAGE_STATEMENT_CUSTOMER_COL_FORMAL);
        outCustomer.m_strFileShortName = RepositoryHelper::GetColumnText(pStatement, SAGE_STATEMENT_CUSTOMER_COL_SHORT);
    }
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_ROW && nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageStatementRepository::LoadSources(const CString& strCompany, const CString& strProfessor,
                                          std::vector<SageStatementSourceDto>& arrSources, CString& strError) {
    arrSources.clear();
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_STATEMENT_SQL_SOURCES, pStatement, strError))
        return FALSE;
    BOOL bBound = RepositoryHelper::BindInt(pStatement, SAGE_STATEMENT_SOURCE_PARAM_DOC_TYPE, SAGE_ISSUED_DOC_STATEMENT, strError)
        && RepositoryHelper::BindInt(pStatement, SAGE_STATEMENT_SOURCE_PARAM_STATUS, SAGE_ORDER_STATUS_CONFIRMED, strError)
        && RepositoryHelper::BindText(pStatement, SAGE_STATEMENT_SOURCE_PARAM_COMPANY, strCompany, strError)
        && RepositoryHelper::BindText(pStatement, SAGE_STATEMENT_SOURCE_PARAM_PROFESSOR, strProfessor, strError);
    if (!bBound) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    int nResult = SQLITE_ROW;
    while ((nResult = sqlite3_step(pStatement)) == SQLITE_ROW) {
        SageStatementSourceDto source;
        ReadSource(pStatement, source);
        arrSources.push_back(source);
    }
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageStatementRepository::SaveIssuedStatement(const SageStatementCustomerDto& customer,
                                                  const SageStatementDocumentDto& document, const CString& strFilePath,
                                                  SageMoney nTotal, CString& strError) {
    if (m_pSqlContext == NULL || !m_pSqlContext->BeginTransaction(strError))
        return FALSE;
    CString strRollbackError;
    if (!InsertIssuedDocument(customer, document, strFilePath, nTotal, strError)) {
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }
    if (!m_pSqlContext->Commit(strError)) {
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }
    return TRUE;
}

BOOL SageStatementRepository::InsertIssuedDocument(const SageStatementCustomerDto& customer,
                                                   const SageStatementDocumentDto& document, const CString& strFilePath,
                                                   SageMoney nTotal, CString& strError) {
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_STATEMENT_SQL_INSERT_DOCUMENT, pStatement, strError))
        return FALSE;
    BOOL bBound = RepositoryHelper::BindInt(pStatement, SAGE_STATEMENT_DOC_PARAM_TYPE, SAGE_ISSUED_DOC_STATEMENT, strError)
        && RepositoryHelper::BindText(pStatement, SAGE_STATEMENT_DOC_PARAM_DATE, document.m_strDate, strError)
        && RepositoryHelper::BindText(pStatement, SAGE_STATEMENT_DOC_PARAM_COMPANY, customer.m_strCompany, strError)
        && RepositoryHelper::BindText(pStatement, SAGE_STATEMENT_DOC_PARAM_PROFESSOR, customer.m_strProfessor, strError)
        && RepositoryHelper::BindInt64(pStatement, SAGE_STATEMENT_DOC_PARAM_TOTAL, nTotal, strError)
        && RepositoryHelper::BindText(pStatement, SAGE_STATEMENT_DOC_PARAM_PATH, strFilePath, strError);
    if (!bBound) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    int nResult = sqlite3_step(pStatement);
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return InsertIssuedItems(sqlite3_last_insert_rowid(m_pSqlContext->GetDb()), document, strError);
}

BOOL SageStatementRepository::InsertIssuedItems(__int64 nDocumentId, const SageStatementDocumentDto& document,
                                                CString& strError) {
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_STATEMENT_SQL_INSERT_ITEM, pStatement, strError))
        return FALSE;
    for (const SageStatementItemDto& item : document.m_arrLines) {
        sqlite3_reset(pStatement);
        BOOL bBound = RepositoryHelper::BindInt64(pStatement, SAGE_STATEMENT_ITEM_PARAM_DOCUMENT, nDocumentId, strError)
            && RepositoryHelper::BindInt64(pStatement, SAGE_STATEMENT_ITEM_PARAM_ORDER_ITEM, item.m_nOrderItemId, strError)
            && RepositoryHelper::BindText(pStatement, SAGE_STATEMENT_ITEM_PARAM_ORDER_NO, item.m_strOrderNo, strError)
            && RepositoryHelper::BindInt(pStatement, SAGE_STATEMENT_ITEM_PARAM_QUANTITY, item.m_nQuantity, strError);
        if (!bBound || sqlite3_step(pStatement) != SQLITE_DONE) {
            if (bBound)
                strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
            sqlite3_finalize(pStatement);
            return FALSE;
        }
    }
    sqlite3_finalize(pStatement);
    return TRUE;
}
