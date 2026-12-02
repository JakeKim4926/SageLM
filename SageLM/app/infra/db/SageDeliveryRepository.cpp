#include "pch.h"
#include "app/infra/db/SageDeliveryRepository.h"
#include "app/infra/db/RepositoryHelper.h"
#include "app/core/delivery/SageDeliveryPlanner.h"

namespace {

constexpr size_t SAGE_DELIVERY_SQL_CHUNK_SIZE = 500;
constexpr const char* SAGE_DELIVERY_SQL_PARAM_FIRST = "?";
constexpr const char* SAGE_DELIVERY_SQL_PARAM_NEXT = ",?";
constexpr const char* SAGE_DELIVERY_SQL_CLOSE = ")";
constexpr const char* SAGE_DELIVERY_SQL_ITEMS =
    "SELECT o.id, o.company, o.professor, o.order_no, o.item_name, o.unit, o.quantity, o.unit_price, "
    "o.status, o.received, EXISTS (SELECT 1 FROM SageIssuedDocumentItem di "
    "JOIN SageIssuedDocument d ON d.id = di.document_id "
    "WHERE di.order_item_id = o.id AND d.doc_type = %d) "
    "FROM SageOrderItem o WHERE o.id IN (";
constexpr const char* SAGE_DELIVERY_SQL_PRICES =
    "SELECT item_name, sale_price FROM SagePriceItem WHERE item_name IN (";
constexpr const char* SAGE_DELIVERY_SQL_INSERT_DOCUMENT =
    "INSERT INTO SageIssuedDocument (doc_type, issue_date, company, professor, total, file_path) "
    "VALUES (?, ?, ?, ?, ?, ?)";
constexpr const char* SAGE_DELIVERY_SQL_INSERT_ITEM =
    "INSERT INTO SageIssuedDocumentItem (document_id, order_item_id, order_no, quantity) VALUES (?, ?, ?, ?)";
constexpr const char* SAGE_DELIVERY_SQL_UPSERT_PRICE =
    "INSERT INTO SagePriceItem (item_name, sale_price) VALUES (?, ?) "
    "ON CONFLICT(item_name) DO UPDATE SET sale_price = excluded.sale_price";
constexpr LPCWSTR SAGE_UI_DELIVERY_DB_CLOSED = L"SQLite DB가 열려 있지 않습니다.";

enum SageDeliveryItemColumn
{
    SAGE_DELIVERY_ITEM_COL_ID,
    SAGE_DELIVERY_ITEM_COL_COMPANY,
    SAGE_DELIVERY_ITEM_COL_PROFESSOR,
    SAGE_DELIVERY_ITEM_COL_ORDER_NO,
    SAGE_DELIVERY_ITEM_COL_ITEM_NAME,
    SAGE_DELIVERY_ITEM_COL_UNIT,
    SAGE_DELIVERY_ITEM_COL_QUANTITY,
    SAGE_DELIVERY_ITEM_COL_UNIT_PRICE,
    SAGE_DELIVERY_ITEM_COL_STATUS,
    SAGE_DELIVERY_ITEM_COL_RECEIVED,
    SAGE_DELIVERY_ITEM_COL_ISSUED
};

enum SageDeliveryPriceColumn
{
    SAGE_DELIVERY_PRICE_COL_NAME,
    SAGE_DELIVERY_PRICE_COL_SALE
};

enum SageDeliveryDocumentParam
{
    SAGE_DELIVERY_DOC_PARAM_TYPE = 1,
    SAGE_DELIVERY_DOC_PARAM_DATE,
    SAGE_DELIVERY_DOC_PARAM_COMPANY,
    SAGE_DELIVERY_DOC_PARAM_PROFESSOR,
    SAGE_DELIVERY_DOC_PARAM_TOTAL,
    SAGE_DELIVERY_DOC_PARAM_PATH
};

enum SageDeliveryItemParam
{
    SAGE_DELIVERY_ITEM_PARAM_DOCUMENT = 1,
    SAGE_DELIVERY_ITEM_PARAM_ORDER_ITEM,
    SAGE_DELIVERY_ITEM_PARAM_ORDER_NO,
    SAGE_DELIVERY_ITEM_PARAM_QUANTITY
};

enum SageDeliveryPriceParam
{
    SAGE_DELIVERY_PRICE_PARAM_NAME = 1,
    SAGE_DELIVERY_PRICE_PARAM_SALE
};

CStringA AppendParams(const char* pszSql, size_t nCount) {
    CStringA strSqlA = pszSql;
    for (size_t i = 0; i < nCount; ++i)
        strSqlA += (i == 0) ? SAGE_DELIVERY_SQL_PARAM_FIRST : SAGE_DELIVERY_SQL_PARAM_NEXT;
    strSqlA += SAGE_DELIVERY_SQL_CLOSE;
    return strSqlA;
}

size_t GetChunkCount(size_t nTotal, size_t nFirst) {
    size_t nRemaining = nTotal - nFirst;
    return (nRemaining < SAGE_DELIVERY_SQL_CHUNK_SIZE) ? nRemaining : SAGE_DELIVERY_SQL_CHUNK_SIZE;
}

void ReadItem(sqlite3_stmt* pStatement, SageDeliveryItemDto& item) {
    item.m_nOrderItemId = sqlite3_column_int64(pStatement, SAGE_DELIVERY_ITEM_COL_ID);
    item.m_strCompany = RepositoryHelper::GetColumnText(pStatement, SAGE_DELIVERY_ITEM_COL_COMPANY);
    item.m_strProfessor = RepositoryHelper::GetColumnText(pStatement, SAGE_DELIVERY_ITEM_COL_PROFESSOR);
    item.m_strOrderNo = RepositoryHelper::GetColumnText(pStatement, SAGE_DELIVERY_ITEM_COL_ORDER_NO);
    item.m_strItemName = RepositoryHelper::GetColumnText(pStatement, SAGE_DELIVERY_ITEM_COL_ITEM_NAME);
    item.m_strUnit = RepositoryHelper::GetColumnText(pStatement, SAGE_DELIVERY_ITEM_COL_UNIT);
    item.m_nQuantity = sqlite3_column_int(pStatement, SAGE_DELIVERY_ITEM_COL_QUANTITY);
    item.m_bHasUnitPrice = RepositoryHelper::IsColumnNull(pStatement, SAGE_DELIVERY_ITEM_COL_UNIT_PRICE) ? FALSE : TRUE;
    item.m_nUnitPrice = sqlite3_column_int64(pStatement, SAGE_DELIVERY_ITEM_COL_UNIT_PRICE);
    item.m_nStatus = sqlite3_column_int(pStatement, SAGE_DELIVERY_ITEM_COL_STATUS);
    item.m_nReceived = sqlite3_column_int(pStatement, SAGE_DELIVERY_ITEM_COL_RECEIVED);
    item.m_bIssued = (sqlite3_column_int(pStatement, SAGE_DELIVERY_ITEM_COL_ISSUED) != 0) ? TRUE : FALSE;
}

}

