#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/import/SageLedgerImporter.h"
#include "app/core/import/SageImportDefine.h"
#include "app/core/import/SageLedgerImportSpec.h"
#include "SageImportTestRows.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

class SageFakeWorkbookReader : public ISageWorkbookReader
{
public:
    SageFakeWorkbookReader()
        : m_bFail(FALSE) {
    }

    virtual BOOL ReadWorkbook(
        const CString& strPath,
        const std::vector<SageSheetReadRequest>& arrRequests,
        SageWorkbookContent& outContent,
        CString& strError) {
        UNREFERENCED_PARAMETER(strPath);
        m_arrRequests = arrRequests;
        if (m_bFail) {
            strError = L"read failed";
            return FALSE;
        }
        outContent = m_content;
        return TRUE;
    }

    BOOL m_bFail;
    SageWorkbookContent m_content;
    std::vector<SageSheetReadRequest> m_arrRequests;
};

class SageFakeLedgerImportStore : public ISageLedgerImportStore
{
public:
    SageFakeLedgerImportStore()
        : m_nReplaceCount(0) {
    }

    virtual BOOL HasLedgerData(BOOL& bHasData, CString& strError) {
        UNREFERENCED_PARAMETER(strError);
        bHasData = m_nReplaceCount > 0;
        return TRUE;
    }

    virtual BOOL ReplaceLedgerData(const SageLedgerImportData& data, CString& strError) {
        UNREFERENCED_PARAMETER(strError);
        ++m_nReplaceCount;
        m_data = data;
        return TRUE;
    }

    int m_nReplaceCount;
    SageLedgerImportData m_data;
};

SageImportRow MakeOrderRow(int nSourceRow, LPCWSTR pszItem, LPCWSTR pszPrice, LPCWSTR pszInvoiceYear) {
    return MakeImportRow(nSourceRow, SAGE_IMPORT_LEDGER_COLUMN_COUNT, {
        { SAGE_LEDGER_COL_ORDER_DATE, SAGE_CELL_NUMBER, L"44566" },
        { SAGE_LEDGER_COL_ITEM_NAME, SAGE_CELL_TEXT, pszItem },
        { SAGE_LEDGER_COL_QUANTITY, SAGE_CELL_NUMBER, L"1" },
        { SAGE_LEDGER_COL_UNIT_PRICE, SAGE_CELL_NUMBER, pszPrice },
        { SAGE_LEDGER_COL_VAT, SAGE_CELL_NUMBER, L"5154.5" },
        { SAGE_LEDGER_COL_INVOICE_YEAR, SAGE_CELL_TEXT, pszInvoiceYear }
    });
}

void FillSampleWorkbook(SageWorkbookContent& content) {
    content.arrSheetRows.resize(SAGE_IMPORT_SHEET_COUNT);
    std::vector<SageImportRow>& arrLedger = content.arrSheetRows[SAGE_IMPORT_SHEET_LEDGER];
    arrLedger.push_back(MakeOrderRow(2, L"Sample box", L"40000", L"22"));
    arrLedger.push_back(MakeOrderRow(3, L"Sample box ", L"45000", L"처리"));
    arrLedger.push_back(MakeOrderRow(4, L"선수금", L"2680000", L"22"));
    arrLedger.push_back(MakeImportRow(5, SAGE_IMPORT_LEDGER_COLUMN_COUNT, {}));
    arrLedger.push_back(MakeImportRow(6, SAGE_IMPORT_LEDGER_COLUMN_COUNT, {
        { SAGE_LEDGER_COL_TOTAL, SAGE_CELL_NUMBER, L"0" },
        { SAGE_LEDGER_COL_PROFIT_RATE, SAGE_CELL_ERROR, L"#DIV/0!" }
    }));

    std::vector<SageImportRow>& arrPrepayment = content.arrSheetRows[SAGE_IMPORT_SHEET_PREPAYMENT];
    arrPrepayment.push_back(MakeImportRow(3, SAGE_IMPORT_PREPAYMENT_COLUMN_COUNT, {
        { SAGE_PREPAYMENT_COL_COMPANY, SAGE_CELL_TEXT, L"고대구로" },
        { SAGE_PREPAYMENT_COL_DEPOSIT_TOTAL, SAGE_CELL_NUMBER, L"6600000" }
    }));
    arrPrepayment.push_back(MakeImportRow(4, SAGE_IMPORT_PREPAYMENT_COLUMN_COUNT, {
        { SAGE_PREPAYMENT_COL_COMPANY, SAGE_CELL_TEXT, L"고대구로" },
        { SAGE_PREPAYMENT_COL_SETTLE_TOTAL, SAGE_CELL_NUMBER, L"11000" },
        { SAGE_PREPAYMENT_COL_DEPOSIT_YEAR, SAGE_CELL_TEXT, L"`" }
    }));
    arrPrepayment.push_back(MakeImportRow(5, SAGE_IMPORT_PREPAYMENT_COLUMN_COUNT, {
        { SAGE_PREPAYMENT_COL_BALANCE, SAGE_CELL_NUMBER, L"500" }
    }));

    SageImportComment comment;
    comment.nSheetIndex = SAGE_IMPORT_SHEET_LEDGER;
    comment.nRow = 2;
    comment.nColumn = 5;
    comment.strText = L"user:\n1-7층 주문";
    content.arrComments.push_back(comment);
}

}

