#pragma once

#include "app/core/ledger/SageLedgerTypes.h"

enum SageLedgerEditRule
{
    SAGE_LEDGER_EDIT_NONE,
    SAGE_LEDGER_EDIT_TEXT,
    SAGE_LEDGER_EDIT_DATE_STRICT,
    SAGE_LEDGER_EDIT_DATE_KEEP_RAW,
    SAGE_LEDGER_EDIT_INTEGER_STRICT,
    SAGE_LEDGER_EDIT_INTEGER_KEEP_RAW,
    SAGE_LEDGER_EDIT_MONEY_STRICT,
    SAGE_LEDGER_EDIT_CALCULATED
};

namespace SageLedgerRowEditor {
    SageLedgerEditRule GetEditRule(int nColumn);
    BOOL ParseInput(int nColumn, const CString& strInput, SageFieldValue& outValue);
    BOOL ApplyInputs(const std::vector<CString>& arrInputs, SageLedgerRecord& record, int& nErrorColumn, CString& strError);
    void ApplyCalculatedFields(SageLedgerRecord& record);
    SageLedgerRecord CreateNewRecord(const CString& strToday);
}
