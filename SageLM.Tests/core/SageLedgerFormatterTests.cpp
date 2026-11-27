#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "app/core/ledger/SageLedgerColumns.h"
#include "app/core/import/SageImportDefine.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

void SetNumber(SageLedgerRecord& record, int nColumn, __int64 nNumber) {
    record.arrFields[nColumn].bHasValue = TRUE;
    record.arrFields[nColumn].nNumber = nNumber;
}

}

TEST_CLASS(SageLedgerFormatterTests) {
public:
    TEST_METHOD(FormatMoney_WholeWonHasNoDecimal) {
        Assert::AreEqual(L"2,951,300", (LPCWSTR)SageLedgerFormatter::FormatMoney(WonToMoney(2951300)));
    }

    TEST_METHOD(FormatMoney_R_CA_2_KeepsFractionWithoutTrailingZero) {
        Assert::AreEqual(L"5,154.5", (LPCWSTR)SageLedgerFormatter::FormatMoney(515450));
        Assert::AreEqual(L"0.05", (LPCWSTR)SageLedgerFormatter::FormatMoney(5));
    }

    TEST_METHOD(FormatMoney_Negative) {
        Assert::AreEqual(L"-6,660,200", (LPCWSTR)SageLedgerFormatter::FormatMoney(WonToMoney(-6660200)));
    }

    TEST_METHOD(ProfitRate_R_CA_4_MatchesExcel) {
        SageLedgerRecord record;
        SetNumber(record, SAGE_LEDGER_VIEW_COL_SUPPLY, WonToMoney(40000));
        SetNumber(record, SAGE_LEDGER_VIEW_COL_COST_AMOUNT, WonToMoney(32300));
        Assert::AreEqual(L"23.8%", (LPCWSTR)SageLedgerFormatter::FormatField(record, SAGE_LEDGER_VIEW_COL_PROFIT_RATE));
    }

    TEST_METHOD(ProfitRate_NegativeAndMissingCost) {
        SageLedgerRecord record;
        SetNumber(record, SAGE_LEDGER_VIEW_COL_SUPPLY, WonToMoney(90));
        SetNumber(record, SAGE_LEDGER_VIEW_COL_COST_AMOUNT, WonToMoney(100));
        Assert::AreEqual(L"-10.0%", (LPCWSTR)SageLedgerFormatter::FormatField(record, SAGE_LEDGER_VIEW_COL_PROFIT_RATE));

        SageLedgerRecord noCost;
        SetNumber(noCost, SAGE_LEDGER_VIEW_COL_SUPPLY, WonToMoney(90));
        Assert::AreEqual(L"", (LPCWSTR)SageLedgerFormatter::FormatField(noCost, SAGE_LEDGER_VIEW_COL_PROFIT_RATE));
    }

    TEST_METHOD(FormatField_R_IM_3_ShowsRawWhenValueMissing) {
        SageLedgerRecord record;
        record.arrFields[SAGE_LEDGER_VIEW_COL_INVOICE_YEAR].strRaw = L"처리";
        Assert::AreEqual(L"처리", (LPCWSTR)SageLedgerFormatter::FormatField(record, SAGE_LEDGER_VIEW_COL_INVOICE_YEAR));
    }

    TEST_METHOD(FormatField_YearHasNoSeparatorButQuantityDoes) {
        SageLedgerRecord record;
        SetNumber(record, SAGE_LEDGER_VIEW_COL_PREPAID_YEAR, 2026);
        SetNumber(record, SAGE_LEDGER_VIEW_COL_QUANTITY, 1200);
        Assert::AreEqual(L"2026", (LPCWSTR)SageLedgerFormatter::FormatField(record, SAGE_LEDGER_VIEW_COL_PREPAID_YEAR));
        Assert::AreEqual(L"1,200", (LPCWSTR)SageLedgerFormatter::FormatField(record, SAGE_LEDGER_VIEW_COL_QUANTITY));
    }

    TEST_METHOD(Columns_R_LV_1_MatchExcelOrder) {
        Assert::AreEqual(35, SageLedgerColumns::GetColumnCount());
        Assert::AreEqual(L"A", SageLedgerColumns::GetColumn(SAGE_LEDGER_VIEW_COL_ORDER_DATE).pszLetter);
        Assert::AreEqual(L"E", SageLedgerColumns::GetColumn(SAGE_LEDGER_VIEW_COL_ITEM_NAME).pszLetter);
        Assert::AreEqual(L"AF", SageLedgerColumns::GetColumn(SAGE_LEDGER_VIEW_COL_MEMO).pszLetter);
        Assert::AreEqual(SAGE_LEDGER_VIEW_COL_ITEM_NAME + 1, SageLedgerColumns::GetFrozenCount());
    }

    TEST_METHOD(StatusText_QuoteAndConfirmed) {
        Assert::AreEqual(L"견적", SageLedgerFormatter::GetStatusText(SAGE_ORDER_STATUS_QUOTE));
        Assert::AreEqual(L"확정", SageLedgerFormatter::GetStatusText(SAGE_ORDER_STATUS_CONFIRMED));
    }
};

}
