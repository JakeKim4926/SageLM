#include "pch.h"
#include "app/infra/db/SageOrderRepository.h"
#include "app/infra/db/SageLedgerRepository.h"
#include "app/infra/db/RepositoryHelper.h"
#include "app/core/import/SageImportDefine.h"

namespace {

constexpr const char* SAGE_ORDER_SQL_NUMBERS =
    "SELECT order_no FROM SageOrderItem WHERE substr(order_no, 1, ?) = ?";
constexpr const char* SAGE_ORDER_SQL_EXISTING = "SELECT order_no FROM SageOrderItem WHERE order_no IN (";
constexpr const char* SAGE_ORDER_SQL_PRICE_ITEMS =
    "SELECT item_name, sale_price, cost_price FROM SagePriceItem ORDER BY item_name";
constexpr const char* SAGE_ORDER_SQL_CONFIRM_ROWS =
    "SELECT id, status, order_date, company, professor, order_no FROM SageOrderItem WHERE id IN (";
constexpr const char* SAGE_ORDER_SQL_CONFIRM_STATUS = "UPDATE SageOrderItem SET status = ? WHERE id IN (";
constexpr const char* SAGE_ORDER_SQL_SET_ORDER_NO = "UPDATE SageOrderItem SET order_no = ? WHERE id = ?";
constexpr const char* SAGE_ORDER_SQL_PARAM_FIRST = "?";
constexpr const char* SAGE_ORDER_SQL_PARAM_NEXT = ",?";
constexpr const char* SAGE_ORDER_SQL_CLOSE = ")";
constexpr int SAGE_ORDER_SQL_FIRST_PARAM = 1;
constexpr int SAGE_ORDER_SQL_SECOND_PARAM = 2;
constexpr int SAGE_ORDER_SQL_FIRST_COLUMN = 0;
constexpr int SAGE_ORDER_SQL_SALE_COLUMN = 1;
constexpr int SAGE_ORDER_SQL_COST_COLUMN = 2;
constexpr size_t SAGE_ORDER_SQL_CHUNK_SIZE = 500;

enum SageOrderConfirmColumn
{
    SAGE_ORDER_CONFIRM_COL_ID,
    SAGE_ORDER_CONFIRM_COL_STATUS,
    SAGE_ORDER_CONFIRM_COL_DATE,
    SAGE_ORDER_CONFIRM_COL_COMPANY,
    SAGE_ORDER_CONFIRM_COL_PROFESSOR,
    SAGE_ORDER_CONFIRM_COL_ORDER_NO
};

size_t GetChunkCount(size_t nTotal, size_t nFirst) {
    size_t nRemaining = nTotal - nFirst;
    return (nRemaining < SAGE_ORDER_SQL_CHUNK_SIZE) ? nRemaining : SAGE_ORDER_SQL_CHUNK_SIZE;
}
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

BOOL SageOrderRepository::PrepareIdList(const char* pszSqlHead, const std::vector<__int64>& arrIds, size_t nFirst, size_t nCount,
                                        int nFirstParam, sqlite3_stmt*& pStatement, CString& strError) {
    CStringA strSqlA = pszSqlHead;
    for (size_t i = 0; i < nCount; ++i)
        strSqlA += (i == 0) ? SAGE_ORDER_SQL_PARAM_FIRST : SAGE_ORDER_SQL_PARAM_NEXT;
    strSqlA += SAGE_ORDER_SQL_CLOSE;
    if (!Prepare(strSqlA, pStatement, strError))
        return FALSE;
    for (size_t i = 0; i < nCount; ++i) {
        if (!RepositoryHelper::BindInt64(pStatement, nFirstParam + static_cast<int>(i), arrIds[nFirst + i], strError)) {
            sqlite3_finalize(pStatement);
            pStatement = NULL;
            return FALSE;
        }
    }
    return TRUE;
}

BOOL SageOrderRepository::LoadConfirmChunk(const std::vector<__int64>& arrIds, size_t nFirst, size_t nCount,
                                           std::vector<SageOrderConfirmRowDto>& arrRows, CString& strError) {
    sqlite3_stmt* pStatement = NULL;
    if (!PrepareIdList(SAGE_ORDER_SQL_CONFIRM_ROWS, arrIds, nFirst, nCount, SAGE_ORDER_SQL_FIRST_PARAM, pStatement, strError))
        return FALSE;
    int nResult = SQLITE_ROW;
    while ((nResult = sqlite3_step(pStatement)) == SQLITE_ROW) {
        SageOrderConfirmRowDto row;
        row.nId = sqlite3_column_int64(pStatement, SAGE_ORDER_CONFIRM_COL_ID);
        row.nStatus = sqlite3_column_int(pStatement, SAGE_ORDER_CONFIRM_COL_STATUS);
        row.strOrderDate = RepositoryHelper::GetColumnText(pStatement, SAGE_ORDER_CONFIRM_COL_DATE);
        row.strCompany = RepositoryHelper::GetColumnText(pStatement, SAGE_ORDER_CONFIRM_COL_COMPANY);
        row.strProfessor = RepositoryHelper::GetColumnText(pStatement, SAGE_ORDER_CONFIRM_COL_PROFESSOR);
        row.strOrderNo = RepositoryHelper::GetColumnText(pStatement, SAGE_ORDER_CONFIRM_COL_ORDER_NO);
        arrRows.push_back(row);
    }
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageOrderRepository::LoadConfirmRows(const std::vector<__int64>& arrIds, std::vector<SageOrderConfirmRowDto>& arrRows,
                                          CString& strError) {
    arrRows.clear();
    for (size_t nFirst = 0; nFirst < arrIds.size(); nFirst += SAGE_ORDER_SQL_CHUNK_SIZE) {
        if (!LoadConfirmChunk(arrIds, nFirst, GetChunkCount(arrIds.size(), nFirst), arrRows, strError))
            return FALSE;
    }
    return TRUE;
}

BOOL SageOrderRepository::UpdateStatusChunk(const std::vector<__int64>& arrIds, size_t nFirst, size_t nCount, CString& strError) {
    sqlite3_stmt* pStatement = NULL;
    if (!PrepareIdList(SAGE_ORDER_SQL_CONFIRM_STATUS, arrIds, nFirst, nCount, SAGE_ORDER_SQL_SECOND_PARAM, pStatement, strError))
        return FALSE;
    if (!RepositoryHelper::BindInt(pStatement, SAGE_ORDER_SQL_FIRST_PARAM, SAGE_ORDER_STATUS_CONFIRMED, strError)) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    int nResult = sqlite3_step(pStatement);
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageOrderRepository::UpdateOrderNumber(const SageOrderNumberAssignmentDto& assignment, CString& strError) {
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_ORDER_SQL_SET_ORDER_NO, pStatement, strError))
        return FALSE;
    if (!RepositoryHelper::BindText(pStatement, SAGE_ORDER_SQL_FIRST_PARAM, assignment.strOrderNo, strError) ||
        !RepositoryHelper::BindInt64(pStatement, SAGE_ORDER_SQL_SECOND_PARAM, assignment.nId, strError)) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    int nResult = sqlite3_step(pStatement);
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageOrderRepository::ConfirmOrders(const std::vector<__int64>& arrIds,
                                        const std::vector<SageOrderNumberAssignmentDto>& arrAssignments, CString& strError) {
    if (m_pSqlContext == NULL || !m_pSqlContext->IsOpened() || !m_pSqlContext->BeginTransaction(strError))
        return FALSE;
    BOOL bWritten = TRUE;
    for (size_t nFirst = 0; nFirst < arrIds.size() && bWritten; nFirst += SAGE_ORDER_SQL_CHUNK_SIZE)
        bWritten = UpdateStatusChunk(arrIds, nFirst, GetChunkCount(arrIds.size(), nFirst), strError);
    for (size_t i = 0; i < arrAssignments.size() && bWritten; ++i)
        bWritten = UpdateOrderNumber(arrAssignments[i], strError);
    CString strRollbackError;
    if (!bWritten || !m_pSqlContext->Commit(strError)) {
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }
    return TRUE;
}