SageDeliveryRepository::SageDeliveryRepository(SqlContext* pSqlContext)
    : m_pSqlContext(pSqlContext) {
}

BOOL SageDeliveryRepository::Prepare(const CStringA& strSqlA, sqlite3_stmt*& pStatement, CString& strError) {
    pStatement = NULL;
    if (m_pSqlContext == NULL || !m_pSqlContext->IsOpened()) {
        strError = SAGE_UI_DELIVERY_DB_CLOSED;
        return FALSE;
    }
    if (sqlite3_prepare_v2(m_pSqlContext->GetDb(), strSqlA.GetString(), -1, &pStatement, NULL) != SQLITE_OK) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageDeliveryRepository::LoadDeliveryItems(const std::vector<__int64>& arrOrderItemIds,
                                               std::vector<SageDeliveryItemDto>& arrItems, CString& strError) {
    arrItems.clear();
    std::map<__int64, SageDeliveryItemDto> mapItems;
    for (size_t nFirst = 0; nFirst < arrOrderItemIds.size(); nFirst += SAGE_DELIVERY_SQL_CHUNK_SIZE) {
        if (!LoadItemChunk(arrOrderItemIds, nFirst, GetChunkCount(arrOrderItemIds.size(), nFirst), mapItems, strError))
            return FALSE;
    }
    for (__int64 nId : arrOrderItemIds) {
        std::map<__int64, SageDeliveryItemDto>::const_iterator it = mapItems.find(nId);
        if (it != mapItems.end())
            arrItems.push_back(it->second);
    }
    return TRUE;
}

BOOL SageDeliveryRepository::LoadItemChunk(const std::vector<__int64>& arrIds, size_t nFirst, size_t nCount,
                                           std::map<__int64, SageDeliveryItemDto>& mapItems, CString& strError) {
    CStringA strSelectA;
    strSelectA.Format(SAGE_DELIVERY_SQL_ITEMS, SAGE_ISSUED_DOC_DELIVERY);
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(AppendParams(strSelectA, nCount), pStatement, strError))
        return FALSE;
    for (size_t i = 0; i < nCount; ++i) {
        if (!RepositoryHelper::BindInt64(pStatement, static_cast<int>(i) + 1, arrIds[nFirst + i], strError)) {
            sqlite3_finalize(pStatement);
            return FALSE;
        }
    }
    int nResult = SQLITE_ROW;
    while ((nResult = sqlite3_step(pStatement)) == SQLITE_ROW) {
        SageDeliveryItemDto item;
        ReadItem(pStatement, item);
        mapItems[item.m_nOrderItemId] = item;
    }
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageDeliveryRepository::LoadStoredPrices(const std::vector<CString>& arrItemNames,
                                              std::map<CString, SageStoredPriceDto>& mapPrices, CString& strError) {
    mapPrices.clear();
    for (size_t nFirst = 0; nFirst < arrItemNames.size(); nFirst += SAGE_DELIVERY_SQL_CHUNK_SIZE) {
        if (!LoadPriceChunk(arrItemNames, nFirst, GetChunkCount(arrItemNames.size(), nFirst), mapPrices, strError))
            return FALSE;
    }
    return TRUE;
}

BOOL SageDeliveryRepository::LoadPriceChunk(const std::vector<CString>& arrNames, size_t nFirst, size_t nCount,
                                            std::map<CString, SageStoredPriceDto>& mapPrices, CString& strError) {
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(AppendParams(SAGE_DELIVERY_SQL_PRICES, nCount), pStatement, strError))
        return FALSE;
    for (size_t i = 0; i < nCount; ++i) {
        if (!RepositoryHelper::BindText(pStatement, static_cast<int>(i) + 1, arrNames[nFirst + i], strError)) {
            sqlite3_finalize(pStatement);
            return FALSE;
        }
    }
    int nResult = SQLITE_ROW;
    while ((nResult = sqlite3_step(pStatement)) == SQLITE_ROW) {
        SageStoredPriceDto price;
        price.m_bHasSalePrice = RepositoryHelper::IsColumnNull(pStatement, SAGE_DELIVERY_PRICE_COL_SALE) ? FALSE : TRUE;
        price.m_nSalePrice = sqlite3_column_int64(pStatement, SAGE_DELIVERY_PRICE_COL_SALE);
        mapPrices[RepositoryHelper::GetColumnText(pStatement, SAGE_DELIVERY_PRICE_COL_NAME)] = price;
    }
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SageDeliveryRepository::RunInTransaction(BOOL bWritten, CString& strError) {
    CString strRollbackError;
    if (!bWritten) {
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }
    if (!m_pSqlContext->Commit(strError)) {
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }
    return TRUE;
}

BOOL SageDeliveryRepository::SaveIssuedFile(const SageDeliveryFileDto& file, const CString& strFilePath,
                                            CString& strError) {
    if (m_pSqlContext == NULL || !m_pSqlContext->BeginTransaction(strError))
        return FALSE;
    BOOL bWritten = TRUE;
    for (const SageDeliveryBlockDto& block : file.m_arrBlocks) {
        if (!InsertIssuedBlock(file, block, strFilePath, strError)) {
            bWritten = FALSE;
            break;
        }
    }
    return RunInTransaction(bWritten, strError);
}

BOOL SageDeliveryRepository::InsertIssuedBlock(const SageDeliveryFileDto& file, const SageDeliveryBlockDto& block,
                                               const CString& strFilePath, CString& strError) {
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_DELIVERY_SQL_INSERT_DOCUMENT, pStatement, strError))
        return FALSE;
    BOOL bBound = RepositoryHelper::BindInt(pStatement, SAGE_DELIVERY_DOC_PARAM_TYPE, SAGE_ISSUED_DOC_DELIVERY, strError)
        && RepositoryHelper::BindText(pStatement, SAGE_DELIVERY_DOC_PARAM_DATE, block.m_strDate, strError)
        && RepositoryHelper::BindText(pStatement, SAGE_DELIVERY_DOC_PARAM_COMPANY, file.m_strCompany, strError)
        && RepositoryHelper::BindText(pStatement, SAGE_DELIVERY_DOC_PARAM_PROFESSOR, block.m_strProfessor, strError)
        && RepositoryHelper::BindInt64(pStatement, SAGE_DELIVERY_DOC_PARAM_TOTAL,
                                       SageDeliveryPlanner::CalcBlockTotal(block), strError)
        && RepositoryHelper::BindText(pStatement, SAGE_DELIVERY_DOC_PARAM_PATH, strFilePath, strError);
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
    return InsertIssuedItems(sqlite3_last_insert_rowid(m_pSqlContext->GetDb()), block, strError);
}

