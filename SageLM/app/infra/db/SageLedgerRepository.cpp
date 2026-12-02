#include "pch.h"
#include "app/infra/db/SageLedgerRepository.h"
#include "app/infra/db/RepositoryHelper.h"
#include "app/core/import/SageImportDefine.h"

namespace {

struct SageLedgerDbField
{
    int nColumn;
    const char* pszValue;
    const char* pszRaw;
    BOOL bNumber;
};

const SageLedgerDbField g_dbFields[] = {
    { SAGE_LEDGER_VIEW_COL_ORDER_DATE,            "order_date",            "order_date_raw",            FALSE },
    { SAGE_LEDGER_VIEW_COL_COMPANY,               "company",               NULL,                        FALSE },
    { SAGE_LEDGER_VIEW_COL_PROFESSOR,             "professor",             NULL,                        FALSE },
    { SAGE_LEDGER_VIEW_COL_ORDER_NO,              "order_no",              NULL,                        FALSE },
    { SAGE_LEDGER_VIEW_COL_ITEM_NAME,             "item_name",             NULL,                        FALSE },
    { SAGE_LEDGER_VIEW_COL_QUANTITY,              "quantity",              "quantity_raw",              TRUE },
    { SAGE_LEDGER_VIEW_COL_UNIT,                  "unit",                  NULL,                        FALSE },
    { SAGE_LEDGER_VIEW_COL_UNIT_PRICE,            "unit_price",            "unit_price_raw",            TRUE },
    { SAGE_LEDGER_VIEW_COL_SUPPLY,                "supply_amount",         "supply_amount_raw",         TRUE },
    { SAGE_LEDGER_VIEW_COL_VAT,                   "vat",                   "vat_raw",                   TRUE },
    { SAGE_LEDGER_VIEW_COL_TOTAL,                 "total",                 "total_raw",                 TRUE },
    { SAGE_LEDGER_VIEW_COL_PREPAID_YEAR,          "prepaid_year",          "prepaid_year_raw",          TRUE },
    { SAGE_LEDGER_VIEW_COL_PREPAID_MONTH,         "prepaid_month",         "prepaid_month_raw",         TRUE },
    { SAGE_LEDGER_VIEW_COL_PREPAID_DAY,           "prepaid_day",           "prepaid_day_raw",           TRUE },
    { SAGE_LEDGER_VIEW_COL_INVOICE_YEAR,          "invoice_year",          "invoice_year_raw",          TRUE },
    { SAGE_LEDGER_VIEW_COL_INVOICE_MONTH,         "invoice_month",         "invoice_month_raw",         TRUE },
    { SAGE_LEDGER_VIEW_COL_INVOICE_DAY,           "invoice_day",           "invoice_day_raw",           TRUE },
    { SAGE_LEDGER_VIEW_COL_INVOICE_ISSUER,        "invoice_issuer",        NULL,                        FALSE },
    { SAGE_LEDGER_VIEW_COL_PREPAY_SETTLEMENT,     "prepay_settlement",     NULL,                        FALSE },
    { SAGE_LEDGER_VIEW_COL_COLLECTION,            "collection",            NULL,                        FALSE },
    { SAGE_LEDGER_VIEW_COL_COLLECTION_DATE,       "collection_date",       NULL,                        FALSE },
    { SAGE_LEDGER_VIEW_COL_PAYMENT_METHOD,        "payment_method",        NULL,                        FALSE },
    { SAGE_LEDGER_VIEW_COL_PURCHASE_QUANTITY,     "purchase_quantity",     "purchase_quantity_raw",     TRUE },
    { SAGE_LEDGER_VIEW_COL_UNIT_COST,             "unit_cost",             "unit_cost_raw",             TRUE },
    { SAGE_LEDGER_VIEW_COL_COST_AMOUNT,           "cost_amount",           "cost_amount_raw",           TRUE },
    { SAGE_LEDGER_VIEW_COL_CATEGORY,              "category",              NULL,                        FALSE },
    { SAGE_LEDGER_VIEW_COL_PURCHASE_INVOICE_DATE, "purchase_invoice_date", "purchase_invoice_date_raw", FALSE },
    { SAGE_LEDGER_VIEW_COL_SUPPLIER,              "supplier",              NULL,                        FALSE },
    { SAGE_LEDGER_VIEW_COL_PURCHASE_ORDER_DATE,   "purchase_order_date",   "purchase_order_date_raw",   FALSE },
    { SAGE_LEDGER_VIEW_COL_RECEIVING_NOTE,        "receiving_note",        NULL,                        FALSE },
    { SAGE_LEDGER_VIEW_COL_MEMO,                  "memo",                  NULL,                        FALSE }
};

constexpr int SAGE_LEDGER_DB_FIELD_COUNT = sizeof(g_dbFields) / sizeof(g_dbFields[0]);
constexpr int SAGE_LEDGER_FIXED_SELECT_COUNT = 3;
constexpr const char* SAGE_LEDGER_SQL_FROM = " FROM SageOrderItem WHERE 1=1";
constexpr const char* SAGE_LEDGER_SQL_DATE_FROM = " AND order_date >= ?";
constexpr const char* SAGE_LEDGER_SQL_DATE_TO = " AND order_date <= ?";
constexpr const char* SAGE_LEDGER_SQL_COMPANY = " AND company = ?";
constexpr const char* SAGE_LEDGER_SQL_PROFESSOR = " AND professor = ?";
constexpr const char* SAGE_LEDGER_SQL_ITEM_NAME = " AND item_name LIKE '%' || ? || '%' ESCAPE '\\'";
constexpr const char* SAGE_LEDGER_SQL_ORDER_NO = " AND order_no LIKE '%' || ? || '%' ESCAPE '\\'";
constexpr const char* SAGE_LEDGER_SQL_STATUS = " AND status = ?";
constexpr const char* SAGE_LEDGER_SQL_RECEIVED = " AND received = ?";
constexpr const char* SAGE_LEDGER_SQL_PROFIT_RATE =
    "CASE WHEN cost_amount IS NULL OR cost_amount = 0 THEN NULL ELSE (supply_amount - cost_amount) * 1.0 / cost_amount END";
constexpr const char* SAGE_LEDGER_SQL_COMPANIES =
    "SELECT DISTINCT company FROM SageOrderItem WHERE company IS NOT NULL AND company <> '' AND ? = ? ORDER BY company";
constexpr const char* SAGE_LEDGER_SQL_PROFESSORS =
    "SELECT DISTINCT professor FROM SageOrderItem WHERE professor IS NOT NULL AND professor <> '' "
    "AND (? = '' OR company = ?) ORDER BY professor";
constexpr const char* SAGE_LEDGER_SQL_UPDATE_STATUS = "UPDATE SageOrderItem SET status = ? WHERE id IN (";
constexpr const char* SAGE_LEDGER_SQL_UPDATE_RECEIVED = "UPDATE SageOrderItem SET received = ? WHERE id IN (";
constexpr const char* SAGE_LEDGER_SQL_PARAM_FIRST = "?";
constexpr const char* SAGE_LEDGER_SQL_PARAM_NEXT = ",?";
constexpr const char* SAGE_LEDGER_SQL_CLOSE = ")";
constexpr size_t SAGE_LEDGER_UPDATE_CHUNK_SIZE = 500;
constexpr const char* SAGE_LEDGER_SQL_DELETE = "DELETE FROM SageOrderItem WHERE id IN (";
constexpr const char* SAGE_LEDGER_SQL_UNITS =
    "SELECT DISTINCT unit FROM SageOrderItem WHERE unit IS NOT NULL AND unit <> '' ORDER BY unit";
constexpr const char* SAGE_LEDGER_SQL_PAYMENT_METHODS =
    "SELECT DISTINCT payment_method FROM SageOrderItem WHERE payment_method IS NOT NULL AND payment_method <> '' "
    "ORDER BY payment_method";
constexpr const char* SAGE_LEDGER_SQL_ALL_COMPANIES =
    "SELECT DISTINCT company FROM SageOrderItem WHERE company IS NOT NULL AND company <> '' ORDER BY company";
constexpr const char* SAGE_LEDGER_SQL_CUSTOMERS =
    "SELECT DISTINCT company, professor FROM SageOrderItem WHERE company IS NOT NULL AND company <> '' "
    "AND professor IS NOT NULL AND professor <> '' ORDER BY company, professor";
constexpr const char* SAGE_LEDGER_SQL_INSERT_HEAD = "INSERT INTO SageOrderItem (source_row, status, received";
constexpr const char* SAGE_LEDGER_SQL_INSERT_VALUES = ") VALUES (?, ?, ?";
constexpr const char* SAGE_LEDGER_SQL_UPDATE_HEAD = "UPDATE SageOrderItem SET status = ?, received = ?";
constexpr const char* SAGE_LEDGER_SQL_UPDATE_TAIL = " WHERE id = ?";
constexpr const char* SAGE_LEDGER_SQL_SEPARATOR = ", ";
constexpr const char* SAGE_LEDGER_SQL_ASSIGN = " = ?";
constexpr int SAGE_LEDGER_APP_SOURCE_ROW = 0;
constexpr int SAGE_LEDGER_CUSTOMER_COMPANY_COLUMN = 0;
constexpr int SAGE_LEDGER_CUSTOMER_PROFESSOR_COLUMN = 1;
constexpr int SAGE_LEDGER_FIRST_COLUMN = 0;
constexpr int SAGE_LEDGER_UPDATE_VALUE_PARAM = 1;
constexpr WCHAR SAGE_LEDGER_LIKE_ESCAPE = L'\\';
constexpr LPCWSTR SAGE_LEDGER_LIKE_SPECIALS = L"\\%_";

CString EscapeLike(const CString& strValue) {
    CString strEscaped;
    for (int i = 0; i < strValue.GetLength(); ++i) {
        WCHAR ch = strValue[i];
        if (wcschr(SAGE_LEDGER_LIKE_SPECIALS, ch) != NULL)
            strEscaped += SAGE_LEDGER_LIKE_ESCAPE;
        strEscaped += ch;
    }
    return strEscaped;
}

CStringA BuildWhere(const SageLedgerFilter& filter) {
    CStringA strWhereA = SAGE_LEDGER_SQL_FROM;
    if (!filter.strDateFrom.IsEmpty())
        strWhereA += SAGE_LEDGER_SQL_DATE_FROM;
    if (!filter.strDateTo.IsEmpty())
        strWhereA += SAGE_LEDGER_SQL_DATE_TO;
    if (!filter.strCompany.IsEmpty())
        strWhereA += SAGE_LEDGER_SQL_COMPANY;
    if (!filter.strProfessor.IsEmpty())
        strWhereA += SAGE_LEDGER_SQL_PROFESSOR;
    if (!filter.strItemName.IsEmpty())
        strWhereA += SAGE_LEDGER_SQL_ITEM_NAME;
    if (!filter.strOrderNo.IsEmpty())
        strWhereA += SAGE_LEDGER_SQL_ORDER_NO;
    if (filter.nStatus != SAGE_LEDGER_STATUS_ALL)
        strWhereA += SAGE_LEDGER_SQL_STATUS;
    if (filter.nReceived != SAGE_LEDGER_RECEIVED_ALL)
        strWhereA += SAGE_LEDGER_SQL_RECEIVED;
    return strWhereA;
}

CStringA FindSortExpression(int nColumn) {
    if (nColumn == SAGE_LEDGER_VIEW_COL_STATUS)
        return "status";
    if (nColumn == SAGE_LEDGER_VIEW_COL_RECEIVED)
        return "received";
    if (nColumn == SAGE_LEDGER_VIEW_COL_PROFIT_RATE)
        return SAGE_LEDGER_SQL_PROFIT_RATE;
    for (int i = 0; i < SAGE_LEDGER_DB_FIELD_COUNT; ++i) {
        if (g_dbFields[i].nColumn == nColumn)
            return g_dbFields[i].pszValue;
    }
    return "id";
}

CStringA BuildSelectList() {
    CStringA strSelectA = "SELECT id, status, received";
    for (int i = 0; i < SAGE_LEDGER_DB_FIELD_COUNT; ++i) {
        strSelectA += ", ";
        strSelectA += g_dbFields[i].pszValue;
        strSelectA += ", ";
        strSelectA += (g_dbFields[i].pszRaw != NULL) ? g_dbFields[i].pszRaw : "NULL";
    }
    return strSelectA;
}

}

