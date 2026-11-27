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

private:
    BOOL Prepare(const CStringA& strSqlA, sqlite3_stmt*& pStatement, CString& strError);
    BOOL BindFilter(sqlite3_stmt* pStatement, const SageLedgerFilter& filter, int& nIndex, CString& strError);
    BOOL QueryCounts(const CStringA& strSelectA, const SageLedgerFilter& filter,
                     std::vector<__int64>& arrValues, CString& strError);
    BOOL QueryTexts(const CStringA& strSqlA, const CString& strParam, std::vector<CString>& arrTexts,
                    CString& strError);
    void ReadRecord(sqlite3_stmt* pStatement, SageLedgerRecord& record);

private:
    SqlContext* m_pSqlContext;
};
