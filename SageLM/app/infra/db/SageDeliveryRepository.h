#pragma once

#include "pch.h"
#include "app/core/delivery/ISageDeliveryStore.h"
#include "app/infra/db/SqlContext.h"

class SageDeliveryRepository : public ISageDeliveryStore
{
public:
    explicit SageDeliveryRepository(SqlContext* pSqlContext);

private:
    SageDeliveryRepository(const SageDeliveryRepository& rhs);
    SageDeliveryRepository& operator=(const SageDeliveryRepository& rhs);

public:
    virtual BOOL LoadDeliveryItems(const std::vector<__int64>& arrOrderItemIds,
                                   std::vector<SageDeliveryItemDto>& arrItems, CString& strError);
    virtual BOOL LoadStoredPrices(const std::vector<CString>& arrItemNames,
                                  std::map<CString, SageStoredPriceDto>& mapPrices, CString& strError);
    virtual BOOL SaveIssuedFile(const SageDeliveryFileDto& file, const CString& strFilePath, CString& strError);
    virtual BOOL SaveSalePrices(const std::vector<SageDeliveryPriceCheckDto>& arrPrices, CString& strError);

private:
    BOOL Prepare(const CStringA& strSqlA, sqlite3_stmt*& pStatement, CString& strError);
    BOOL LoadItemChunk(const std::vector<__int64>& arrIds, size_t nFirst, size_t nCount,
                       std::map<__int64, SageDeliveryItemDto>& mapItems, CString& strError);
    BOOL LoadPriceChunk(const std::vector<CString>& arrNames, size_t nFirst, size_t nCount,
                        std::map<CString, SageStoredPriceDto>& mapPrices, CString& strError);
    BOOL InsertIssuedBlock(const SageDeliveryFileDto& file, const SageDeliveryBlockDto& block,
                           const CString& strFilePath, CString& strError);
    BOOL InsertIssuedItems(__int64 nDocumentId, const SageDeliveryBlockDto& block, CString& strError);
    BOOL UpsertSalePrices(const std::vector<SageDeliveryPriceCheckDto>& arrPrices, CString& strError);
    BOOL RunInTransaction(BOOL bWritten, CString& strError);

private:
    SqlContext* m_pSqlContext;
};