SageLedgerRepository::SageLedgerRepository(SqlContext* pSqlContext)
    : m_pSqlContext(pSqlContext) {
}

BOOL SageLedgerRepository::Prepare(const CStringA& strSqlA, sqlite3_stmt*& pStatement, CString& strError) {
    pStatement = NULL;
    if (m_pSqlContext == NULL || !m_pSqlContext->IsOpened()) {
        strError = _T("SQLite DB가 열려 있지 않습니다.");
        return FALSE;
    }
    if (sqlite3_prepare_v2(m_pSqlContext->GetDb(), strSqlA.GetString(), -1, &pStatement, NULL) != SQLITE_OK) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageLedgerRepository::BindFilter(sqlite3_stmt* pStatement, const SageLedgerFilter& filter, int& nIndex, CString& strError) {
    if (!filter.strDateFrom.IsEmpty() && !RepositoryHelper::BindText(pStatement, nIndex++, filter.strDateFrom, strError))
        return FALSE;
    if (!filter.strDateTo.IsEmpty() && !RepositoryHelper::BindText(pStatement, nIndex++, filter.strDateTo, strError))
        return FALSE;
    if (!filter.strCompany.IsEmpty() && !RepositoryHelper::BindText(pStatement, nIndex++, filter.strCompany, strError))
        return FALSE;
    if (!filter.strProfessor.IsEmpty() && !RepositoryHelper::BindText(pStatement, nIndex++, filter.strProfessor, strError))
        return FALSE;
    if (!filter.strItemName.IsEmpty() && !RepositoryHelper::BindText(pStatement, nIndex++, EscapeLike(filter.strItemName), strError))
        return FALSE;
    if (!filter.strOrderNo.IsEmpty() && !RepositoryHelper::BindText(pStatement, nIndex++, EscapeLike(filter.strOrderNo), strError))
        return FALSE;
    if (filter.nStatus != SAGE_LEDGER_STATUS_ALL) {
        int nStatus = (filter.nStatus == SAGE_LEDGER_STATUS_QUOTE) ? SAGE_ORDER_STATUS_QUOTE : SAGE_ORDER_STATUS_CONFIRMED;
        if (!RepositoryHelper::BindInt(pStatement, nIndex++, nStatus, strError))
            return FALSE;
    }
    if (filter.nReceived != SAGE_LEDGER_RECEIVED_ALL) {
        int nReceived = (filter.nReceived == SAGE_LEDGER_RECEIVED_YES) ? SAGE_ORDER_RECEIVED_YES : SAGE_ORDER_RECEIVED_NO;
        if (!RepositoryHelper::BindInt(pStatement, nIndex++, nReceived, strError))
            return FALSE;
    }
    return TRUE;
}

BOOL SageLedgerRepository::QueryIds(const SageLedgerFilter& filter, const SageLedgerSort& sort,
                                    std::vector<__int64>& arrIds, CString& strError) {
    arrIds.clear();
    CStringA strSqlA = "SELECT id" + BuildWhere(filter);
    strSqlA += " ORDER BY " + FindSortExpression(sort.nColumn) + (sort.bAscending ? " ASC" : " DESC");
    strSqlA += sort.bAscending ? ", id ASC" : ", id DESC";

    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(strSqlA, pStatement, strError))
        return FALSE;
    int nIndex = 1;
    if (!BindFilter(pStatement, filter, nIndex, strError)) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }

    int nResult = SQLITE_ROW;
    while ((nResult = sqlite3_step(pStatement)) == SQLITE_ROW)
        arrIds.push_back(sqlite3_column_int64(pStatement, 0));
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageLedgerRepository::QueryCounts(const CStringA& strSelectA, const SageLedgerFilter& filter,
                                       std::vector<__int64>& arrValues, CString& strError) {
    arrValues.clear();
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(strSelectA + BuildWhere(filter), pStatement, strError))
        return FALSE;
    int nIndex = 1;
    if (!BindFilter(pStatement, filter, nIndex, strError)) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    if (sqlite3_step(pStatement) != SQLITE_ROW) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    for (int i = 0; i < sqlite3_column_count(pStatement); ++i)
        arrValues.push_back(sqlite3_column_int64(pStatement, i));
    sqlite3_finalize(pStatement);
    return TRUE;
}

