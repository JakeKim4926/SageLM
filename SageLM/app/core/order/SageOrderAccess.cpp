#include "pch.h"
#include "app/core/order/SageOrderAccess.h"

namespace {

ISageOrderStore* g_pOrderStore = NULL;

}

namespace SageOrderAccess {

void ConnectStore(ISageOrderStore* pStore) {
    g_pOrderStore = pStore;
}

void DisconnectStore() {
    g_pOrderStore = NULL;
}

ISageOrderStore* FindStore() {
    return g_pOrderStore;
}

}
