#include "pch.h"
#include "app/core/ledger/SageLedgerStatusUpdate.h"
#include "app/core/import/SageImportDefine.h"

BOOL SageLedgerStatusUpdate::Apply(ISageLedgerStore& store, SageLedgerUpdateKind nKind,
                                   const std::vector<__int64>& arrIds, CString& strError) {
    if (arrIds.empty())
        return TRUE;
    switch (nKind) {
    case SAGE_LEDGER_UPDATE_RECEIVE:
        return store.UpdateReceived(arrIds, SAGE_ORDER_RECEIVED_YES, strError);
    case SAGE_LEDGER_UPDATE_UNRECEIVE:
        return store.UpdateReceived(arrIds, SAGE_ORDER_RECEIVED_NO, strError);
    case SAGE_LEDGER_UPDATE_CONFIRM:
        return store.UpdateStatus(arrIds, SAGE_ORDER_STATUS_CONFIRMED, strError);
    case SAGE_LEDGER_UPDATE_QUOTE:
        return store.UpdateStatus(arrIds, SAGE_ORDER_STATUS_QUOTE, strError);
    case SAGE_LEDGER_UPDATE_DELETE:
        return store.DeleteRecords(arrIds, strError);
    default:
        return FALSE;
    }
}

BOOL SageLedgerStatusUpdate::NeedsConfirmation(SageLedgerUpdateKind nKind) {
    return (nKind == SAGE_LEDGER_UPDATE_CONFIRM || nKind == SAGE_LEDGER_UPDATE_DELETE) ? TRUE : FALSE;
}
