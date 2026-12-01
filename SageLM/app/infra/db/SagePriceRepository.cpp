#include "pch.h"
#include "app/infra/db/SagePriceRepository.h"
#include "app/infra/db/RepositoryHelper.h"

namespace {

constexpr const char* SAGE_PRICE_SQL_LOAD =
    "SELECT id, item_name, sale_price, cost_price, in_stock, lead_time, stock_expected_date FROM SagePriceItem";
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