TEST_CLASS(SageLedgerImporterTests) {
public:
    TEST_METHOD(Run_R_IM_5_SummaryCountsEachSheet) {
        SageFakeWorkbookReader reader;
        SageFakeLedgerImportStore store;
        FillSampleWorkbook(reader.m_content);

        SageLedgerImporter importer(reader, store);
        SageImportSummary summary;
        CString strError;
        Assert::IsTrue(importer.Run(L"ledger.xlsx", summary, strError) == TRUE);

        Assert::AreEqual(5, summary.ledger.nRead);
        Assert::AreEqual(3, summary.ledger.nInserted);
        Assert::AreEqual(2, summary.ledger.nSkipped);
        Assert::AreEqual(1, summary.ledger.nSkippedEmpty);
        Assert::AreEqual(1, summary.ledger.nSkippedResidue);
        Assert::AreEqual(0, summary.ledger.nSkippedOther);
        Assert::AreEqual(1, summary.ledger.nPreservedCells);
        Assert::AreEqual(3, summary.prepayment.nRead);
        Assert::AreEqual(2, summary.prepayment.nInserted);
        Assert::AreEqual(1, summary.prepayment.nSkipped);
        Assert::AreEqual(1, summary.prepayment.nSkippedOther);
        Assert::AreEqual(1, summary.prepayment.nPreservedCells);
        Assert::AreEqual(2, summary.nUniqueItems);
        Assert::AreEqual(1, summary.nPriceItems);
        Assert::AreEqual(1, summary.nCellMemos);
    }

    TEST_METHOD(Run_R_IM_1_ReadsLedgerAndPrepaymentSheets) {
        SageFakeWorkbookReader reader;
        SageFakeLedgerImportStore store;
        FillSampleWorkbook(reader.m_content);

        SageLedgerImporter importer(reader, store);
        SageImportSummary summary;
        CString strError;
        importer.Run(L"ledger.xlsx", summary, strError);

        Assert::AreEqual(static_cast<size_t>(SAGE_IMPORT_SHEET_COUNT), reader.m_arrRequests.size());
        Assert::AreEqual(SAGE_IMPORT_LEDGER_SHEET_NAME, (LPCWSTR)reader.m_arrRequests[SAGE_IMPORT_SHEET_LEDGER].strSheetName);
        Assert::AreEqual(SAGE_IMPORT_PREPAYMENT_SHEET_NAME, (LPCWSTR)reader.m_arrRequests[SAGE_IMPORT_SHEET_PREPAYMENT].strSheetName);
    }

    TEST_METHOD(Run_ImportedOrders_AreConfirmedAndReceived) {
        SageFakeWorkbookReader reader;
        SageFakeLedgerImportStore store;
        FillSampleWorkbook(reader.m_content);

        SageLedgerImporter importer(reader, store);
        SageImportSummary summary;
        CString strError;
        importer.Run(L"ledger.xlsx", summary, strError);

        const SageImportRecord& order = store.m_data.arrOrderItems[0];
        Assert::AreEqual(2, order.nSourceRow);
        Assert::AreEqual(SAGE_ORDER_STATUS_CONFIRMED, order.nKind);
        Assert::AreEqual(SAGE_ORDER_RECEIVED_YES, order.nReceived);
        int nVatField = SageLedgerImportSpec::FindOrderItemFieldIndex(SAGE_LEDGER_COL_VAT);
        Assert::AreEqual(515450LL, order.arrFields[nVatField].nNumber);
    }

    TEST_METHOD(Run_R_IM_4_PriceBookUsesHighestPriceAcrossRows) {
        SageFakeWorkbookReader reader;
        SageFakeLedgerImportStore store;
        FillSampleWorkbook(reader.m_content);

        SageLedgerImporter importer(reader, store);
        SageImportSummary summary;
        CString strError;
        importer.Run(L"ledger.xlsx", summary, strError);

        Assert::AreEqual(static_cast<size_t>(1), store.m_data.arrPriceItems.size());
        Assert::AreEqual(L"Sample box", (LPCWSTR)store.m_data.arrPriceItems[0].strItemName);
        Assert::AreEqual(4500000LL, store.m_data.arrPriceItems[0].nSalePrice);
    }

    TEST_METHOD(Run_PrepaymentRows_AreClassifiedByKind) {
        SageFakeWorkbookReader reader;
        SageFakeLedgerImportStore store;
        FillSampleWorkbook(reader.m_content);

        SageLedgerImporter importer(reader, store);
        SageImportSummary summary;
        CString strError;
        importer.Run(L"ledger.xlsx", summary, strError);

        Assert::AreEqual(SAGE_PREPAYMENT_KIND_DEPOSIT, store.m_data.arrPrepayments[0].nKind);
        Assert::AreEqual(SAGE_PREPAYMENT_KIND_SETTLEMENT, store.m_data.arrPrepayments[1].nKind);
    }

    TEST_METHOD(Run_ReadFailure_DoesNotTouchStore) {
        SageFakeWorkbookReader reader;
        SageFakeLedgerImportStore store;
        reader.m_bFail = TRUE;

        SageLedgerImporter importer(reader, store);
        SageImportSummary summary;
        CString strError;
        Assert::IsFalse(importer.Run(L"ledger.xlsx", summary, strError) == TRUE);
        Assert::AreEqual(0, store.m_nReplaceCount);
        Assert::AreEqual(L"read failed", (LPCWSTR)strError);
    }
};

}
