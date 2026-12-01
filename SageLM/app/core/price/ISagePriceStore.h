#pragma once

#include "app/core/price/SagePriceDto.h"
#include <vector>

class ISagePriceStore
{
public:
    virtual ~ISagePriceStore() {}

    virtual BOOL LoadPriceItems(std::vector<SagePriceItemDto>& arrItems, CString& strError) = 0;
    virtual BOOL SavePriceItem(const SagePriceItemDto& item, __int64& nSavedId, CString& strError) = 0;
    virtual BOOL DeletePriceItems(const std::vector<__int64>& arrIds, CString& strError) = 0;
};
