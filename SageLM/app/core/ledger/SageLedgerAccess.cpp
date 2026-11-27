#include "pch.h"
#include "app/core/ledger/SageLedgerAccess.h"

namespace {

ISageLedgerStore* g_pLedgerStore = NULL;

}

namespace SageLedgerAccess {

void ConnectStore(ISageLedgerStore* pStore) {
    g_pLedgerStore = pStore;
}

void DisconnectStore() {
    g_pLedgerStore = NULL;
}

ISageLedgerStore* FindStore() {
    return g_pLedgerStore;
}

}
