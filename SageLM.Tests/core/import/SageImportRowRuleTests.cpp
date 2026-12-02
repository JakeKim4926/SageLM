#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/import/SageImportRowRule.h"
#include "app/core/import/SageImportDefine.h"
#include "SageImportTestRows.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

TEST_CLASS(SageImportRowRuleTests) {
public:
    TEST_METHOD(IsLedgerDataRow_R_IM_2_EmptyRow_IsSkipped) {
        SageImportRow row = MakeImportRow(35324, SAGE_IMPORT_LEDGER_COLUMN_COUNT, {});
        Assert::IsFalse(SageImportRowRule::IsLedgerDataRow(row) == TRUE);
    }

    TEST_METHOD(IsLedgerDataRow_R_IM_2_FormulaResidue_IsSkipped) {
        SageImportRow row = MakeImportRow(35199, SAGE_IMPORT_LEDGER_COLUMN_COUNT, {
            { SAGE_LEDGER_COL_SUPPLY_AMOUNT, SAGE_CELL_NUMBER, L"0" },
            { SAGE_LEDGER_COL_VAT, SAGE_CELL_NUMBER, L"0" },
            { SAGE_LEDGER_COL_TOTAL, SAGE_CELL_NUMBER, L"0" },
            { SAGE_LEDGER_COL_UNIT_COST, SAGE_CELL_NUMBER, L"0" },
            { SAGE_LEDGER_COL_COST_AMOUNT, SAGE_CELL_NUMBER, L"0" },
            { SAGE_LEDGER_COL_PROFIT_RATE, SAGE_CELL_ERROR, L"#DIV/0!" }
        });
        Assert::IsFalse(SageImportRowRule::IsLedgerDataRow(row) == TRUE);
    }

    TEST_METHOD(IsLedgerDataRow_R_IM_2_TotalRow_IsSkipped) {
        SageImportRow row = MakeImportRow(35323, SAGE_IMPORT_LEDGER_COLUMN_COUNT, {
            { SAGE_LEDGER_COL_ORDER_NO, SAGE_CELL_TEXT, L"  " },
            { SAGE_LEDGER_COL_SUPPLY_AMOUNT, SAGE_CELL_NUMBER, L"17771274895" },
            { SAGE_LEDGER_COL_VAT, SAGE_CELL_NUMBER, L"1777127489.5" },
            { SAGE_LEDGER_COL_TOTAL, SAGE_CELL_NUMBER, L"19548402384.5" },
            { SAGE_LEDGER_COL_COST_AMOUNT, SAGE_CELL_ERROR, L"#VALUE!" }
        });
        Assert::IsFalse(SageImportRowRule::IsLedgerDataRow(row) == TRUE);
    }

    TEST_METHOD(IsLedgerDataRow_R_IM_2_LineBreakOnlyItemName_IsSkipped) {
        SageImportRow row = MakeImportRow(39096, SAGE_IMPORT_LEDGER_COLUMN_COUNT, {
            { SAGE_LEDGER_COL_ITEM_NAME, SAGE_CELL_TEXT, L"\n\n" }
        });
        Assert::IsFalse(SageImportRowRule::IsLedgerDataRow(row) == TRUE);
    }

    TEST_METHOD(IsLedgerDataRow_R_IM_2_StrayTextOutsideKeyColumns_IsSkipped) {
        SageImportRow row = MakeImportRow(57915, SAGE_IMPORT_LEDGER_COLUMN_COUNT, {
            { SAGE_LEDGER_COL_PROFESSOR, SAGE_CELL_TEXT, L"ooooooo" }
        });
        Assert::IsFalse(SageImportRowRule::IsLedgerDataRow(row) == TRUE);
    }

    TEST_METHOD(IsLedgerDataRow_OrderRow_IsKept) {
        SageImportRow row = MakeImportRow(2, SAGE_IMPORT_LEDGER_COLUMN_COUNT, {
            { SAGE_LEDGER_COL_ORDER_DATE, SAGE_CELL_NUMBER, L"44566" },
            { SAGE_LEDGER_COL_ORDER_NO, SAGE_CELL_TEXT, L"LM220105A-01" },
            { SAGE_LEDGER_COL_ITEM_NAME, SAGE_CELL_TEXT, L"Opti-MEM 100ml" }
        });
        Assert::IsTrue(SageImportRowRule::IsLedgerDataRow(row) == TRUE);
    }

    TEST_METHOD(IsLedgerDataRow_RowWithoutOrderNumber_IsKept) {
        SageImportRow row = MakeImportRow(66, SAGE_IMPORT_LEDGER_COLUMN_COUNT, {
            { SAGE_LEDGER_COL_ORDER_DATE, SAGE_CELL_NUMBER, L"44566" },
            { SAGE_LEDGER_COL_ITEM_NAME, SAGE_CELL_TEXT, L"선수금" }
        });
        Assert::IsTrue(SageImportRowRule::IsLedgerDataRow(row) == TRUE);
    }

    TEST_METHOD(IsPrepaymentDataRow_R_IM_2_TotalRowWithoutCompany_IsSkipped) {
        SageImportRow row = MakeImportRow(69000, SAGE_IMPORT_PREPAYMENT_COLUMN_COUNT, {
            { SAGE_PREPAYMENT_COL_SETTLE_SUPPLY, SAGE_CELL_NUMBER, L"1000" },
            { SAGE_PREPAYMENT_COL_SETTLE_TOTAL, SAGE_CELL_NUMBER, L"1100" },
            { SAGE_PREPAYMENT_COL_BALANCE, SAGE_CELL_NUMBER, L"500" }
        });
        Assert::IsFalse(SageImportRowRule::IsPrepaymentDataRow(row) == TRUE);
    }

    TEST_METHOD(ClassifyPrepaymentRow_DepositColumnsOnly_IsDeposit) {
        SageImportRow row = MakeImportRow(3, SAGE_IMPORT_PREPAYMENT_COLUMN_COUNT, {
            { SAGE_PREPAYMENT_COL_COMPANY, SAGE_CELL_TEXT, L"고대구로" },
            { SAGE_PREPAYMENT_COL_DEPOSIT_YEAR, SAGE_CELL_NUMBER, L"15" },
            { SAGE_PREPAYMENT_COL_DEPOSIT_SUPPLY, SAGE_CELL_NUMBER, L"6000000" },
            { SAGE_PREPAYMENT_COL_DEPOSIT_TOTAL, SAGE_CELL_NUMBER, L"6600000" }
        });
        Assert::IsTrue(SageImportRowRule::IsPrepaymentDataRow(row) == TRUE);
        Assert::AreEqual(SAGE_PREPAYMENT_KIND_DEPOSIT, SageImportRowRule::ClassifyPrepaymentRow(row));
    }

    TEST_METHOD(ClassifySkippedRow_R_IM_2_BlankAndWhitespaceCells_AreEmptyRow) {
        SageImportRow row = MakeImportRow(35325, SAGE_IMPORT_LEDGER_COLUMN_COUNT, {
            { SAGE_LEDGER_COL_UNIT_COST, SAGE_CELL_TEXT, L" " }
        });
        Assert::AreEqual(static_cast<int>(SAGE_SKIP_EMPTY), SageImportRowRule::ClassifySkippedRow(row));
    }

    TEST_METHOD(ClassifySkippedRow_R_IM_2_ZerosAndErrors_AreFormulaResidue) {
        SageImportRow row = MakeImportRow(35199, SAGE_IMPORT_LEDGER_COLUMN_COUNT, {
            { SAGE_LEDGER_COL_TOTAL, SAGE_CELL_NUMBER, L"0" },
            { SAGE_LEDGER_COL_PROFIT_RATE, SAGE_CELL_ERROR, L"#DIV/0!" }
        });
        Assert::AreEqual(static_cast<int>(SAGE_SKIP_FORMULA_RESIDUE), SageImportRowRule::ClassifySkippedRow(row));
    }

    TEST_METHOD(ClassifySkippedRow_R_IM_2_AmountsWithoutKeys_AreTotalRow) {
        SageImportRow row = MakeImportRow(35323, SAGE_IMPORT_LEDGER_COLUMN_COUNT, {
            { SAGE_LEDGER_COL_SUPPLY_AMOUNT, SAGE_CELL_NUMBER, L"17771274895" },
            { SAGE_LEDGER_COL_COST_AMOUNT, SAGE_CELL_ERROR, L"#VALUE!" }
        });
        Assert::AreEqual(static_cast<int>(SAGE_SKIP_TOTAL_OR_OTHER), SageImportRowRule::ClassifySkippedRow(row));
    }

    TEST_METHOD(ClassifyPrepaymentRow_SettledItemAmounts_IsSettlement) {
        SageImportRow row = MakeImportRow(100, SAGE_IMPORT_PREPAYMENT_COLUMN_COUNT, {
            { SAGE_PREPAYMENT_COL_COMPANY, SAGE_CELL_TEXT, L"고대구로" },
            { SAGE_PREPAYMENT_COL_ITEM_NAME, SAGE_CELL_TEXT, L"Sample box" },
            { SAGE_PREPAYMENT_COL_SETTLE_SUPPLY, SAGE_CELL_NUMBER, L"10000" },
            { SAGE_PREPAYMENT_COL_SETTLE_VAT, SAGE_CELL_NUMBER, L"1000" },
            { SAGE_PREPAYMENT_COL_SETTLE_TOTAL, SAGE_CELL_NUMBER, L"11000" }
        });
        Assert::AreEqual(SAGE_PREPAYMENT_KIND_SETTLEMENT, SageImportRowRule::ClassifyPrepaymentRow(row));
    }
};

}