BOOL SageLedgerRepository::QuerySummary(const SageLedgerFilter& filter, SageLedgerSummary& summary, CString& strError) {
    summary = SageLedgerSummary();
    std::vector<__int64> arrValues;
    if (!QueryCounts("SELECT COUNT(*), COALESCE(SUM(supply_amount), 0), COALESCE(SUM(total), 0)", filter, arrValues, strError))
        return FALSE;
    summary.nCount = static_cast<int>(arrValues[0]);
    summary.nSupplySum = arrValues[1];
    summary.nTotalSum = arrValues[2];

    CStringA strStatusA;
    strStatusA.Format("SELECT COALESCE(SUM(status = %d), 0), COALESCE(SUM(status = %d), 0)",
        SAGE_ORDER_STATUS_QUOTE, SAGE_ORDER_STATUS_CONFIRMED);
    SageLedgerFilter filterAnyStatus = filter;
    filterAnyStatus.nStatus = SAGE_LEDGER_STATUS_ALL;
    if (!QueryCounts(strStatusA, filterAnyStatus, arrValues, strError))
        return FALSE;
    summary.nQuoteCount = static_cast<int>(arrValues[0]);
    summary.nConfirmedCount = static_cast<int>(arrValues[1]);

    CStringA strReceivedA;
    strReceivedA.Format("SELECT COALESCE(SUM(received = %d), 0), COALESCE(SUM(received = %d), 0)",
        SAGE_ORDER_RECEIVED_NO, SAGE_ORDER_RECEIVED_YES);
    SageLedgerFilter filterAnyReceived = filter;
    filterAnyReceived.nReceived = SAGE_LEDGER_RECEIVED_ALL;
    if (!QueryCounts(strReceivedA, filterAnyReceived, arrValues, strError))
        return FALSE;
    summary.nNotReceivedCount = static_cast<int>(arrValues[0]);
    summary.nReceivedCount = static_cast<int>(arrValues[1]);
    return TRUE;
}

