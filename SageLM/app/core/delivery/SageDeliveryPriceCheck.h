#pragma once

#include "app/core/delivery/SageDeliveryDto.h"

namespace SageDeliveryPriceCheck {
    void CollectItemNames(const std::vector<SageDeliveryItemDto>& arrItems, std::vector<CString>& outNames);
    void Compare(const std::vector<SageDeliveryItemDto>& arrItems,
                 const std::map<CString, SageStoredPriceDto>& mapStoredPrices,
                 std::vector<SageDeliveryPriceCheckDto>& outChecks);
}
