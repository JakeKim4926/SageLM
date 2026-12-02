#pragma once

#include "app/core/ledger/ISageLedgerStore.h"

namespace SageLedgerAccess {
    void ConnectStore(ISageLedgerStore* pStore);
    void DisconnectStore();
    ISageLedgerStore* FindStore();
}