void SageLedgerRepository::ReadRecord(sqlite3_stmt* pStatement, SageLedgerRecord& record) {
    record.nId = sqlite3_column_int64(pStatement, 0);
    record.nStatus = sqlite3_column_int(pStatement, 1);
    record.nReceived = sqlite3_column_int(pStatement, 2);
    for (int i = 0; i < SAGE_LEDGER_DB_FIELD_COUNT; ++i) {
        int nValueColumn = SAGE_LEDGER_FIXED_SELECT_COUNT + i * 2;
        SageFieldValue& field = record.arrFields[g_dbFields[i].nColumn];
        field.strRaw = RepositoryHelper::GetColumnText(pStatement, nValueColumn + 1);
        if (RepositoryHelper::IsColumnNull(pStatement, nValueColumn))
            continue;
        field.bHasValue = TRUE;
        if (g_dbFields[i].bNumber)
            field.nNumber = sqlite3_column_int64(pStatement, nValueColumn);
        else
            field.strText = RepositoryHelper::GetColumnText(pStatement, nValueColumn);
    }
}

BOOL SageLedgerRepository::LoadRecords(const std::vector<__int64>& arrIds, std::vector<SageLedgerRecord>& arrRecords,
                                       CString& strError) {
    arrRecords.clear();
    if (arrIds.empty())
        return TRUE;

    CStringA strSqlA = BuildSelectList() + " FROM SageOrderItem WHERE id IN (";
    for (size_t i = 0; i < arrIds.size(); ++i)
        strSqlA += (i == 0) ? "?" : ",?";
    strSqlA += ")";

    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(strSqlA, pStatement, strError))
        return FALSE;
    for (size_t i = 0; i < arrIds.size(); ++i) {
        if (!RepositoryHelper::BindInt64(pStatement, static_cast<int>(i) + 1, arrIds[i], strError)) {
            sqlite3_finalize(pStatement);
            return FALSE;
        }
    }

    std::map<__int64, SageLedgerRecord> mapRecords;
    int nResult = SQLITE_ROW;
    while ((nResult = sqlite3_step(pStatement)) == SQLITE_ROW) {
        SageLedgerRecord record;
        ReadRecord(pStatement, record);
        mapRecords[record.nId] = record;
    }
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }

    arrRecords.reserve(arrIds.size());
    for (size_t i = 0; i < arrIds.size(); ++i) {
        std::map<__int64, SageLedgerRecord>::const_iterator it = mapRecords.find(arrIds[i]);
        SageLedgerRecord record;
        if (it != mapRecords.end())
            record = it->second;
        else
            record.nId = arrIds[i];
        arrRecords.push_back(record);
    }
    return TRUE;
}

