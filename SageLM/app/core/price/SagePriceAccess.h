#pragma once

#include "app/core/price/ISagePriceStore.h"

namespace SagePriceAccess {
    void ConnectStore(ISagePriceStore* pStore);
    void DisconnectStore();
    ISagePriceStore* FindStore();
}
