#pragma once

#include "app/core/export/SageExportDto.h"
#include "app/core/price/SagePriceDto.h"

namespace SagePriceExport {
    void BuildTable(const std::vector<SagePriceItemDto>& arrItems, const std::vector<int>& arrRows, SageExportTable& table);
}