BOOL SageLedgerRepository::QueryTexts(const CStringA& strSqlA, const CString& strParam, std::vector<CString>& arrTexts,
                                      CString& strError) {
    arrTexts.clear();
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(strSqlA, pStatement, strError))
        return FALSE;
    if (!RepositoryHelper::BindText(pStatement, 1, strParam, strError) ||
        !RepositoryHelper::BindText(pStatement, 2, strParam, strError)) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    int nResult = SQLITE_ROW;
    while ((nResult = sqlite3_step(pStatement)) == SQLITE_ROW)
        arrTexts.push_back(RepositoryHelper::GetColumnText(pStatement, 0));
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageLedgerRepository::LoadCustomerOptions(const CString& strCompany, SageLedgerCustomerOptions& options,
                                               CString& strError) {
    if (!QueryTexts(SAGE_LEDGER_SQL_COMPANIES, strCompany, options.arrCompanies, strError))
        return FALSE;
    return QueryTexts(SAGE_LEDGER_SQL_PROFESSORS, strCompany, options.arrProfessors, strError);
}

BOOL SageLedgerRepository::UpdateStatus(const std::vector<__int64>& arrIds, int nStatus, CString& strError) {
    return UpdateColumn(SAGE_LEDGER_SQL_UPDATE_STATUS, arrIds, nStatus, strError);
}

