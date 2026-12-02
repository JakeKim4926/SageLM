#include "pch.h"
#include "CppUnitTest.h"
#include <set>
#include "app/core/export/SageLedgerExport.h"
#include "app/core/export/SageExportDefine.h"
#include "app/core/import/SageImportDefine.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

const int TEST_SHEET_COLUMN_COUNT = 32;
const __int64 TEST_MISSING_ID = 999;

int ToSheetIndex(int nViewColumn) {
    return nViewColumn - SAGE_LEDGER_VIEW_COL_ORDER_DATE;
}

CString MakeOrderNo(__int64 nId) {
    CString strOrderNo;
    strOrderNo.Format(L"LM-%lld", nId);
    return strOrderNo;
}

void SetText(SageLedgerRecord& record, int nColumn, LPCWSTR pszText) {
    record.arrFields[nColumn].bHasValue = TRUE;
    record.arrFields[nColumn].strText = pszText;
}

void SetNumber(SageLedgerRecord& record, int nColumn, __int64 nNumber) {
    record.arrFields[nColumn].bHasValue = TRUE;
    record.arrFields[nColumn].nNumber = nNumber;
}

class FakeLedgerStore : public ISageLedgerStore
{
public:
    FakeLedgerStore() {
        m_nLoadCalls = 0;
    }

    virtual BOOL QueryIds(const SageLedgerFilter&, const SageLedgerSort&, std::vector<__int64>&, CString&) { return TRUE; }
    virtual BOOL QuerySummary(const SageLedgerFilter&, SageLedgerSummary&, CString&) { return TRUE; }

    virtual BOOL LoadRecords(const std::vector<__int64>& arrIds, std::vector<SageLedgerRecord>& arrRecords, CString&) {
        ++m_nLoadCalls;
        arrRecords.clear();
        for (__int64 nId : arrIds) {
            SageLedgerRecord record;
            record.nId = nId;
            if (m_setMissingIds.count(nId) == 0) {
                record.nStatus = SAGE_ORDER_STATUS_CONFIRMED;
                SetText(record, SAGE_LEDGER_VIEW_COL_ORDER_NO, MakeOrderNo(nId));
            }
            arrRecords.push_back(record);
        }
        return TRUE;
    }

    virtual BOOL LoadCustomerOptions(const CString&, SageLedgerCustomerOptions&, CString&) { return TRUE; }
    virtual BOOL UpdateStatus(const std::vector<__int64>&, int, CString&) { return TRUE; }
    virtual BOOL UpdateReceived(const std::vector<__int64>&, int, CString&) { return TRUE; }
    virtual BOOL LoadEditOptions(SageLedgerEditOptions&, CString&) { return TRUE; }
    virtual BOOL SaveRecord(const SageLedgerRecord&, __int64&, CString&) { return TRUE; }
    virtual BOOL DeleteRecords(const std::vector<__int64>&, CString&) { return TRUE; }

    int m_nLoadCalls;
    std::set<__int64> m_setMissingIds;
};

class FakeTableWriter : public ISageTableWriter
{
public:
    FakeTableWriter() {
        m_bFail = FALSE;
    }

    virtual BOOL WriteTable(const SageExportTable& table, const CString& strOutputPath, CString& strError) {
        if (m_bFail) {
            strError = L"locked";
            return FALSE;
        }
        m_table = table;
        m_strPath = strOutputPath;
        return TRUE;
    }

    BOOL m_bFail;
    SageExportTable m_table;
    CString m_strPath;
};

std::vector<__int64> MakeIds(int nCount) {
    std::vector<__int64> arrIds;
    for (int i = 0; i < nCount; ++i)
        arrIds.push_back(nCount - i);
    return arrIds;
}

}

