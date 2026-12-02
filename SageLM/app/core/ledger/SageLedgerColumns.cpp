#include "pch.h"
#include "app/core/ledger/SageLedgerColumns.h"
#include "app/core/ledger/SageLedgerDefine.h"

namespace SageLedgerColumns {

int GetColumnCount() {
    return SAGE_LEDGER_VIEW_COL_COUNT;
}

const SageLedgerColumnSpec& GetColumn(int nColumn) {
    if (nColumn < 0 || nColumn >= SAGE_LEDGER_VIEW_COL_COUNT)
        return SAGE_LEDGER_COLUMNS[SAGE_LEDGER_VIEW_COL_CHECK];
    return SAGE_LEDGER_COLUMNS[nColumn];
}

int GetFrozenCount() {
    return SAGE_LEDGER_FROZEN_COLUMN_COUNT;
}

LPCWSTR GetGroupLabel(int nGroup) {
    if (nGroup < 0 || nGroup >= SAGE_LEDGER_GROUP_COUNT)
        return L"";
    return SAGE_LEDGER_GROUP_LABELS[nGroup];
}

LPCWSTR GetGroupToggleLabel(int nGroup) {
    if (nGroup < 0 || nGroup >= SAGE_LEDGER_GROUP_COUNT)
        return L"";
    return SAGE_LEDGER_GROUP_TOGGLE_LABELS[nGroup];
}

BOOL IsCollapsibleGroup(int nGroup) {
    return (nGroup > SAGE_LEDGER_GROUP_ORDER && nGroup < SAGE_LEDGER_GROUP_COUNT) ? TRUE : FALSE;
}

}