BOOL SageLedgerRepository::UpdateReceived(const std::vector<__int64>& arrIds, int nReceived, CString& strError) {
    return UpdateColumn(SAGE_LEDGER_SQL_UPDATE_RECEIVED, arrIds, nReceived, strError);
}

BOOL SageLedgerRepository::UpdateColumn(const char* pszUpdateSql, const std::vector<__int64>& arrIds, int nValue,
                                        CString& strError) {
    if (m_pSqlContext == NULL || !m_pSqlContext->IsOpened() || !m_pSqlContext->BeginTransaction(strError))
        return FALSE;
    BOOL bWritten = TRUE;
    for (size_t nFirst = 0; nFirst < arrIds.size() && bWritten; nFirst += SAGE_LEDGER_UPDATE_CHUNK_SIZE) {
        size_t nRemaining = arrIds.size() - nFirst;
        size_t nCount = (nRemaining < SAGE_LEDGER_UPDATE_CHUNK_SIZE) ? nRemaining : SAGE_LEDGER_UPDATE_CHUNK_SIZE;
        bWritten = UpdateChunk(pszUpdateSql, arrIds, nFirst, nCount, nValue, strError);
    }
    CString strRollbackError;
    if (!bWritten || !m_pSqlContext->Commit(strError)) {
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }
    return TRUE;
}