TEST_CLASS(SageLedgerExportTests) {
public:
    TEST_METHOD(BuildHeaders_R_EX_2_SheetColumnsAToAF) {
        std::vector<CString> arrHeaders;
        SageLedgerExport::BuildHeaders(arrHeaders);
        Assert::AreEqual(static_cast<size_t>(TEST_SHEET_COLUMN_COUNT), arrHeaders.size());
        Assert::AreEqual(L"날짜", arrHeaders.front().GetString());
        Assert::AreEqual(L"메모", arrHeaders.back().GetString());
    }

    TEST_METHOD(BuildRow_R_EX_2_RawTextWinsOverValue) {
        SageLedgerRecord record;
        SetNumber(record, SAGE_LEDGER_VIEW_COL_QUANTITY, 2);
        record.arrFields[SAGE_LEDGER_VIEW_COL_QUANTITY].strRaw = L"2EA";
        record.arrFields[SAGE_LEDGER_VIEW_COL_PURCHASE_INVOICE_DATE].strRaw = L"2022-03-18,25";

        std::vector<SageExportCell> arrCells;
        SageLedgerExport::BuildRow(record, arrCells);
        Assert::AreEqual(static_cast<size_t>(TEST_SHEET_COLUMN_COUNT), arrCells.size());

        const SageExportCell& quantity = arrCells[ToSheetIndex(SAGE_LEDGER_VIEW_COL_QUANTITY)];
        Assert::AreEqual(static_cast<int>(SAGE_EXPORT_CELL_TEXT), static_cast<int>(quantity.nKind));
        Assert::AreEqual(L"2EA", quantity.strText.GetString());
        const SageExportCell& invoiceDate = arrCells[ToSheetIndex(SAGE_LEDGER_VIEW_COL_PURCHASE_INVOICE_DATE)];
        Assert::AreEqual(static_cast<int>(SAGE_EXPORT_CELL_TEXT), static_cast<int>(invoiceDate.nKind));
        Assert::AreEqual(L"2022-03-18,25", invoiceDate.strText.GetString());
    }

    TEST_METHOD(BuildRow_R_EX_2_ValuesKeepTheirKind) {
        SageLedgerRecord record;
        SetText(record, SAGE_LEDGER_VIEW_COL_ORDER_DATE, L"2026-10-07");
        SetText(record, SAGE_LEDGER_VIEW_COL_ITEM_NAME, L"Sample box");
        SetNumber(record, SAGE_LEDGER_VIEW_COL_QUANTITY, 2);
        SetNumber(record, SAGE_LEDGER_VIEW_COL_VAT, 65272730);
        SetText(record, SAGE_LEDGER_VIEW_COL_COLLECTION_DATE, L"2026-10-31");

        std::vector<SageExportCell> arrCells;
        SageLedgerExport::BuildRow(record, arrCells);

        const SageExportCell& orderDate = arrCells[ToSheetIndex(SAGE_LEDGER_VIEW_COL_ORDER_DATE)];
        Assert::AreEqual(static_cast<int>(SAGE_EXPORT_CELL_DATE), static_cast<int>(orderDate.nKind));
        Assert::AreEqual(L"2026-10-07", orderDate.strText.GetString());
        Assert::AreEqual(static_cast<int>(SAGE_EXPORT_CELL_TEXT),
                         static_cast<int>(arrCells[ToSheetIndex(SAGE_LEDGER_VIEW_COL_ITEM_NAME)].nKind));
        Assert::AreEqual(static_cast<int>(SAGE_EXPORT_CELL_TEXT),
                         static_cast<int>(arrCells[ToSheetIndex(SAGE_LEDGER_VIEW_COL_COLLECTION_DATE)].nKind));
        Assert::AreEqual(2.0, arrCells[ToSheetIndex(SAGE_LEDGER_VIEW_COL_QUANTITY)].dNumber);
        const SageExportCell& vat = arrCells[ToSheetIndex(SAGE_LEDGER_VIEW_COL_VAT)];
        Assert::AreEqual(static_cast<int>(SAGE_EXPORT_CELL_NUMBER), static_cast<int>(vat.nKind));
        Assert::AreEqual(652727.3, vat.dNumber, 0.0001);
        Assert::AreEqual(static_cast<int>(SAGE_EXPORT_CELL_EMPTY),
                         static_cast<int>(arrCells[ToSheetIndex(SAGE_LEDGER_VIEW_COL_MEMO)].nKind));
    }

    TEST_METHOD(BuildRow_R_EX_2_ProfitRateIsSupplyOverCostRatio) {
        SageLedgerRecord record;
        SetNumber(record, SAGE_LEDGER_VIEW_COL_SUPPLY, 120 * SAGE_MONEY_UNITS_PER_WON);
        SetNumber(record, SAGE_LEDGER_VIEW_COL_COST_AMOUNT, 100 * SAGE_MONEY_UNITS_PER_WON);

        std::vector<SageExportCell> arrCells;
        SageLedgerExport::BuildRow(record, arrCells);
        const SageExportCell& rate = arrCells[ToSheetIndex(SAGE_LEDGER_VIEW_COL_PROFIT_RATE)];
        Assert::AreEqual(static_cast<int>(SAGE_EXPORT_CELL_PERCENT), static_cast<int>(rate.nKind));
        Assert::AreEqual(0.2, rate.dNumber, 0.0000001);
    }

    TEST_METHOD(BuildRow_R_EX_2_ProfitRateEmptyWhenCostIsZero) {
        SageLedgerRecord record;
        SetNumber(record, SAGE_LEDGER_VIEW_COL_SUPPLY, 120 * SAGE_MONEY_UNITS_PER_WON);
        SetNumber(record, SAGE_LEDGER_VIEW_COL_COST_AMOUNT, 0);

        std::vector<SageExportCell> arrCells;
        SageLedgerExport::BuildRow(record, arrCells);
        Assert::AreEqual(static_cast<int>(SAGE_EXPORT_CELL_EMPTY),
                         static_cast<int>(arrCells[ToSheetIndex(SAGE_LEDGER_VIEW_COL_PROFIT_RATE)].nKind));
    }

    TEST_METHOD(Export_R_EX_1_WritesEveryGivenIdInOrder) {
        FakeLedgerStore store;
        FakeTableWriter writer;
        int nCount = SAGE_LEDGER_EXPORT_LOAD_CHUNK * 2 + 1;
        int nExported = 0;
        CString strError;
        Assert::IsTrue(SageLedgerExport::Export(store, writer, MakeIds(nCount), L"C:\\out.xlsx", nExported, strError) == TRUE);
        Assert::AreEqual(nCount, nExported);
        Assert::AreEqual(3, store.m_nLoadCalls);
        Assert::AreEqual(static_cast<size_t>(nCount), writer.m_table.arrRows.size());
        int nOrderNo = ToSheetIndex(SAGE_LEDGER_VIEW_COL_ORDER_NO);
        Assert::AreEqual(MakeOrderNo(nCount).GetString(), writer.m_table.arrRows.front()[nOrderNo].strText.GetString());
        Assert::AreEqual(MakeOrderNo(1).GetString(), writer.m_table.arrRows.back()[nOrderNo].strText.GetString());
        Assert::AreEqual(L"C:\\out.xlsx", writer.m_strPath.GetString());
    }

    TEST_METHOD(Export_R_EX_1_SkipsRowsDeletedMeanwhile) {
        FakeLedgerStore store;
        store.m_setMissingIds.insert(TEST_MISSING_ID);
        FakeTableWriter writer;
        std::vector<__int64> arrIds = MakeIds(2);
        arrIds.push_back(TEST_MISSING_ID);
        int nExported = 0;
        CString strError;
        Assert::IsTrue(SageLedgerExport::Export(store, writer, arrIds, L"C:\\out.xlsx", nExported, strError) == TRUE);
        Assert::AreEqual(2, nExported);
    }

    TEST_METHOD(Export_WriterFailure_ReturnsError) {
        FakeLedgerStore store;
        FakeTableWriter writer;
        writer.m_bFail = TRUE;
        int nExported = 0;
        CString strError;
        Assert::IsTrue(SageLedgerExport::Export(store, writer, MakeIds(1), L"C:\\out.xlsx", nExported, strError) == FALSE);
        Assert::AreEqual(0, nExported);
        Assert::AreEqual(L"locked", strError.GetString());
    }
};

}
