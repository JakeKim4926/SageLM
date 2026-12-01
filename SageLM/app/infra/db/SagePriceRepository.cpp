#include "pch.h"
#include "app/infra/db/SagePriceRepository.h"
#include "app/infra/db/RepositoryHelper.h"

namespace {

constexpr const char* SAGE_PRICE_SQL_LOAD =
    "SELECT id, item_name, sale_price, cost_price, in_stock, lead_time, stock_expected_date FROM SagePriceItem";
constexpr const char* SAGE_PRICE_SQL_INSERT =
    "INSERT INTO SagePriceItem (item_name, sale_price, cost_price, in_stock, lead_time, stock_expected_date) "
    "VALUES (?, ?, ?, ?, ?, ?)";
constexpr const char* SAGE_PRICE_SQL_UPDATE =
    "UPDATE SagePriceItem SET item_name = ?, sale_price = ?, cost_price = ?, in_stock = ?, lead_time = ?, "
    "stock_expected_date = ? WHERE id = ?";
constexpr const char* SAGE_PRICE_SQL_DELETE = "DELETE FROM SagePriceItem WHERE id IN (";
constexpr const char* SAGE_PRICE_SQL_PARAM_FIRST = "?";
constexpr const char* SAGE_PRICE_SQL_PARAM_NEXT = ",?";
constexpr const char* SAGE_PRICE_SQL_CLOSE = ")";
constexpr size_t SAGE_PRICE_SQL_CHUNK_SIZE = 500;
constexpr LPCWSTR SAGE_UI_PRICE_DB_CLOSED = L"SQLite DB가 열려 있지 않습니다.";

enum SagePriceLoadColumn
{
    SAGE_PRICE_LOAD_COL_ID,
    SAGE_PRICE_LOAD_COL_NAME,
    SAGE_PRICE_LOAD_COL_SALE,
    SAGE_PRICE_LOAD_COL_COST,
    SAGE_PRICE_LOAD_COL_STOCK,
    SAGE_PRICE_LOAD_COL_LEAD_TIME,
    SAGE_PRICE_LOAD_COL_EXPECTED_DATE
};

enum SagePriceSaveParam
{
    SAGE_PRICE_PARAM_NAME = 1,
    SAGE_PRICE_PARAM_SALE,
    SAGE_PRICE_PARAM_COST,
    SAGE_PRICE_PARAM_STOCK,
    SAGE_PRICE_PARAM_LEAD_TIME,
    SAGE_PRICE_PARAM_EXPECTED_DATE,
    SAGE_PRICE_PARAM_ID
};

constexpr int SAGE_PRICE_PARAM_FIRST = 1;

SagePriceStock ReadStock(sqlite3_stmt* pStatement) {
    if (RepositoryHelper::IsColumnNull(pStatement, SAGE_PRICE_LOAD_COL_STOCK))
        return SAGE_PRICE_STOCK_UNKNOWN;
    return (sqlite3_column_int(pStatement, SAGE_PRICE_LOAD_COL_STOCK) == SAGE_PRICE_DB_STOCK_YES)
        ? SAGE_PRICE_STOCK_YES : SAGE_PRICE_STOCK_NO;
}

}

SagePriceRepository::SagePriceRepository(SqlContext* pSqlContext)
    : m_pSqlContext(pSqlContext) {
}

BOOL SagePriceRepository::Prepare(const char* pszSql, sqlite3_stmt*& pStatement, CString& strError) {
    pStatement = NULL;
    if (m_pSqlContext == NULL || !m_pSqlContext->IsOpened()) {
        strError = SAGE_UI_PRICE_DB_CLOSED;
        return FALSE;
    }
    if (sqlite3_prepare_v2(m_pSqlContext->GetDb(), pszSql, -1, &pStatement, NULL) != SQLITE_OK) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SagePriceRepository::LoadPriceItems(std::vector<SagePriceItemDto>& arrItems, CString& strError) {
    arrItems.clear();
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_PRICE_SQL_LOAD, pStatement, strError))
        return FALSE;
    int nResult = SQLITE_ROW;
    while ((nResult = sqlite3_step(pStatement)) == SQLITE_ROW) {
        SagePriceItemDto item;
        item.nId = sqlite3_column_int64(pStatement, SAGE_PRICE_LOAD_COL_ID);
        item.strItemName = RepositoryHelper::GetColumnText(pStatement, SAGE_PRICE_LOAD_COL_NAME);
        item.bHasSalePrice = RepositoryHelper::IsColumnNull(pStatement, SAGE_PRICE_LOAD_COL_SALE) ? FALSE : TRUE;
        item.nSalePrice = sqlite3_column_int64(pStatement, SAGE_PRICE_LOAD_COL_SALE);
        item.bHasCostPrice = RepositoryHelper::IsColumnNull(pStatement, SAGE_PRICE_LOAD_COL_COST) ? FALSE : TRUE;
        item.nCostPrice = sqlite3_column_int64(pStatement, SAGE_PRICE_LOAD_COL_COST);
        item.nStock = ReadStock(pStatement);
        item.strLeadTime = RepositoryHelper::GetColumnText(pStatement, SAGE_PRICE_LOAD_COL_LEAD_TIME);
        item.strExpectedDate = RepositoryHelper::GetColumnText(pStatement, SAGE_PRICE_LOAD_COL_EXPECTED_DATE);
        arrItems.push_back(item);
    }
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SagePriceRepository::BindOptionalMoney(sqlite3_stmt* pStatement, int nIndex, BOOL bHasValue, SageMoney nValue,
                                            CString& strError) {
    if (!bHasValue)
        return RepositoryHelper::BindNull(pStatement, nIndex, strError);
    return RepositoryHelper::BindInt64(pStatement, nIndex, nValue, strError);
}

