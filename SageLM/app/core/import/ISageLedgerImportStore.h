#pragma once

#include "app/core/import/SageImportTypes.h"

class ISageLedgerImportStore
{
public:
    virtual ~ISageLedgerImportStore() {}

    virtual BOOL HasLedgerData(BOOL& bHasData, CString& strError) = 0;
    virtual BOOL ReplaceLedgerData(const SageLedgerImportData& data, CString& strError) = 0;
};
