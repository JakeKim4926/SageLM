#include "pch.h"
#include "app/core/price/SagePriceAccess.h"

namespace {

ISagePriceStore* g_pPriceStore = NULL;

}

namespace SagePriceAccess {

void ConnectStore(ISagePriceStore* pStore) {
    g_pPriceStore = pStore;
}

void DisconnectStore() {
    g_pPriceStore = NULL;
}

ISagePriceStore* FindStore() {
    return g_pPriceStore;
}

}
