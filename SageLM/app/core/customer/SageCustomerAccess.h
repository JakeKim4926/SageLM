#pragma once

#include "app/core/customer/ISageCustomerStore.h"

namespace SageCustomerAccess {
    void ConnectStore(ISageCustomerStore* pStore);
    void DisconnectStore();
    ISageCustomerStore* FindStore();
}
