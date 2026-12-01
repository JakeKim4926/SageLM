#pragma once

#include "app/core/order/ISageOrderStore.h"

namespace SageOrderAccess {
    void ConnectStore(ISageOrderStore* pStore);
    void DisconnectStore();
    ISageOrderStore* FindStore();
}
