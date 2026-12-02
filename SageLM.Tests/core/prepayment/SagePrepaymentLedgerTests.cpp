#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/prepayment/SagePrepaymentLedger.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

SagePrepaymentBalanceDto MakeBalance(LPCWSTR pszCompany, LPCWSTR pszProfessor, LONGLONG nDepositWon, LONGLONG nSettleWon) {
    SagePrepaymentBalanceDto balance;
    balance.strCompany = pszCompany;
    balance.strProfessor = pszProfessor;
    balance.nDepositTotal = WonToMoney(nDepositWon);
    balance.nSettleTotal = WonToMoney(nSettleWon);
    return balance;
}

std::vector<SagePrepaymentBalanceDto> MakeBalances() {
    std::vector<SagePrepaymentBalanceDto> arrBalances;
    arrBalances.push_back(MakeBalance(L"고려대", L"이수연", 3300000, 3300000));
    arrBalances.push_back(MakeBalance(L"고대구로", L"박지훈", 12650000, 6551800));
    arrBalances.push_back(MakeBalance(L"셀루메드", L"최민호", 3300000, 3428700));
    arrBalances.push_back(MakeBalance(L"고대구로", L"임도현", 11000000, 10943900));
    return arrBalances;
}

SagePrepaymentNumberDto MakeNumber(LONGLONG nValue) {
    SagePrepaymentNumberDto number;
    number.bHasValue = TRUE;
    number.nValue = nValue;
    return number;
}

}

TEST_CLASS(SagePrepaymentLedgerTests) {
public:
    TEST_METHOD(CalcBalance_R_PP_2_DepositMinusSettle) {
        Assert::AreEqual(WonToMoney(6098200), SagePrepaymentLedger::CalcBalance(MakeBalance(L"고대구로", L"박지훈", 12650000, 6551800)));
        Assert::AreEqual(WonToMoney(-128700), SagePrepaymentLedger::CalcBalance(MakeBalance(L"셀루메드", L"최민호", 3300000, 3428700)));
    }

    TEST_METHOD(SortBalances_CompanyThenProfessor) {
        std::vector<SagePrepaymentBalanceDto> arrBalances = MakeBalances();
        SagePrepaymentLedger::SortBalances(arrBalances);
        Assert::AreEqual(L"임도현", static_cast<LPCWSTR>(arrBalances[1].strProfessor));
        Assert::AreEqual(L"고려대", static_cast<LPCWSTR>(arrBalances[2].strCompany));
        Assert::AreEqual(L"셀루메드", static_cast<LPCWSTR>(arrBalances[3].strCompany));
    }

    TEST_METHOD(FilterBalances_R_PP_2_ByBalanceSignAndKeyword) {
        std::vector<SagePrepaymentBalanceDto> arrBalances = MakeBalances();
        std::vector<int> arrRows;
        SagePrepaymentLedger::FilterBalances(arrBalances, L"", SAGE_PREPAYMENT_FILTER_POSITIVE, arrRows);
        Assert::AreEqual(static_cast<size_t>(2), arrRows.size());
        SagePrepaymentLedger::FilterBalances(arrBalances, L"", SAGE_PREPAYMENT_FILTER_NEGATIVE, arrRows);
        Assert::AreEqual(static_cast<size_t>(1), arrRows.size());
        Assert::AreEqual(2, arrRows[0]);
        SagePrepaymentLedger::FilterBalances(arrBalances, L"구로 박", SAGE_PREPAYMENT_FILTER_ALL, arrRows);
        Assert::AreEqual(static_cast<size_t>(1), arrRows.size());
        Assert::AreEqual(1, arrRows[0]);
        int arrCounts[SAGE_PREPAYMENT_FILTER_COUNT] = {};
        SagePrepaymentLedger::CountFilters(arrBalances, L"고대구로", arrCounts);
        Assert::AreEqual(2, arrCounts[SAGE_PREPAYMENT_FILTER_ALL]);
        Assert::AreEqual(2, arrCounts[SAGE_PREPAYMENT_FILTER_POSITIVE]);
        Assert::AreEqual(0, arrCounts[SAGE_PREPAYMENT_FILTER_NEGATIVE]);
    }

    TEST_METHOD(SumBalances_R_PP_2_OnlyListedRows) {
        std::vector<SagePrepaymentBalanceDto> arrBalances = MakeBalances();
        std::vector<int> arrRows;
        arrRows.push_back(1);
        arrRows.push_back(2);
        Assert::AreEqual(WonToMoney(5969500), SagePrepaymentLedger::SumBalances(arrBalances, arrRows));
    }

    TEST_METHOD(FormatSettleDate_R_PP_5_ShowsIsoOrRaw) {
        Assert::AreEqual(L"2025-12-31", static_cast<LPCWSTR>(SagePrepaymentLedger::FormatSettleDate(L"2025년12월31일")));
        Assert::AreEqual(L"2016-년02월19일", static_cast<LPCWSTR>(SagePrepaymentLedger::FormatSettleDate(L"2016-년02월19일")));
        Assert::AreEqual(L"2025년1월3일", static_cast<LPCWSTR>(SagePrepaymentLedger::FormatSettleDate(L"2025년1월3일")));
        Assert::AreEqual(L"", static_cast<LPCWSTR>(SagePrepaymentLedger::FormatSettleDate(L"")));
    }

    TEST_METHOD(FormatDepositDate_R_PP_7_TwoDigitYearAndRaw) {
        SagePrepaymentDepositDto deposit;
        deposit.year = MakeNumber(20);
        deposit.month = MakeNumber(2);
        deposit.day = MakeNumber(21);
        Assert::AreEqual(L"2020-02-21", static_cast<LPCWSTR>(SagePrepaymentLedger::FormatDepositDate(deposit)));
        deposit.year = MakeNumber(2026);
        deposit.month = MakeNumber(3);
        deposit.day = MakeNumber(12);
        Assert::AreEqual(L"2026-03-12", static_cast<LPCWSTR>(SagePrepaymentLedger::FormatDepositDate(deposit)));
        deposit.day = SagePrepaymentNumberDto();
        deposit.day.strRaw = L"말일";
        Assert::AreEqual(L"2026-3-말일", static_cast<LPCWSTR>(SagePrepaymentLedger::FormatDepositDate(deposit)));
    }
};

}
