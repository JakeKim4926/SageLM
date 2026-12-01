#pragma once

#include "app/core/ledger/SageLedgerTypes.h"

class ISageLedgerStore
{
public:
    virtual ~ISageLedgerStore() {}

    virtual BOOL QueryIds(const SageLedgerFilter& filter, const SageLedgerSort& sort,
                          std::vector<__int64>& arrIds, CString& strError) = 0;
    virtual BOOL QuerySummary(const SageLedgerFilter& filter, SageLedgerSummary& summary, CString& strError) = 0;
    virtual BOOL LoadRecords(const std::vector<__int64>& arrIds, std::vector<SageLedgerRecord>& arrRecords,
                             CString& strError) = 0;
    virtual BOOL LoadCustomerOptions(const CString& strCompany, SageLedgerCustomerOptions& options,
                                     CString& strError) = 0;
    virtual BOOL UpdateStatus(const std::vector<__int64>& arrIds, int nStatus, CString& strError) = 0;
    virtual BOOL UpdateReceived(const std::vector<__int64>& arrIds, int nReceived, CString& strError) = 0;
    virtual BOOL LoadEditOptions(SageLedgerEditOptions& options, CString& strError) = 0;
    virtual BOOL SaveRecord(const SageLedgerRecord& record, __int64& nSavedId, CString& strError) = 0;
    virtual BOOL DeleteRecords(const std::vector<__int64>& arrIds, CString& strError) = 0;
};
