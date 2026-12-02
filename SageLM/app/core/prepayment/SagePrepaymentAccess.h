#pragma once

#include "app/core/prepayment/ISagePrepaymentStore.h"

namespace SagePrepaymentAccess {
    void ConnectStore(ISagePrepaymentStore* pStore);
    void DisconnectStore();
    ISagePrepaymentStore* FindStore();
}
