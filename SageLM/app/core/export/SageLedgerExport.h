#pragma once

#include "app/core/export/ISageTableWriter.h"
#include "app/core/ledger/ISageLedgerStore.h"

namespace SageLedgerExport {
    void BuildHeaders(std::vector<CString>& arrHeaders);
    void BuildRow(const SageLedgerRecord& record, std::vector<SageExportCell>& arrCells);
    BOOL BuildTable(ISageLedgerStore& store, const std::vector<__int64>& arrIds, SageExportTable& table, CString& strError);
    BOOL Export(ISageLedgerStore& store, ISageTableWriter& writer, const std::vector<__int64>& arrIds,
                const CString& strOutputPath, int& nExportedRows, CString& strError);
}