BOOL SageLedgerRepository::UpdateChunk(const char* pszUpdateSql, const std::vector<__int64>& arrIds, size_t nFirst,
                                       size_t nCount, int nValue, CString& strError) {
    CStringA strSqlA = pszUpdateSql;
    for (size_t i = 0; i < nCount; ++i)
        strSqlA += (i == 0) ? SAGE_LEDGER_SQL_PARAM_FIRST : SAGE_LEDGER_SQL_PARAM_NEXT;
    strSqlA += SAGE_LEDGER_SQL_CLOSE;

    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(strSqlA, pStatement, strError))
        return FALSE;
    BOOL bBound = RepositoryHelper::BindInt(pStatement, SAGE_LEDGER_UPDATE_VALUE_PARAM, nValue, strError);
    for (size_t i = 0; i < nCount && bBound; ++i)
        bBound = RepositoryHelper::BindInt64(pStatement, SAGE_LEDGER_UPDATE_VALUE_PARAM + 1 + static_cast<int>(i),
                                             arrIds[nFirst + i], strError);
    int nResult = bBound ? sqlite3_step(pStatement) : SQLITE_ERROR;
    sqlite3_finalize(pStatement);
    if (!bBound)
        return FALSE;
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageLedgerRepository::QueryDistinct(const char* pszSql, std::vector<CString>& arrTexts, CString& strError) {
    arrTexts.clear();
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(pszSql, pStatement, strError))
        return FALSE;
    int nResult = SQLITE_ROW;
    while ((nResult = sqlite3_step(pStatement)) == SQLITE_ROW)
        arrTexts.push_back(RepositoryHelper::GetColumnText(pStatement, SAGE_LEDGER_FIRST_COLUMN));
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageLedgerRepository::QueryCustomers(std::vector<SageLedgerCustomerPair>& arrCustomers, CString& strError) {
    arrCustomers.clear();
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_LEDGER_SQL_CUSTOMERS, pStatement, strError))
        return FALSE;
    int nResult = SQLITE_ROW;
    while ((nResult = sqlite3_step(pStatement)) == SQLITE_ROW) {
        SageLedgerCustomerPair customer;
        customer.strCompany = RepositoryHelper::GetColumnText(pStatement, SAGE_LEDGER_CUSTOMER_COMPANY_COLUMN);
        customer.strProfessor = RepositoryHelper::GetColumnText(pStatement, SAGE_LEDGER_CUSTOMER_PROFESSOR_COLUMN);
        arrCustomers.push_back(customer);
    }
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageLedgerRepository::LoadEditOptions(SageLedgerEditOptions& options, CString& strError) {
    options = SageLedgerEditOptions();
    return QueryDistinct(SAGE_LEDGER_SQL_ALL_COMPANIES, options.arrCompanies, strError)
        && QueryCustomers(options.arrCustomers, strError)
        && QueryDistinct(SAGE_LEDGER_SQL_UNITS, options.arrUnits, strError)
        && QueryDistinct(SAGE_LEDGER_SQL_PAYMENT_METHODS, options.arrPaymentMethods, strError);
}

BOOL SageLedgerRepository::BindRecordFields(sqlite3_stmt* pStatement, const SageLedgerRecord& record, CString& strError) {
    int nIndex = SAGE_LEDGER_UPDATE_VALUE_PARAM;
    BOOL bInsert = (record.nId == 0) ? TRUE : FALSE;
    if (bInsert && !RepositoryHelper::BindInt(pStatement, nIndex++, SAGE_LEDGER_APP_SOURCE_ROW, strError))
        return FALSE;
    if (!RepositoryHelper::BindInt(pStatement, nIndex++, record.nStatus, strError) ||
        !RepositoryHelper::BindInt(pStatement, nIndex++, record.nReceived, strError))
        return FALSE;
    for (int i = 0; i < SAGE_LEDGER_DB_FIELD_COUNT; ++i) {
        const SageFieldValue& field = record.arrFields[g_dbFields[i].nColumn];
        BOOL bBound = FALSE;
        if (!field.bHasValue)
            bBound = RepositoryHelper::BindNull(pStatement, nIndex++, strError);
        else if (g_dbFields[i].bNumber)
            bBound = RepositoryHelper::BindInt64(pStatement, nIndex++, field.nNumber, strError);
        else
            bBound = RepositoryHelper::BindText(pStatement, nIndex++, field.strText, strError);
        if (!bBound)
            return FALSE;
        if (g_dbFields[i].pszRaw == NULL)
            continue;
        bBound = field.strRaw.IsEmpty()
            ? RepositoryHelper::BindNull(pStatement, nIndex++, strError)
            : RepositoryHelper::BindText(pStatement, nIndex++, field.strRaw, strError);
        if (!bBound)
            return FALSE;
    }
    if (!bInsert)
        return RepositoryHelper::BindInt64(pStatement, nIndex, record.nId, strError);
    return TRUE;
}

