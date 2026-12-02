#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/export/SagePrepaymentExport.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

const int TEST_BALANCE_COLUMN_COUNT = 5;

SagePrepaymentBalanceDto MakeBalance(LPCWSTR pszCompany, __int64 nDepositWon, __int64 nSettleWon) {
    SagePrepaymentBalanceDto balance;
    balance.strCompany = pszCompany;
    balance.nDepositTotal = nDepositWon * SAGE_MONEY_UNITS_PER_WON;
    balance.nSettleTotal = nSettleWon * SAGE_MONEY_UNITS_PER_WON;
    return balance;
}

}

TEST_CLASS(SagePrepaymentExportTests) {
public:
    TEST_METHOD(BuildTable_R_EX_3_BalanceListFiveColumns) {
        std::vector<SagePrepaymentBalanceDto> arrBalances;
        arrBalances.push_back(MakeBalance(L"A", 1000, 300));
        arrBalances.push_back(MakeBalance(L"B", 500, 800));
        std::vector<int> arrRows;
        arrRows.push_back(1);
        arrRows.push_back(0);

        SageExportTable table;
        SagePrepaymentExport::BuildTable(arrBalances, arrRows, table);
        Assert::AreEqual(static_cast<size_t>(TEST_BALANCE_COLUMN_COUNT), table.arrHeaders.size());
        Assert::AreEqual(L"상호", table.arrHeaders.front().GetString());
        Assert::AreEqual(L"잔액", table.arrHeaders.back().GetString());
        Assert::AreEqual(static_cast<size_t>(2), table.arrRows.size());
        Assert::AreEqual(L"B", table.arrRows[0][0].strText.GetString());
        Assert::AreEqual(-300.0, table.arrRows[0][4].dNumber);
        Assert::AreEqual(L"A", table.arrRows[1][0].strText.GetString());
        Assert::AreEqual(1000.0, table.arrRows[1][2].dNumber);
        Assert::AreEqual(300.0, table.arrRows[1][3].dNumber);
        Assert::AreEqual(700.0, table.arrRows[1][4].dNumber);
        Assert::AreEqual(static_cast<int>(SAGE_EXPORT_CELL_EMPTY), static_cast<int>(table.arrRows[1][1].nKind));
    }
};

}
