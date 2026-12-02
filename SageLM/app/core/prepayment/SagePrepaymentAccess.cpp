#include "pch.h"
#include "app/core/prepayment/SagePrepaymentAccess.h"

namespace {

ISagePrepaymentStore* g_pPrepaymentStore = NULL;

}

namespace SagePrepaymentAccess {

void ConnectStore(ISagePrepaymentStore* pStore) {
    g_pPrepaymentStore = pStore;
}

void DisconnectStore() {
    g_pPrepaymentStore = NULL;
}

ISagePrepaymentStore* FindStore() {
    return g_pPrepaymentStore;
}

}
