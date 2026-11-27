#include "pch.h"
#include "app/core/import/SageLedgerImporter.h"
#include "app/core/import/SageImportDefine.h"
#include "app/core/import/SageCellConverter.h"
#include "app/core/import/SageImportRowRule.h"
#include "app/core/import/SageLedgerImportSpec.h"
#include "app/core/import/SagePriceBookBuilder.h"
#include <chrono>

namespace {

typedef const SageImportColumnSpec& (*SageColumnSpecGetter)(int nIndex);

const SageImportCell& GetCellOrBlank(const SageImportRow& row, int nColumn) {
    static const SageImportCell blankCell;
    if (nColumn < 0 || nColumn >= static_cast<int>(row.arrCells.size()))
        return blankCell;
    return row.arrCells[nColumn];
}

int ConvertRecord(
    const SageImportRow& row,
    int nColumnCount,
    SageColumnSpecGetter pfnGetColumn,
    SageImportRecord& outRecord) {
    int nPreservedCells = 0;
    outRecord.nSourceRow = row.nSourceRow;
    outRecord.arrFields.resize(nColumnCount);
    for (int i = 0; i < nColumnCount; ++i) {
        const SageImportColumnSpec& spec = pfnGetColumn(i);
        SageCellConverter::ConvertCell(GetCellOrBlank(row, spec.nSourceColumn), spec.nType, outRecord.arrFields[i]);
        if (!outRecord.arrFields[i].strRaw.IsEmpty())
            ++nPreservedCells;
    }
    return nPreservedCells;
}

void CountSkippedRow(const SageImportRow& row, SageSheetImportCount& count) {
    ++count.nSkipped;
    switch (SageImportRowRule::ClassifySkippedRow(row)) {
    case SAGE_SKIP_EMPTY:
        ++count.nSkippedEmpty;
        break;
    case SAGE_SKIP_FORMULA_RESIDUE:
        ++count.nSkippedResidue;
        break;
    default:
        ++count.nSkippedOther;
        break;
    }
}

__int64 GetElapsedMilliseconds(const std::chrono::steady_clock::time_point& start) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
}

void BuildSheetRequests(std::vector<SageSheetReadRequest>& outRequests) {
    outRequests.clear();
    outRequests.resize(SAGE_IMPORT_SHEET_COUNT);
    outRequests[SAGE_IMPORT_SHEET_LEDGER].strSheetName = SAGE_IMPORT_LEDGER_SHEET_NAME;
    outRequests[SAGE_IMPORT_SHEET_LEDGER].nFirstRow = SAGE_IMPORT_LEDGER_FIRST_ROW;
    outRequests[SAGE_IMPORT_SHEET_LEDGER].nColumnCount = SAGE_IMPORT_LEDGER_COLUMN_COUNT;
    outRequests[SAGE_IMPORT_SHEET_PREPAYMENT].strSheetName = SAGE_IMPORT_PREPAYMENT_SHEET_NAME;
    outRequests[SAGE_IMPORT_SHEET_PREPAYMENT].nFirstRow = SAGE_IMPORT_PREPAYMENT_FIRST_ROW;
    outRequests[SAGE_IMPORT_SHEET_PREPAYMENT].nColumnCount = SAGE_IMPORT_PREPAYMENT_COLUMN_COUNT;
}

}

SageLedgerImporter::SageLedgerImporter(ISageWorkbookReader& reader, ISageLedgerImportStore& store)
    : m_reader(reader)
    , m_store(store) {
}

BOOL SageLedgerImporter::Run(const CString& strPath, SageImportSummary& outSummary, CString& strError) {
    outSummary = SageImportSummary();

    std::chrono::steady_clock::time_point readStart = std::chrono::steady_clock::now();
    std::vector<SageSheetReadRequest> arrRequests;
    BuildSheetRequests(arrRequests);
    SageWorkbookContent content;
    if (!m_reader.ReadWorkbook(strPath, arrRequests, content, strError))
        return FALSE;

    SageLedgerImportData data;
    if (!ConvertWorkbook(content, data, outSummary, strError))
        return FALSE;
    outSummary.nReadMilliseconds = GetElapsedMilliseconds(readStart);

    std::chrono::steady_clock::time_point writeStart = std::chrono::steady_clock::now();
    if (!m_store.ReplaceLedgerData(data, strError))
        return FALSE;
    outSummary.nWriteMilliseconds = GetElapsedMilliseconds(writeStart);
    return TRUE;
}

