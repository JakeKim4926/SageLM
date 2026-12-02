#pragma once

#include "app/core/ledger/SageLedgerTypes.h"

namespace SageLedgerColumns {
    int GetColumnCount();
    const SageLedgerColumnSpec& GetColumn(int nColumn);
    int GetFrozenCount();
    LPCWSTR GetGroupLabel(int nGroup);
    LPCWSTR GetGroupToggleLabel(int nGroup);
    BOOL IsCollapsibleGroup(int nGroup);
}
