#include "pch.h"
#include "app/core/workflow/SageWorkflowRegistry.h"
#include "app/core/workflow/handlers/SageSampleWorkflowHandler.h"
#include "app/core/workflow/handlers/SageLedgerImportWorkflowHandler.h"

namespace {

SageSampleWorkflowHandler g_handlerSample;
SageLedgerImportWorkflowHandler g_handlerLedgerImport;

ISageWorkflowHandler* const g_handlers[] = {
	&g_handlerSample,
	&g_handlerLedgerImport
};

constexpr int SAGE_WORKFLOW_HANDLER_COUNT = sizeof(g_handlers) / sizeof(g_handlers[0]);

}

namespace SageWorkflowRegistry {

ISageWorkflowHandler* FindHandler(int nWorkflowType) {
	for (int i = 0; i < SAGE_WORKFLOW_HANDLER_COUNT; ++i) {
		if (g_handlers[i]->GetWorkflowType() == nWorkflowType)
			return g_handlers[i];
	}
	return NULL;
}

void ConnectLedgerImport(ISageWorkbookReader* pReader, ISageLedgerImportStore* pStore) {
	g_handlerLedgerImport.Connect(pReader, pStore);
}

}
