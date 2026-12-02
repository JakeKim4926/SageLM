#pragma once

#include "app/core/ledger/SageLedgerTypes.h"

namespace SageLedgerFormatter {
    CString FormatMoney(SageMoney nMoney);
    CString FormatInteger(__int64 nValue);
    BOOL FindProfitRate(const SageLedgerRecord& record, CString& strRate);
    CString FormatField(const SageLedgerRecord& record, int nColumn);
    LPCWSTR GetStatusText(int nStatus);
    BOOL IsReceived(const SageLedgerRecord& record);
}
