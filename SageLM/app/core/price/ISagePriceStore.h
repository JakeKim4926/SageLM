#pragma once

#include "app/core/price/SagePriceDto.h"
#include <vector>

class ISagePriceStore
{
public:
    virtual ~ISagePriceStore() {}

    virtual BOOL LoadPriceItems(std::vector<SagePriceItemDto>& arrItems, CString& strError) = 0;
};
