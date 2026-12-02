#pragma once

#include "pch.h"
#include "app/core/price/ISagePriceStore.h"
#include "app/infra/db/SqlContext.h"

class SagePriceRepository : public ISagePriceStore
{
public:
    explicit SagePriceRepository(SqlContext* pSqlContext);

private:
    SagePriceRepository(const SagePriceRepository& rhs);
    SagePriceRepository& operator=(const SagePriceRepository& rhs);

public:
    virtual BOOL LoadPriceItems(std::vector<SagePriceItemDto>& arrItems, CString& strError);
    virtual BOOL SavePriceItem(const SagePriceItemDto& item, __int64& nSavedId, CString& strError);
    virtual BOOL DeletePriceItems(const std::vector<__int64>& arrIds, CString& strError);

private:
    BOOL Prepare(const char* pszSql, sqlite3_stmt*& pStatement, CString& strError);
    BOOL BindItemValues(sqlite3_stmt* pStatement, const SagePriceItemDto& item, CString& strError);
    BOOL BindOptionalMoney(sqlite3_stmt* pStatement, int nIndex, BOOL bHasValue, SageMoney nValue, CString& strError);
    BOOL BindOptionalText(sqlite3_stmt* pStatement, int nIndex, const CString& strValue, CString& strError);
    BOOL StepDone(sqlite3_stmt* pStatement, CString& strError);
    BOOL DeleteChunk(const std::vector<__int64>& arrIds, size_t nFirst, size_t nCount, CString& strError);

private:
    SqlContext* m_pSqlContext;
};
