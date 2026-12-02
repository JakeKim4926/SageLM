#pragma once

#include "app/core/import/SageImportTypes.h"

namespace SageLedgerImportSpec {

int GetOrderItemColumnCount();
const SageImportColumnSpec& GetOrderItemColumn(int nIndex);
int GetPrepaymentColumnCount();
const SageImportColumnSpec& GetPrepaymentColumn(int nIndex);
int FindOrderItemFieldIndex(int nSourceColumn);

}
