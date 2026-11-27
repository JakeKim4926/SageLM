#pragma once

#include "app/core/workflow/ISageWorkflowHandler.h"
#include "app/core/import/ISageWorkbookReader.h"
#include "app/core/import/ISageLedgerImportStore.h"

namespace SageWorkflowRegistry {
    ISageWorkflowHandler* FindHandler(int nWorkflowType);
    void ConnectLedgerImport(ISageWorkbookReader* pReader, ISageLedgerImportStore* pStore);
}
