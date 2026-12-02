#pragma once

#include "app/core/ledger/ISageLedgerStore.h"

namespace SageLedgerStatusUpdate {
    BOOL Apply(ISageLedgerStore& store, SageLedgerUpdateKind nKind, const std::vector<__int64>& arrIds, CString& strError);
    BOOL NeedsConfirmation(SageLedgerUpdateKind nKind);
}
