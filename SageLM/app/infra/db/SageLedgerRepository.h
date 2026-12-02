#pragma once

#include "pch.h"
#include "app/core/ledger/ISageLedgerStore.h"
#include "app/infra/db/SqlContext.h"

class SageLedgerRepository : public ISageLedgerStore
{
public:
    explicit SageLedgerRepository(SqlContext* pSqlContext);

private:
    SageLedgerRepository(const SageLedgerRepository& rhs);
    SageLedgerRepository& operator=(const SageLedgerRepository& rhs);

public:
    virtual BOOL QueryIds(const SageLedgerFilter& filter, const SageLedgerSort& sort,
                          std::vector<__int64>& arrIds, CString& strError);
    virtual BOOL QuerySummary(const SageLedgerFilter& filter, SageLedgerSummary& summary, CString& strError);
    virtual BOOL LoadRecords(const std::vector<__int64>& arrIds, std::vector<SageLedgerRecord>& arrRecords,
                             CString& strError);
    virtual BOOL LoadCustomerOptions(const CString& strCompany, SageLedgerCustomerOptions& options,
                                     CString& strError);
    virtual BOOL UpdateStatus(const std::vector<__int64>& arrIds, int nStatus, CString& strError);
    virtual BOOL UpdateReceived(const std::vector<__int64>& arrIds, int nReceived, CString& strError);
    virtual BOOL LoadEditOptions(SageLedgerEditOptions& options, CString& strError);
    virtual BOOL SaveRecord(const SageLedgerRecord& record, __int64& nSavedId, CString& strError);
    virtual BOOL DeleteRecords(const std::vector<__int64>& arrIds, CString& strError);

private:
    BOOL Prepare(const CStringA& strSqlA, sqlite3_stmt*& pStatement, CString& strError);
    BOOL BindFilter(sqlite3_stmt* pStatement, const SageLedgerFilter& filter, int& nIndex, CString& strError);
    BOOL QueryCounts(const CStringA& strSelectA, const SageLedgerFilter& filter,
                     std::vector<__int64>& arrValues, CString& strError);
    BOOL QueryTexts(const CStringA& strSqlA, const CString& strParam, std::vector<CString>& arrTexts,
                    CString& strError);
    void ReadRecord(sqlite3_stmt* pStatement, SageLedgerRecord& record);
    BOOL QueryDistinct(const char* pszSql, std::vector<CString>& arrTexts, CString& strError);
    BOOL QueryCustomers(std::vector<SageLedgerCustomerPair>& arrCustomers, CString& strError);
    BOOL BindRecordFields(sqlite3_stmt* pStatement, const SageLedgerRecord& record, CString& strError);
    BOOL DeleteChunk(const std::vector<__int64>& arrIds, size_t nFirst, size_t nCount, CString& strError);
    BOOL UpdateColumn(const char* pszUpdateSql, const std::vector<__int64>& arrIds, int nValue, CString& strError);
    BOOL UpdateChunk(const char* pszUpdateSql, const std::vector<__int64>& arrIds, size_t nFirst, size_t nCount,
                     int nValue, CString& strError);

private:
    SqlContext* m_pSqlContext;
};
