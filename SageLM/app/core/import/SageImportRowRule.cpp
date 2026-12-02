#include "pch.h"
#include "app/core/import/SageImportRowRule.h"
#include "app/core/import/SageImportDefine.h"
#include "app/core/import/SageCellConverter.h"

namespace {

const int g_ledgerKeyColumns[] = {
    SAGE_LEDGER_COL_ORDER_DATE,
    SAGE_LEDGER_COL_ORDER_NO,
    SAGE_LEDGER_COL_ITEM_NAME
};

const int g_prepaymentKeyColumns[] = {
    SAGE_PREPAYMENT_COL_COMPANY
};

const int g_prepaymentSettlementColumns[] = {
    SAGE_PREPAYMENT_COL_SETTLE_SUPPLY,
    SAGE_PREPAYMENT_COL_SETTLE_VAT,
    SAGE_PREPAYMENT_COL_SETTLE_TOTAL
};

constexpr int SAGE_LEDGER_KEY_COLUMN_COUNT = sizeof(g_ledgerKeyColumns) / sizeof(g_ledgerKeyColumns[0]);
constexpr int SAGE_PREPAYMENT_KEY_COLUMN_COUNT = sizeof(g_prepaymentKeyColumns) / sizeof(g_prepaymentKeyColumns[0]);
constexpr int SAGE_PREPAYMENT_SETTLEMENT_COLUMN_COUNT =
    sizeof(g_prepaymentSettlementColumns) / sizeof(g_prepaymentSettlementColumns[0]);

const SageImportCell* FindCell(const SageImportRow& row, int nColumn) {
    if (nColumn < 0 || nColumn >= static_cast<int>(row.arrCells.size()))
        return NULL;
    return &row.arrCells[nColumn];
}

BOOL IsIdentifyingCell(const SageImportRow& row, int nColumn) {
    const SageImportCell* pCell = FindCell(row, nColumn);
    if (pCell == NULL || SageCellConverter::IsBlankCell(*pCell))
        return FALSE;
    if (pCell->nKind == SAGE_CELL_ERROR)
        return FALSE;
    if (pCell->nKind == SAGE_CELL_NUMBER)
        return SageCellConverter::TrimImportText(pCell->strText) != SAGE_IMPORT_ZERO_TEXT;
    return TRUE;
}

BOOL HasAnyIdentifyingCell(const SageImportRow& row, const int* pColumns, int nColumnCount) {
    for (int i = 0; i < nColumnCount; ++i) {
        if (IsIdentifyingCell(row, pColumns[i]))
            return TRUE;
    }
    return FALSE;
}

BOOL IsFormulaResidueCell(const SageImportCell& cell) {
    if (cell.nKind == SAGE_CELL_ERROR)
        return TRUE;
    return cell.nKind == SAGE_CELL_NUMBER
        && SageCellConverter::TrimImportText(cell.strText) == SAGE_IMPORT_ZERO_TEXT;
}

BOOL HasAnyFilledCell(const SageImportRow& row, const int* pColumns, int nColumnCount) {
    for (int i = 0; i < nColumnCount; ++i) {
        const SageImportCell* pCell = FindCell(row, pColumns[i]);
        if (pCell != NULL && !SageCellConverter::IsBlankCell(*pCell))
            return TRUE;
    }
    return FALSE;
}

}

namespace SageImportRowRule {

BOOL IsLedgerDataRow(const SageImportRow& row) {
    return HasAnyIdentifyingCell(row, g_ledgerKeyColumns, SAGE_LEDGER_KEY_COLUMN_COUNT);
}

BOOL IsPrepaymentDataRow(const SageImportRow& row) {
    return HasAnyIdentifyingCell(row, g_prepaymentKeyColumns, SAGE_PREPAYMENT_KEY_COLUMN_COUNT);
}

int ClassifyPrepaymentRow(const SageImportRow& row) {
    if (HasAnyFilledCell(row, g_prepaymentSettlementColumns, SAGE_PREPAYMENT_SETTLEMENT_COLUMN_COUNT))
        return SAGE_PREPAYMENT_KIND_SETTLEMENT;
    return SAGE_PREPAYMENT_KIND_DEPOSIT;
}

int ClassifySkippedRow(const SageImportRow& row) {
    BOOL bHasFilledCell = FALSE;
    for (size_t i = 0; i < row.arrCells.size(); ++i) {
        if (SageCellConverter::IsBlankCell(row.arrCells[i]))
            continue;
        if (!IsFormulaResidueCell(row.arrCells[i]))
            return SAGE_SKIP_TOTAL_OR_OTHER;
        bHasFilledCell = TRUE;
    }
    return bHasFilledCell ? SAGE_SKIP_FORMULA_RESIDUE : SAGE_SKIP_EMPTY;
}

}
