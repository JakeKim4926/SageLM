#pragma once

#include "app/core/delivery/ISageDeliveryStore.h"
#include "app/core/delivery/ISageDeliveryWriter.h"

namespace SageDeliveryAccess {
    void Connect(ISageDeliveryStore* pStore, ISageDeliveryWriter* pWriter);
    void Disconnect();
    ISageDeliveryStore* FindStore();
    ISageDeliveryWriter* FindWriter();
}
