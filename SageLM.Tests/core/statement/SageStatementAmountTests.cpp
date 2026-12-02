#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/statement/SageStatementAmount.h"
#include "SageSeptemberStatementFixture.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

TEST_CLASS(SageStatementAmountTests) {
public:
    TEST_METHOD(CalcTax_R_CA_2_RoundsHalfUpToHundredthWon) {
        Assert::AreEqual(1LL, CalcStatementTax(5));
        Assert::AreEqual(0LL, CalcStatementTax(4));
        Assert::AreEqual(515450LL, CalcStatementTax(WonToMoney(51545)));
        Assert::AreEqual(-1LL, CalcStatementTax(-5));
        Assert::AreEqual(-30000050LL, CalcStatementTax(WonToMoney(-3000005)));
    }

    TEST_METHOD(CalcTotal_R_CA_1_3_MatchesSeptemberSheets) {
        std::vector<SageStatementSheetDto> arrSheets = BuildSeptemberSheets();
        Assert::AreEqual(SEPTEMBER_SHEET_COUNT, static_cast<int>(arrSheets.size()));
        for (int nSheet = 0; nSheet < SEPTEMBER_SHEET_COUNT; ++nSheet) {
            Assert::AreEqual(WonToMoney(SEPTEMBER_SUPPLY_WON[nSheet]), CalcSheetSupply(arrSheets[nSheet]));
            Assert::AreEqual(WonToMoney(SEPTEMBER_TOTAL_WON[nSheet]), CalcSheetTotal(arrSheets[nSheet]));
        }
    }
};

}
