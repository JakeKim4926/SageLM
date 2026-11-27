#pragma once

#include "app/core/import/ISageLedgerImportStore.h"
#include "app/infra/db/SqlContext.h"

class SageLedgerImportRepository : public ISageLedgerImportStore
{
public:
    explicit SageLedgerImportRepository(SqlContext* pSqlContext);

private:
    SageLedgerImportRepository(const SageLedgerImportRepository& rhs);
    SageLedgerImportRepository& operator=(const SageLedgerImportRepository& rhs);

public:
    virtual BOOL HasLedgerData(BOOL& bHasData, CString& strError);
    virtual BOOL ReplaceLedgerData(const SageLedgerImportData& data, CString& strError);

private:
    BOOL WriteLedgerData(const SageLedgerImportData& data, CString& strError);
    BOOL InsertOrderItems(const std::vector<SageImportRecord>& arrRecords, CString& strError);
    BOOL InsertPrepayments(const std::vector<SageImportRecord>& arrRecords, CString& strError);
    BOOL InsertPriceItems(const std::vector<SagePriceRecord>& arrItems, CString& strError);
    BOOL InsertCellMemos(const std::vector<SageImportComment>& arrComments, CString& strError);

private:
    SqlContext* m_pSqlContext;
};
