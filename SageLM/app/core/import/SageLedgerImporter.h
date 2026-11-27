#pragma once

#include "app/core/import/ISageWorkbookReader.h"
#include "app/core/import/ISageLedgerImportStore.h"

class SagePriceBookBuilder;

class SageLedgerImporter
{
public:
    SageLedgerImporter(ISageWorkbookReader& reader, ISageLedgerImportStore& store);

public:
    BOOL Run(const CString& strPath, SageImportSummary& outSummary, CString& strError);

private:
    BOOL ConvertWorkbook(
        const SageWorkbookContent& content,
        SageLedgerImportData& outData,
        SageImportSummary& outSummary,
        CString& strError) const;
    void ConvertLedgerRows(
        const std::vector<SageImportRow>& arrRows,
        SageLedgerImportData& outData,
        SageImportSummary& outSummary,
        SagePriceBookBuilder& priceBook) const;
    void ConvertPrepaymentRows(
        const std::vector<SageImportRow>& arrRows,
        SageLedgerImportData& outData,
        SageImportSummary& outSummary) const;

private:
    ISageWorkbookReader& m_reader;
    ISageLedgerImportStore& m_store;
};
