#include "pch.h"
#include "app/core/export/SageLedgerExport.h"
#include "app/core/export/SageExportDefine.h"
#include "app/core/export/SageExportCells.h"
#include "app/core/ledger/SageLedgerColumns.h"
#include "app/core/import/SageImportDefine.h"

namespace {

const int g_arrDateColumns[] = {
    SAGE_LEDGER_VIEW_COL_ORDER_DATE,
    SAGE_LEDGER_VIEW_COL_PURCHASE_INVOICE_DATE,
    SAGE_LEDGER_VIEW_COL_PURCHASE_ORDER_DATE
};

BOOL IsSheetColumn(int nColumn) {
    LPCWSTR pszLetter = SageLedgerColumns::GetColumn(nColumn).pszLetter;
    return (pszLetter != NULL && pszLetter[0] != L'\0') ? TRUE : FALSE;
}

BOOL IsDateColumn(int nColumn) {
    for (int nDateColumn : g_arrDateColumns) {
        if (nDateColumn == nColumn)
            return TRUE;
    }
    return FALSE;
}

BOOL IsStoredRecord(const SageLedgerRecord& record) {
    return (record.nStatus == SAGE_ORDER_STATUS_QUOTE || record.nStatus == SAGE_ORDER_STATUS_CONFIRMED) ? TRUE : FALSE;
}

SageExportCell MakeProfitRateCell(const SageLedgerRecord& record) {
    const SageFieldValue& supply = record.arrFields[SAGE_LEDGER_VIEW_COL_SUPPLY];
    const SageFieldValue& cost = record.arrFields[SAGE_LEDGER_VIEW_COL_COST_AMOUNT];
    SageExportCell cell;
    if (!supply.bHasValue || !cost.bHasValue || cost.nNumber == 0)
        return cell;
    cell.nKind = SAGE_EXPORT_CELL_PERCENT;
    cell.dNumber = static_cast<double>(supply.nNumber - cost.nNumber) / static_cast<double>(cost.nNumber);
    return cell;
}

SageExportCell BuildCell(const SageLedgerRecord& record, int nColumn) {
    const SageLedgerColumnSpec& column = SageLedgerColumns::GetColumn(nColumn);
    if (column.nKind == SAGE_LEDGER_FIELD_PERCENT)
        return MakeProfitRateCell(record);

    const SageFieldValue& field = record.arrFields[nColumn];
    if (!field.strRaw.IsEmpty())
        return SageExportCells::MakeText(field.strRaw);
    if (!field.bHasValue)
        return SageExportCell();

    switch (column.nKind) {
    case SAGE_LEDGER_FIELD_MONEY:
        return SageExportCells::MakeMoney(field.nNumber);
    case SAGE_LEDGER_FIELD_INTEGER:
    case SAGE_LEDGER_FIELD_PLAIN_INTEGER:
        return SageExportCells::MakeNumber(static_cast<double>(field.nNumber));
    default:
        break;
    }

    return IsDateColumn(nColumn) ? SageExportCells::MakeDate(field.strText) : SageExportCells::MakeText(field.strText);
}

}

namespace SageLedgerExport {

void BuildHeaders(std::vector<CString>& arrHeaders) {
    arrHeaders.clear();
    for (int nColumn = 0; nColumn < SageLedgerColumns::GetColumnCount(); ++nColumn) {
        if (IsSheetColumn(nColumn))
            arrHeaders.push_back(SageLedgerColumns::GetColumn(nColumn).pszLabel);
    }
}

void BuildRow(const SageLedgerRecord& record, std::vector<SageExportCell>& arrCells) {
    arrCells.clear();
    for (int nColumn = 0; nColumn < SageLedgerColumns::GetColumnCount(); ++nColumn) {
        if (IsSheetColumn(nColumn))
            arrCells.push_back(BuildCell(record, nColumn));
    }
}

BOOL BuildTable(ISageLedgerStore& store, const std::vector<__int64>& arrIds, SageExportTable& table, CString& strError) {
    table = SageExportTable();
    table.strSheetName = SAGE_UI_LEDGER_EXPORT_SHEET_NAME;
    BuildHeaders(table.arrHeaders);
    table.arrRows.reserve(arrIds.size());

    for (size_t nBegin = 0; nBegin < arrIds.size(); nBegin += SAGE_LEDGER_EXPORT_LOAD_CHUNK) {
        size_t nEnd = nBegin + SAGE_LEDGER_EXPORT_LOAD_CHUNK;
        if (nEnd > arrIds.size())
            nEnd = arrIds.size();
        std::vector<__int64> arrChunkIds(arrIds.begin() + nBegin, arrIds.begin() + nEnd);
        std::vector<SageLedgerRecord> arrRecords;
        if (!store.LoadRecords(arrChunkIds, arrRecords, strError))
            return FALSE;
        for (const SageLedgerRecord& record : arrRecords) {
            if (!IsStoredRecord(record))
                continue;
            table.arrRows.push_back(std::vector<SageExportCell>());
            BuildRow(record, table.arrRows.back());
        }
    }
    return TRUE;
}

BOOL Export(ISageLedgerStore& store, ISageTableWriter& writer, const std::vector<__int64>& arrIds,
            const CString& strOutputPath, int& nExportedRows, CString& strError) {
    nExportedRows = 0;
    SageExportTable table;
    if (!BuildTable(store, arrIds, table, strError))
        return FALSE;
    if (!writer.WriteTable(table, strOutputPath, strError))
        return FALSE;
    nExportedRows = static_cast<int>(table.arrRows.size());
    return TRUE;
}

}