BOOL SagePriceRepository::BindOptionalText(sqlite3_stmt* pStatement, int nIndex, const CString& strValue, CString& strError) {
    if (strValue.IsEmpty())
        return RepositoryHelper::BindNull(pStatement, nIndex, strError);
    return RepositoryHelper::BindText(pStatement, nIndex, strValue, strError);
}

BOOL SagePriceRepository::BindItemValues(sqlite3_stmt* pStatement, const SagePriceItemDto& item, CString& strError) {
    if (!RepositoryHelper::BindText(pStatement, SAGE_PRICE_PARAM_NAME, item.strItemName, strError)
        || !BindOptionalMoney(pStatement, SAGE_PRICE_PARAM_SALE, item.bHasSalePrice, item.nSalePrice, strError)
        || !BindOptionalMoney(pStatement, SAGE_PRICE_PARAM_COST, item.bHasCostPrice, item.nCostPrice, strError))
        return FALSE;
    BOOL bStockBound = (item.nStock == SAGE_PRICE_STOCK_UNKNOWN)
        ? RepositoryHelper::BindNull(pStatement, SAGE_PRICE_PARAM_STOCK, strError)
        : RepositoryHelper::BindInt(pStatement, SAGE_PRICE_PARAM_STOCK,
                                    (item.nStock == SAGE_PRICE_STOCK_YES) ? SAGE_PRICE_DB_STOCK_YES : SAGE_PRICE_DB_STOCK_NO, strError);
    return (bStockBound
        && BindOptionalText(pStatement, SAGE_PRICE_PARAM_LEAD_TIME, item.strLeadTime, strError)
        && BindOptionalText(pStatement, SAGE_PRICE_PARAM_EXPECTED_DATE, item.strExpectedDate, strError)) ? TRUE : FALSE;
}

BOOL SagePriceRepository::StepDone(sqlite3_stmt* pStatement, CString& strError) {
    int nResult = sqlite3_step(pStatement);
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SagePriceRepository::SavePriceItem(const SagePriceItemDto& item, __int64& nSavedId, CString& strError) {
    BOOL bInsert = (item.nId == 0) ? TRUE : FALSE;
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(bInsert ? SAGE_PRICE_SQL_INSERT : SAGE_PRICE_SQL_UPDATE, pStatement, strError))
        return FALSE;
    if (!BindItemValues(pStatement, item, strError)
        || (!bInsert && !RepositoryHelper::BindInt64(pStatement, SAGE_PRICE_PARAM_ID, item.nId, strError))) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    if (!StepDone(pStatement, strError))
        return FALSE;
    nSavedId = bInsert ? sqlite3_last_insert_rowid(m_pSqlContext->GetDb()) : item.nId;
    return TRUE;
}

BOOL SagePriceRepository::DeleteChunk(const std::vector<__int64>& arrIds, size_t nFirst, size_t nCount, CString& strError) {
    CStringA strSqlA = SAGE_PRICE_SQL_DELETE;
    for (size_t i = 0; i < nCount; ++i)
        strSqlA += (i == 0) ? SAGE_PRICE_SQL_PARAM_FIRST : SAGE_PRICE_SQL_PARAM_NEXT;
    strSqlA += SAGE_PRICE_SQL_CLOSE;
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(strSqlA.GetString(), pStatement, strError))
        return FALSE;
    for (size_t i = 0; i < nCount; ++i) {
        if (!RepositoryHelper::BindInt64(pStatement, SAGE_PRICE_PARAM_FIRST + static_cast<int>(i), arrIds[nFirst + i], strError)) {
            sqlite3_finalize(pStatement);
            return FALSE;
        }
    }
    return StepDone(pStatement, strError);
}

BOOL SagePriceRepository::DeletePriceItems(const std::vector<__int64>& arrIds, CString& strError) {
    if (arrIds.empty())
        return TRUE;
    if (m_pSqlContext == NULL || !m_pSqlContext->IsOpened() || !m_pSqlContext->BeginTransaction(strError))
        return FALSE;
    BOOL bDeleted = TRUE;
    for (size_t nFirst = 0; nFirst < arrIds.size() && bDeleted; nFirst += SAGE_PRICE_SQL_CHUNK_SIZE) {
        size_t nRemaining = arrIds.size() - nFirst;
        bDeleted = DeleteChunk(arrIds, nFirst, (nRemaining < SAGE_PRICE_SQL_CHUNK_SIZE) ? nRemaining : SAGE_PRICE_SQL_CHUNK_SIZE, strError);
    }
    CString strRollbackError;
    if (!bDeleted || !m_pSqlContext->Commit(strError)) {
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }
    return TRUE;
}
