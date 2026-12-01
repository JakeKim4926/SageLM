#pragma once

#include "app/core/price/SagePriceDto.h"
#include <vector>

namespace SagePriceCatalog {
    void BuildSearchNames(const std::vector<SagePriceItemDto>& arrItems, std::vector<CString>& arrSearchNames);
    BOOL MatchesStock(const SagePriceItemDto& item, SagePriceStockFilter nFilter);
    void BuildView(const std::vector<SagePriceItemDto>& arrItems, const std::vector<CString>& arrSearchNames,
                   const SagePriceFilter& filter, const SagePriceSort& sort, std::vector<int>& arrRows);
    int  FindRowById(const std::vector<SagePriceItemDto>& arrItems, const std::vector<int>& arrRows, __int64 nId);
}
