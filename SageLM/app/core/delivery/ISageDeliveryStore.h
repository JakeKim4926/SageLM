#pragma once

#include "app/core/delivery/SageDeliveryDto.h"

class ISageDeliveryStore
{
public:
    virtual ~ISageDeliveryStore() {}

    virtual BOOL LoadDeliveryItems(const std::vector<__int64>& arrOrderItemIds,
                                   std::vector<SageDeliveryItemDto>& arrItems, CString& strError) = 0;
    virtual BOOL LoadStoredPrices(const std::vector<CString>& arrItemNames,
                                  std::map<CString, SageStoredPriceDto>& mapPrices, CString& strError) = 0;
    virtual BOOL SaveIssuedFile(const SageDeliveryFileDto& file, const CString& strFilePath, CString& strError) = 0;
    virtual BOOL SaveSalePrices(const std::vector<SageDeliveryPriceCheckDto>& arrPrices, CString& strError) = 0;
};