BOOL SageDeliveryRepository::InsertIssuedItems(__int64 nDocumentId, const SageDeliveryBlockDto& block,
                                               CString& strError) {
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_DELIVERY_SQL_INSERT_ITEM, pStatement, strError))
        return FALSE;
    for (const SageDeliveryItemDto& item : block.m_arrItems) {
        sqlite3_reset(pStatement);
        BOOL bBound = RepositoryHelper::BindInt64(pStatement, SAGE_DELIVERY_ITEM_PARAM_DOCUMENT, nDocumentId, strError)
            && RepositoryHelper::BindInt64(pStatement, SAGE_DELIVERY_ITEM_PARAM_ORDER_ITEM, item.m_nOrderItemId, strError)
            && RepositoryHelper::BindText(pStatement, SAGE_DELIVERY_ITEM_PARAM_ORDER_NO, item.m_strOrderNo, strError)
            && RepositoryHelper::BindInt(pStatement, SAGE_DELIVERY_ITEM_PARAM_QUANTITY, item.m_nQuantity, strError);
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

BOOL SageDeliveryRepository::SaveSalePrices(const std::vector<SageDeliveryPriceCheckDto>& arrPrices,
                                            CString& strError) {
    if (m_pSqlContext == NULL || !m_pSqlContext->BeginTransaction(strError))
        return FALSE;
    return RunInTransaction(UpsertSalePrices(arrPrices, strError), strError);
}

BOOL SageDeliveryRepository::UpsertSalePrices(const std::vector<SageDeliveryPriceCheckDto>& arrPrices,
                                              CString& strError) {
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_DELIVERY_SQL_UPSERT_PRICE, pStatement, strError))
        return FALSE;
    for (const SageDeliveryPriceCheckDto& price : arrPrices) {
        sqlite3_reset(pStatement);
        BOOL bBound = RepositoryHelper::BindText(pStatement, SAGE_DELIVERY_PRICE_PARAM_NAME, price.m_strItemName, strError)
            && RepositoryHelper::BindInt64(pStatement, SAGE_DELIVERY_PRICE_PARAM_SALE, price.m_nNewPrice, strError);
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