BOOL SageLedgerImporter::ConvertWorkbook(
    const SageWorkbookContent& content,
    SageLedgerImportData& outData,
    SageImportSummary& outSummary,
    CString& strError) const {
    if (static_cast<int>(content.arrSheetRows.size()) != SAGE_IMPORT_SHEET_COUNT) {
        strError = SAGE_UI_LEDGER_IMPORT_SHEET_MISSING;
        return FALSE;
    }

    SagePriceBookBuilder priceBook;
    ConvertLedgerRows(content.arrSheetRows[SAGE_IMPORT_SHEET_LEDGER], outData, outSummary, priceBook);
    ConvertPrepaymentRows(content.arrSheetRows[SAGE_IMPORT_SHEET_PREPAYMENT], outData, outSummary);

    outData.arrPriceItems = priceBook.GetPriceItems();
    outData.arrComments = content.arrComments;
    outSummary.nUniqueItems = priceBook.GetUniqueItemCount();
    outSummary.nPriceItems = static_cast<int>(outData.arrPriceItems.size());
    outSummary.nCellMemos = static_cast<int>(outData.arrComments.size());
    return TRUE;
}

void SageLedgerImporter::ConvertLedgerRows(
    const std::vector<SageImportRow>& arrRows,
    SageLedgerImportData& outData,
    SageImportSummary& outSummary,
    SagePriceBookBuilder& priceBook) const {
    int nItemField = SageLedgerImportSpec::FindOrderItemFieldIndex(SAGE_LEDGER_COL_ITEM_NAME);
    int nPriceField = SageLedgerImportSpec::FindOrderItemFieldIndex(SAGE_LEDGER_COL_UNIT_PRICE);
    int nCostField = SageLedgerImportSpec::FindOrderItemFieldIndex(SAGE_LEDGER_COL_UNIT_COST);

    outSummary.ledger.nRead = static_cast<int>(arrRows.size());
    for (size_t i = 0; i < arrRows.size(); ++i) {
        if (!SageImportRowRule::IsLedgerDataRow(arrRows[i])) {
            CountSkippedRow(arrRows[i], outSummary.ledger);
            continue;
        }

        SageImportRecord record;
        outSummary.ledger.nPreservedCells += ConvertRecord(
            arrRows[i],
            SageLedgerImportSpec::GetOrderItemColumnCount(),
            SageLedgerImportSpec::GetOrderItemColumn,
            record);
        record.nKind = SAGE_ORDER_STATUS_CONFIRMED;
        record.nReceived = SAGE_ORDER_RECEIVED_YES;
        priceBook.AddItem(
            record.arrFields[nItemField].strText,
            record.arrFields[nPriceField],
            record.arrFields[nCostField]);
        outData.arrOrderItems.push_back(record);
    }
    outSummary.ledger.nInserted = static_cast<int>(outData.arrOrderItems.size());
}

void SageLedgerImporter::ConvertPrepaymentRows(
    const std::vector<SageImportRow>& arrRows,
    SageLedgerImportData& outData,
    SageImportSummary& outSummary) const {
    outSummary.prepayment.nRead = static_cast<int>(arrRows.size());
    for (size_t i = 0; i < arrRows.size(); ++i) {
        if (!SageImportRowRule::IsPrepaymentDataRow(arrRows[i])) {
            CountSkippedRow(arrRows[i], outSummary.prepayment);
            continue;
        }

        SageImportRecord record;
        outSummary.prepayment.nPreservedCells += ConvertRecord(
            arrRows[i],
            SageLedgerImportSpec::GetPrepaymentColumnCount(),
            SageLedgerImportSpec::GetPrepaymentColumn,
            record);
        record.nKind = SageImportRowRule::ClassifyPrepaymentRow(arrRows[i]);
        outData.arrPrepayments.push_back(record);
    }
    outSummary.prepayment.nInserted = static_cast<int>(outData.arrPrepayments.size());
}
