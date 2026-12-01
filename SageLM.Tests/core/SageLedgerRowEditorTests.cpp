#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/ledger/SageLedgerRowEditor.h"
#include "app/core/import/SageImportDefine.h"
#include "app/core/ledger/SageLedgerDefine.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

std::vector<CString> MakeInputs() {
    return std::vector<CString>(SAGE_LEDGER_VIEW_COL_COUNT);
}

}

TEST_CLASS(SageLedgerRowEditorTests) {
public:
    TEST_METHOD(ParseInput_R_LV_5_QuantityMustBeNumber) {
        SageFieldValue value;
        Assert::IsFalse(SageLedgerRowEditor::ParseInput(SAGE_LEDGER_VIEW_COL_QUANTITY, L"2박스", value) == TRUE);
        Assert::IsTrue(SageLedgerRowEditor::ParseInput(SAGE_LEDGER_VIEW_COL_QUANTITY, L" 1,200 ", value) == TRUE);
        Assert::IsTrue(value.bHasValue == TRUE);
        Assert::AreEqual(1200LL, value.nNumber);
    }

    TEST_METHOD(ParseInput_R_LV_5_MoneyAcceptsSeparatorsAndCents) {
        SageFieldValue value;
        Assert::IsTrue(SageLedgerRowEditor::ParseInput(SAGE_LEDGER_VIEW_COL_UNIT_PRICE, L"186,000", value) == TRUE);
        Assert::AreEqual(WonToMoney(186000), value.nNumber);
        Assert::IsTrue(SageLedgerRowEditor::ParseInput(SAGE_LEDGER_VIEW_COL_UNIT_COST, L"5154.5", value) == TRUE);
        Assert::AreEqual(515450LL, value.nNumber);
        Assert::IsFalse(SageLedgerRowEditor::ParseInput(SAGE_LEDGER_VIEW_COL_UNIT_COST, L"1.234", value) == TRUE);
    }

    TEST_METHOD(ParseInput_R_IM_3_KeepsRawWhereImportDid) {
        SageFieldValue value;
        Assert::IsTrue(SageLedgerRowEditor::ParseInput(SAGE_LEDGER_VIEW_COL_INVOICE_YEAR, L"처리", value) == TRUE);
        Assert::IsFalse(value.bHasValue == TRUE);
        Assert::AreEqual(L"처리", static_cast<LPCWSTR>(value.strRaw));
        Assert::IsTrue(SageLedgerRowEditor::ParseInput(SAGE_LEDGER_VIEW_COL_PURCHASE_INVOICE_DATE, L"4/22,5/6", value) == TRUE);
        Assert::AreEqual(L"4/22,5/6", static_cast<LPCWSTR>(value.strRaw));
        Assert::IsTrue(SageLedgerRowEditor::ParseInput(SAGE_LEDGER_VIEW_COL_INVOICE_YEAR, L"2026", value) == TRUE);
        Assert::AreEqual(2026LL, value.nNumber);
        Assert::IsTrue(value.strRaw.IsEmpty() == TRUE);
    }

    TEST_METHOD(ParseInput_OrderDateMustBeIsoDate) {
        SageFieldValue value;
        Assert::IsTrue(SageLedgerRowEditor::ParseInput(SAGE_LEDGER_VIEW_COL_ORDER_DATE, L"2026-09-04", value) == TRUE);
        Assert::AreEqual(L"2026-09-04", static_cast<LPCWSTR>(value.strText));
        Assert::IsFalse(SageLedgerRowEditor::ParseInput(SAGE_LEDGER_VIEW_COL_ORDER_DATE, L"9/4", value) == TRUE);
    }

    TEST_METHOD(ParseInput_BlankClearsField) {
        SageFieldValue value;
        Assert::IsTrue(SageLedgerRowEditor::ParseInput(SAGE_LEDGER_VIEW_COL_QUANTITY, L"  ", value) == TRUE);
        Assert::IsFalse(value.bHasValue == TRUE);
        Assert::IsTrue(value.strRaw.IsEmpty() == TRUE);
    }

    TEST_METHOD(ApplyInputs_R_LV_6_CalculatesSaleAndCostAmounts) {
        std::vector<CString> arrInputs = MakeInputs();
        arrInputs[SAGE_LEDGER_VIEW_COL_QUANTITY] = L"3";
        arrInputs[SAGE_LEDGER_VIEW_COL_UNIT_PRICE] = L"17,181.5";
        arrInputs[SAGE_LEDGER_VIEW_COL_PURCHASE_QUANTITY] = L"3";
        arrInputs[SAGE_LEDGER_VIEW_COL_UNIT_COST] = L"12,000";
        SageLedgerRecord record;
        CString strError;
        int nErrorColumn = 0;
        Assert::IsTrue(SageLedgerRowEditor::ApplyInputs(arrInputs, record, nErrorColumn, strError) == TRUE);
        Assert::AreEqual(5154450LL, record.arrFields[SAGE_LEDGER_VIEW_COL_SUPPLY].nNumber);
        Assert::AreEqual(515445LL, record.arrFields[SAGE_LEDGER_VIEW_COL_VAT].nNumber);
        Assert::AreEqual(5669895LL, record.arrFields[SAGE_LEDGER_VIEW_COL_TOTAL].nNumber);
        Assert::AreEqual(WonToMoney(36000), record.arrFields[SAGE_LEDGER_VIEW_COL_COST_AMOUNT].nNumber);
    }

    TEST_METHOD(ApplyInputs_R_LV_6_MissingQuantityClearsAmounts) {
        std::vector<CString> arrInputs = MakeInputs();
        arrInputs[SAGE_LEDGER_VIEW_COL_UNIT_PRICE] = L"10,000";
        SageLedgerRecord record;
        record.arrFields[SAGE_LEDGER_VIEW_COL_SUPPLY].bHasValue = TRUE;
        record.arrFields[SAGE_LEDGER_VIEW_COL_SUPPLY].strRaw = L"=H2*F2";
        CString strError;
        int nErrorColumn = 0;
        Assert::IsTrue(SageLedgerRowEditor::ApplyInputs(arrInputs, record, nErrorColumn, strError) == TRUE);
        Assert::IsFalse(record.arrFields[SAGE_LEDGER_VIEW_COL_SUPPLY].bHasValue == TRUE);
        Assert::IsTrue(record.arrFields[SAGE_LEDGER_VIEW_COL_SUPPLY].strRaw.IsEmpty() == TRUE);
    }

    TEST_METHOD(ApplyInputs_R_LV_5_ReportsFirstInvalidField) {
        std::vector<CString> arrInputs = MakeInputs();
        arrInputs[SAGE_LEDGER_VIEW_COL_QUANTITY] = L"2박스";
        SageLedgerRecord record;
        CString strError;
        int nErrorColumn = 0;
        Assert::IsFalse(SageLedgerRowEditor::ApplyInputs(arrInputs, record, nErrorColumn, strError) == TRUE);
        Assert::AreEqual(static_cast<int>(SAGE_LEDGER_VIEW_COL_QUANTITY), nErrorColumn);
        Assert::AreEqual(L"수량에 숫자를 입력하세요 — 「2박스」는 저장할 수 없습니다", static_cast<LPCWSTR>(strError));
    }

    TEST_METHOD(CreateNewRecord_DefaultsToTodayConfirmedNotReceived) {
        SageLedgerRecord record = SageLedgerRowEditor::CreateNewRecord(L"2026-12-01");
        Assert::AreEqual(SAGE_ORDER_STATUS_CONFIRMED, record.nStatus);
        Assert::AreEqual(SAGE_ORDER_RECEIVED_NO, record.nReceived);
        Assert::AreEqual(L"2026-12-01", static_cast<LPCWSTR>(record.arrFields[SAGE_LEDGER_VIEW_COL_ORDER_DATE].strText));
        Assert::AreEqual(0LL, record.nId);
    }
};

}
