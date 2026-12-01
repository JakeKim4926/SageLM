#include "pch.h"
#include "app/core/delivery/SageDeliveryAccess.h"

namespace {

ISageDeliveryStore* g_pDeliveryStore = NULL;
ISageDeliveryWriter* g_pDeliveryWriter = NULL;

}

namespace SageDeliveryAccess {

void Connect(ISageDeliveryStore* pStore, ISageDeliveryWriter* pWriter) {
    g_pDeliveryStore = pStore;
    g_pDeliveryWriter = pWriter;
}

void Disconnect() {
    g_pDeliveryStore = NULL;
    g_pDeliveryWriter = NULL;
}

ISageDeliveryStore* FindStore() {
    return g_pDeliveryStore;
}

ISageDeliveryWriter* FindWriter() {
    return g_pDeliveryWriter;
}

}
