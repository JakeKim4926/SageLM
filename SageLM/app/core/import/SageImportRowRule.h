#pragma once

#include "app/core/import/SageImportTypes.h"

namespace SageImportRowRule {

BOOL IsLedgerDataRow(const SageImportRow& row);
BOOL IsPrepaymentDataRow(const SageImportRow& row);
int ClassifyPrepaymentRow(const SageImportRow& row);
int ClassifySkippedRow(const SageImportRow& row);

}
