#pragma once

#include "pch.h"
#include "app/core/order/ISageOrderStore.h"
#include "app/infra/db/SqlContext.h"

class SageLedgerRepository;

class SageOrderRepository : public ISageOrderStore
{
public:
    SageOrderRepository(SqlContext* pSqlContext, SageLedgerRepository* pLedgerRepository);

private:
    SageOrderRepository(const SageOrderRepository& rhs);
    SageOrderRepository& operator=(const SageOrderRepository& rhs);

public:
    virtual BOOL LoadOrderNumbers(const CString& strNumberHead, std::vector<CString>& arrOrderNos, CString& strError);
    virtual BOOL FindExistingOrderNumbers(const std::vector<CString>& arrOrderNos, std::vector<CString>& arrExisting,
                                          CString& strError);
    virtual BOOL SaveOrderRecords(const std::vector<SageLedgerRecord>& arrRecords, CString& strError);
    virtual BOOL LoadPriceItems(std::vector<SageOrderPriceItemDto>& arrItems, CString& strError);
    virtual BOOL LoadConfirmRows(const std::vector<__int64>& arrIds, std::vector<SageOrderConfirmRowDto>& arrRows,
                                 CString& strError);
    virtual BOOL ConfirmOrders(const std::vector<__int64>& arrIds,
                               const std::vector<SageOrderNumberAssignmentDto>& arrAssignments, CString& strError);

private:
    BOOL Prepare(const CStringA& strSqlA, sqlite3_stmt*& pStatement, CString& strError);
    BOOL CollectTexts(sqlite3_stmt* pStatement, std::vector<CString>& arrTexts, CString& strError);
    BOOL PrepareIdList(const char* pszSqlHead, const std::vector<__int64>& arrIds, size_t nFirst, size_t nCount,
                       int nFirstParam, sqlite3_stmt*& pStatement, CString& strError);
    BOOL LoadConfirmChunk(const std::vector<__int64>& arrIds, size_t nFirst, size_t nCount,
                          std::vector<SageOrderConfirmRowDto>& arrRows, CString& strError);
    BOOL UpdateStatusChunk(const std::vector<__int64>& arrIds, size_t nFirst, size_t nCount, CString& strError);
    BOOL UpdateOrderNumber(const SageOrderNumberAssignmentDto& assignment, CString& strError);

private:
    SqlContext* m_pSqlContext;
    SageLedgerRepository* m_pLedgerRepository;
};
