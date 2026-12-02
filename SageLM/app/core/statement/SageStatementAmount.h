#pragma once

#include "app/core/statement/SageStatementDto.h"

SageMoney CalcLineSupply(const SageStatementItemDto& item);
SageMoney CalcItemsSupply(const std::vector<SageStatementItemDto>& arrItems);
SageMoney CalcStatementTax(SageMoney nSupply);
SageMoney CalcStatementTotal(SageMoney nSupply);
SageMoney CalcSheetSupply(const SageStatementSheetDto& sheet);
SageMoney CalcSheetTotal(const SageStatementSheetDto& sheet);
