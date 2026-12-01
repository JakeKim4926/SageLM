#include "pch.h"
#include "app/infra/db/SageOrderRepository.h"
#include "app/infra/db/SageLedgerRepository.h"
#include "app/infra/db/RepositoryHelper.h"

namespace {

constexpr const char* SAGE_ORDER_SQL_NUMBERS =
    "SELECT order_no FROM SageOrderItem WHERE substr(order_no, 1, ?) = ?";
constexpr const char* SAGE_ORDER_SQL_EXISTING = "SELECT order_no FROM SageOrderItem WHERE order_no IN (";
constexpr const char* SAGE_ORDER_SQL_PRICE_ITEMS =
    "SELECT item_name, sale_price, cost_price FROM SagePriceItem ORDER BY item_name";
constexpr const char* SAGE_ORDER_SQL_PARAM_FIRST = "?";
constexpr const char* SAGE_ORDER_SQL_PARAM_NEXT = ",?";
constexpr const char* SAGE_ORDER_SQL_CLOSE = ")";
constexpr int SAGE_ORDER_SQL_FIRST_PARAM = 1;
constexpr int SAGE_ORDER_SQL_SECOND_PARAM = 2;
constexpr int SAGE_ORDER_SQL_FIRST_COLUMN = 0;
constexpr int SAGE_ORDER_SQL_SALE_COLUMN = 1;
constexpr int SAGE_ORDER_SQL_COST_COLUMN = 2;
constexpr LPCWSTR SAGE_UI_ORDER_DB_CLOSED = L"SQLite DB가 열려 있지 않습니다.";

}

SageOrderRepository::SageOrderRepository(SqlContext* pSqlContext, SageLedgerRepository* pLedgerRepository)
    : m_pSqlContext(pSqlContext)
    , m_pLedgerRepository(pLedgerRepository) {
}

BOOL SageOrderRepository::Prepare(const CStringA& strSqlA, sqlite3_stmt*& pStatement, CString& strError) {
    pStatement = NULL;
    if (m_pSqlContext == NULL || !m_pSqlContext->IsOpened()) {
        strError = SAGE_UI_ORDER_DB_CLOSED;
        return FALSE;
    }
    if (sqlite3_prepare_v2(m_pSqlContext->GetDb(), strSqlA.GetString(), -1, &pStatement, NULL) != SQLITE_OK) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageOrderRepository::CollectTexts(sqlite3_stmt* pStatement, std::vector<CString>& arrTexts, CString& strError) {
    int nResult = SQLITE_ROW;
    while ((nResult = sqlite3_step(pStatement)) == SQLITE_ROW)
        arrTexts.push_back(RepositoryHelper::GetColumnText(pStatement, SAGE_ORDER_SQL_FIRST_COLUMN));
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageOrderRepository::LoadOrderNumbers(const CString& strNumberHead, std::vector<CString>& arrOrderNos, CString& strError) {
    arrOrderNos.clear();
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_ORDER_SQL_NUMBERS, pStatement, strError))
        return FALSE;
    if (!RepositoryHelper::BindInt(pStatement, SAGE_ORDER_SQL_FIRST_PARAM, strNumberHead.GetLength(), strError) ||
        !RepositoryHelper::BindText(pStatement, SAGE_ORDER_SQL_SECOND_PARAM, strNumberHead, strError)) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    return CollectTexts(pStatement, arrOrderNos, strError);
}

BOOL SageOrderRepository::FindExistingOrderNumbers(const std::vector<CString>& arrOrderNos, std::vector<CString>& arrExisting,
                                                   CString& strError) {
    arrExisting.clear();
    if (arrOrderNos.empty())
        return TRUE;
    CStringA strSqlA = SAGE_ORDER_SQL_EXISTING;
    for (size_t i = 0; i < arrOrderNos.size(); ++i)
        strSqlA += (i == 0) ? SAGE_ORDER_SQL_PARAM_FIRST : SAGE_ORDER_SQL_PARAM_NEXT;
    strSqlA += SAGE_ORDER_SQL_CLOSE;
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(strSqlA, pStatement, strError))
        return FALSE;
    for (size_t i = 0; i < arrOrderNos.size(); ++i) {
        if (!RepositoryHelper::BindText(pStatement, static_cast<int>(i) + SAGE_ORDER_SQL_FIRST_PARAM, arrOrderNos[i], strError)) {
            sqlite3_finalize(pStatement);
            return FALSE;
        }
    }
    return CollectTexts(pStatement, arrExisting, strError);
}

BOOL SageOrderRepository::SaveOrderRecords(const std::vector<SageLedgerRecord>& arrRecords, CString& strError) {
    if (m_pSqlContext == NULL || m_pLedgerRepository == NULL || !m_pSqlContext->BeginTransaction(strError))
        return FALSE;
    BOOL bSaved = TRUE;
    for (const SageLedgerRecord& record : arrRecords) {
        __int64 nSavedId = 0;
        if (!m_pLedgerRepository->SaveRecord(record, nSavedId, strError)) {
            bSaved = FALSE;
            break;
        }
    }
    CString strRollbackError;
    if (!bSaved || !m_pSqlContext->Commit(strError)) {
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }
    return TRUE;
}

BOOL SageOrderRepository::LoadPriceItems(std::vector<SageOrderPriceItemDto>& arrItems, CString& strError) {
    arrItems.clear();
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_ORDER_SQL_PRICE_ITEMS, pStatement, strError))
        return FALSE;
    int nResult = SQLITE_ROW;
    while ((nResult = sqlite3_step(pStatement)) == SQLITE_ROW) {
        SageOrderPriceItemDto item;
        item.strItemName = RepositoryHelper::GetColumnText(pStatement, SAGE_ORDER_SQL_FIRST_COLUMN);
        item.bHasSalePrice = RepositoryHelper::IsColumnNull(pStatement, SAGE_ORDER_SQL_SALE_COLUMN) ? FALSE : TRUE;
        item.nSalePrice = sqlite3_column_int64(pStatement, SAGE_ORDER_SQL_SALE_COLUMN);
        item.bHasCostPrice = RepositoryHelper::IsColumnNull(pStatement, SAGE_ORDER_SQL_COST_COLUMN) ? FALSE : TRUE;
        item.nCostPrice = sqlite3_column_int64(pStatement, SAGE_ORDER_SQL_COST_COLUMN);
        arrItems.push_back(item);
    }
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}
