#include "pch.h"
#include "app/core/customer/SageCustomerAccess.h"

namespace {

ISageCustomerStore* g_pCustomerStore = NULL;

}

namespace SageCustomerAccess {

void ConnectStore(ISageCustomerStore* pStore) {
    g_pCustomerStore = pStore;
}

void DisconnectStore() {
    g_pCustomerStore = NULL;
}

ISageCustomerStore* FindStore() {
    return g_pCustomerStore;
}

}