BOOL SageLedgerRepository::SaveRecord(const SageLedgerRecord& record, __int64& nSavedId, CString& strError) {
    nSavedId = record.nId;
    CStringA strSqlA;
    if (record.nId == 0) {
        CStringA strValuesA = SAGE_LEDGER_SQL_INSERT_VALUES;
        strSqlA = SAGE_LEDGER_SQL_INSERT_HEAD;
        for (int i = 0; i < SAGE_LEDGER_DB_FIELD_COUNT; ++i) {
            strSqlA += SAGE_LEDGER_SQL_SEPARATOR;
            strSqlA += g_dbFields[i].pszValue;
            strValuesA += SAGE_LEDGER_SQL_PARAM_NEXT;
            if (g_dbFields[i].pszRaw == NULL)
                continue;
            strSqlA += SAGE_LEDGER_SQL_SEPARATOR;
            strSqlA += g_dbFields[i].pszRaw;
            strValuesA += SAGE_LEDGER_SQL_PARAM_NEXT;
        }
        strSqlA += strValuesA + SAGE_LEDGER_SQL_CLOSE;
    }
    else {
        strSqlA = SAGE_LEDGER_SQL_UPDATE_HEAD;
        for (int i = 0; i < SAGE_LEDGER_DB_FIELD_COUNT; ++i) {
            strSqlA += SAGE_LEDGER_SQL_SEPARATOR;
            strSqlA += g_dbFields[i].pszValue;
            strSqlA += SAGE_LEDGER_SQL_ASSIGN;
            if (g_dbFields[i].pszRaw == NULL)
                continue;
            strSqlA += SAGE_LEDGER_SQL_SEPARATOR;
            strSqlA += g_dbFields[i].pszRaw;
            strSqlA += SAGE_LEDGER_SQL_ASSIGN;
        }
        strSqlA += SAGE_LEDGER_SQL_UPDATE_TAIL;
    }

    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(strSqlA, pStatement, strError))
        return FALSE;
    if (!BindRecordFields(pStatement, record, strError)) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    int nResult = sqlite3_step(pStatement);
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    if (record.nId == 0)
        nSavedId = sqlite3_last_insert_rowid(m_pSqlContext->GetDb());
    return TRUE;
}

BOOL SageLedgerRepository::DeleteRecords(const std::vector<__int64>& arrIds, CString& strError) {
    if (m_pSqlContext == NULL || !m_pSqlContext->IsOpened() || !m_pSqlContext->BeginTransaction(strError))
        return FALSE;
    BOOL bDeleted = TRUE;
    for (size_t nFirst = 0; nFirst < arrIds.size() && bDeleted; nFirst += SAGE_LEDGER_UPDATE_CHUNK_SIZE) {
        size_t nRemaining = arrIds.size() - nFirst;
        bDeleted = DeleteChunk(arrIds, nFirst, (nRemaining < SAGE_LEDGER_UPDATE_CHUNK_SIZE) ? nRemaining : SAGE_LEDGER_UPDATE_CHUNK_SIZE, strError);
    }
    CString strRollbackError;
    if (!bDeleted || !m_pSqlContext->Commit(strError)) {
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }
    return TRUE;
}

BOOL SageLedgerRepository::DeleteChunk(const std::vector<__int64>& arrIds, size_t nFirst, size_t nCount, CString& strError) {
    CStringA strSqlA = SAGE_LEDGER_SQL_DELETE;
    for (size_t i = 0; i < nCount; ++i)
        strSqlA += (i == 0) ? SAGE_LEDGER_SQL_PARAM_FIRST : SAGE_LEDGER_SQL_PARAM_NEXT;
    strSqlA += SAGE_LEDGER_SQL_CLOSE;
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(strSqlA, pStatement, strError))
        return FALSE;
    BOOL bBound = TRUE;
    for (size_t i = 0; i < nCount && bBound; ++i)
        bBound = RepositoryHelper::BindInt64(pStatement, static_cast<int>(i) + SAGE_LEDGER_UPDATE_VALUE_PARAM, arrIds[nFirst + i], strError);
    int nResult = bBound ? sqlite3_step(pStatement) : SQLITE_ERROR;
    sqlite3_finalize(pStatement);
    if (!bBound)
        return FALSE;
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}
