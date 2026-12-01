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

private:
    BOOL Prepare(const char* pszSql, sqlite3_stmt*& pStatement, CString& strError);

private:
    SqlContext* m_pSqlContext;
};
