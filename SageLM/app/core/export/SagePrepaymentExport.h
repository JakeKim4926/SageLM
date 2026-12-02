#pragma once

#include "app/core/export/SageExportDto.h"
#include "app/core/prepayment/SagePrepaymentDto.h"

namespace SagePrepaymentExport {
    void BuildTable(const std::vector<SagePrepaymentBalanceDto>& arrBalances, const std::vector<int>& arrRows,
                    SageExportTable& table);
}
