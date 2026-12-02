#include "pch.h"
#include <algorithm>
#include <chrono>
#include "CppUnitTest.h"
#include "app/core/statement/SageStatementAmount.h"
#include "app/core/statement/SageStatementSplitter.h"
#include "SageSeptemberStatementFixture.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

constexpr long long SPLIT_TIME_LIMIT_PER_SHEET_MS = 300;
constexpr LONGLONG WORST_CASE_BASE_PRICE_WON = 123457;
constexpr LONGLONG WORST_CASE_PRICE_STEP_WON = 7777;
constexpr int WORST_CASE_QUANTITY_CYCLE = 5;
constexpr int DISABLED_SPLIT_LINES = 30;

SageStatementSplitRequestDto MakeRequest(const std::vector<SageStatementItemDto>& arrItems, BOOL bSplitEnabled) {
    SageStatementSplitRequestDto request;
    request.m_arrItems = arrItems;
    request.m_bSplitEnabled = bSplitEnabled;
    return request;
}

SageStatementSplitResultDto SplitOrFail(const SageStatementSplitRequestDto& request) {
    SageStatementSplitter splitter;
    SageStatementSplitResultDto result;
    CString strError;
    BOOL bSplit = splitter.Split(request, result, strError);
    Assert::IsTrue(bSplit == TRUE, strError);
    return result;
}

std::vector<SageStatementItemDto> MakeRepeatedItems(int nCount, int nQuantity, SageMoney nUnitPrice) {
    std::vector<SageStatementItemDto> arrItems;
    for (int nItem = 0; nItem < nCount; ++nItem) {
        CString strOrderNo;
        strOrderNo.Format(L"LM261001A-%02d", nItem + 1);
        arrItems.push_back(MakeStatementItem(strOrderNo, nQuantity, nUnitPrice));
    }
    return arrItems;
}

std::map<CString, int> SumQuantitiesByOrderNo(const std::vector<SageStatementItemDto>& arrItems) {
    std::map<CString, int> mapQuantities;
    for (const SageStatementItemDto& item : arrItems)
        mapQuantities[item.m_strOrderNo] += item.m_nQuantity;
    return mapQuantities;
}

std::vector<SageStatementItemDto> CollectSheetLines(const std::vector<SageStatementSheetDto>& arrSheets) {
    std::vector<SageStatementItemDto> arrLines;
    for (const SageStatementSheetDto& sheet : arrSheets)
        arrLines.insert(arrLines.end(), sheet.m_arrLines.begin(), sheet.m_arrLines.end());
    return arrLines;
}

void AssertSplitKeepsRules(
    const SageStatementSplitResultDto& result,
    const std::vector<SageStatementItemDto>& arrTargetItems) {
    Assert::AreEqual(static_cast<int>(SAGE_STATEMENT_SPLIT_DONE), static_cast<int>(result.m_nStatus));
    Assert::AreEqual(0, static_cast<int>(result.m_check.m_arrViolations.size()));

    std::vector<SageMoney> arrTotals;
    for (const SageStatementSheetDto& sheet : result.m_arrSheets) {
        SageMoney nTotal = CalcSheetTotal(sheet);
        Assert::IsTrue(nTotal < SAGE_STATEMENT_TOTAL_LIMIT);
        Assert::IsTrue(std::find(arrTotals.begin(), arrTotals.end(), nTotal) == arrTotals.end());
        arrTotals.push_back(nTotal);
    }

    Assert::IsTrue(SumQuantitiesByOrderNo(arrTargetItems) == SumQuantitiesByOrderNo(CollectSheetLines(result.m_arrSheets)));
}

void LogSheetTotals(const SageStatementSplitResultDto& result, long long nElapsedMs) {
    for (size_t nSheet = 0; nSheet < result.m_arrSheets.size(); ++nSheet) {
        const SageStatementSheetDto& sheet = result.m_arrSheets[nSheet];
        CString strLine;
        strLine.Format(L"sheet %d: lines=%d supply=%lld total=%lld.%02lld",
            static_cast<int>(nSheet + 1),
            static_cast<int>(sheet.m_arrLines.size()),
            CalcSheetSupply(sheet) / SAGE_MONEY_UNITS_PER_WON,
            CalcSheetTotal(sheet) / SAGE_MONEY_UNITS_PER_WON,
            CalcSheetTotal(sheet) % SAGE_MONEY_UNITS_PER_WON);
        Logger::WriteMessage(strLine);
    }
    CString strElapsed;
    strElapsed.Format(L"elapsed=%lldms", nElapsedMs);
    Logger::WriteMessage(strElapsed);
}

}

TEST_CLASS(SageStatementSplitterTests) {
public:
    TEST_METHOD(Split_R_TS_4_5_6_September33LinesKeepRules) {
        std::vector<SageStatementItemDto> arrItems = BuildSeptemberItems();
        std::chrono::steady_clock::time_point tStart = std::chrono::steady_clock::now();
        SageStatementSplitResultDto result = SplitOrFail(MakeRequest(arrItems, TRUE));
        long long nElapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - tStart).count();
        LogSheetTotals(result, nElapsedMs);

        AssertSplitKeepsRules(result, arrItems);
        Assert::AreEqual(0, static_cast<int>(result.m_arrExcludedItems.size()));
        Assert::AreEqual(SEPTEMBER_SHEET_COUNT, static_cast<int>(result.m_arrSheets.size()));
        for (size_t nSheet = 0; nSheet + 1 < result.m_arrSheets.size(); ++nSheet) {
            SageMoney nTotal = CalcSheetTotal(result.m_arrSheets[nSheet]);
            Assert::IsTrue(nTotal >= SAGE_STATEMENT_TARGET_MIN_TOTAL && nTotal <= SAGE_STATEMENT_TARGET_MAX_TOTAL);
        }
    }

    TEST_METHOD(Split_R_TS_7_ExcludesUnitPrice900001AndKeeps900000) {
        std::vector<SageStatementItemDto> arrTargets = BuildSeptemberItems();
        std::vector<SageStatementItemDto> arrItems = arrTargets;
        arrItems.push_back(MakeStatementItem(L"LM260930Z-01", 1, WonToMoney(900001)));
        SageStatementSplitResultDto result = SplitOrFail(MakeRequest(arrItems, TRUE));

        AssertSplitKeepsRules(result, arrTargets);
        Assert::AreEqual(1, static_cast<int>(result.m_arrExcludedItems.size()));
        Assert::AreEqual(WonToMoney(900001), result.m_arrExcludedItems[0].m_nUnitPrice);

        int nLinesAt900000 = 0;
        for (const SageStatementItemDto& line : CollectSheetLines(result.m_arrSheets)) {
            if (line.m_nUnitPrice == WonToMoney(900000))
                ++nLinesAt900000;
        }
        Assert::IsTrue(nLinesAt900000 >= 2);
    }

    TEST_METHOD(Split_R_TS_4_TotalUnderLimitStaysOneSheet) {
        std::vector<SageStatementItemDto> arrItems = BuildSeptemberSheets()[0].m_arrLines;
        SageStatementSplitResultDto result = SplitOrFail(MakeRequest(arrItems, TRUE));
        AssertSplitKeepsRules(result, arrItems);
        Assert::AreEqual(1, static_cast<int>(result.m_arrSheets.size()));
    }

    TEST_METHOD(Split_R_TS_6_8_SplitsQuantityWithoutDuplicateTotals) {
        std::vector<SageStatementItemDto> arrItems = MakeRepeatedItems(1, 10, WonToMoney(500000));
        SageStatementSplitResultDto result = SplitOrFail(MakeRequest(arrItems, TRUE));
        AssertSplitKeepsRules(result, arrItems);
        Assert::IsTrue(result.m_arrSheets.size() >= 2);
    }

    TEST_METHOD(Split_R_TS_9_Between3MAnd3_5MNeedsConfirmation) {
        std::vector<SageStatementItemDto> arrItems = MakeRepeatedItems(3, 1, WonToMoney(800000));
        arrItems.push_back(MakeStatementItem(L"LM261002A-01", 1, WonToMoney(500000)));
        SageStatementSplitResultDto result = SplitOrFail(MakeRequest(arrItems, TRUE));
        Assert::AreEqual(static_cast<int>(SAGE_STATEMENT_SPLIT_NEEDS_CONFIRMATION), static_cast<int>(result.m_nStatus));
        Assert::AreEqual(0, static_cast<int>(result.m_arrSheets.size()));
    }

    TEST_METHOD(Split_R_TS_9_ConfirmedSplitsUnderLimit) {
        std::vector<SageStatementItemDto> arrItems = MakeRepeatedItems(3, 1, WonToMoney(800000));
        arrItems.push_back(MakeStatementItem(L"LM261002A-01", 1, WonToMoney(500000)));
        SageStatementSplitRequestDto request = MakeRequest(arrItems, TRUE);
        request.m_bSplitConfirmed = TRUE;
        SageStatementSplitResultDto result = SplitOrFail(request);
        AssertSplitKeepsRules(result, arrItems);
        Assert::IsTrue(result.m_arrSheets.size() >= 2);
    }

    TEST_METHOD(Split_R_TS_9_Over3_5MSplitsWithoutAsking) {
        std::vector<SageStatementItemDto> arrItems = MakeRepeatedItems(5, 1, WonToMoney(800000));
        SageStatementSplitResultDto result = SplitOrFail(MakeRequest(arrItems, TRUE));
        AssertSplitKeepsRules(result, arrItems);
    }

    TEST_METHOD(Split_R_TS_14_DisabledChunksBy28Lines) {
        std::vector<SageStatementItemDto> arrItems = MakeRepeatedItems(DISABLED_SPLIT_LINES, 1, WonToMoney(950000));
        SageStatementSplitResultDto result = SplitOrFail(MakeRequest(arrItems, FALSE));
        Assert::AreEqual(2, static_cast<int>(result.m_arrSheets.size()));
        Assert::AreEqual(SAGE_STATEMENT_MAX_LINES_PER_SHEET, static_cast<int>(result.m_arrSheets[0].m_arrLines.size()));
        Assert::AreEqual(DISABLED_SPLIT_LINES - SAGE_STATEMENT_MAX_LINES_PER_SHEET,
            static_cast<int>(result.m_arrSheets[1].m_arrLines.size()));
        Assert::AreEqual(0, static_cast<int>(result.m_arrExcludedItems.size()));
    }

    TEST_METHOD(Split_InputOverMaxLinesIsRejected) {
        std::vector<SageStatementItemDto> arrItems =
            MakeRepeatedItems(SAGE_STATEMENT_SPLIT_MAX_INPUT_LINES + 1, 1, WonToMoney(1000));
        SageStatementSplitter splitter;
        SageStatementSplitResultDto result;
        CString strError;
        Assert::IsFalse(splitter.Split(MakeRequest(arrItems, TRUE), result, strError) == TRUE);
        Assert::AreEqual(SAGE_UI_STATEMENT_TOO_MANY_LINES, (LPCWSTR)strError);
    }

    TEST_METHOD(Split_ZeroQuantityIsRejected) {
        std::vector<SageStatementItemDto> arrItems = MakeRepeatedItems(1, 0, WonToMoney(1000));
        SageStatementSplitter splitter;
        SageStatementSplitResultDto result;
        CString strError;
        Assert::IsFalse(splitter.Split(MakeRequest(arrItems, TRUE), result, strError) == TRUE);
        Assert::AreEqual(SAGE_UI_STATEMENT_INVALID_QUANTITY, (LPCWSTR)strError);
    }

    TEST_METHOD(Split_SubWonUnitPriceIsRejected) {
        std::vector<SageStatementItemDto> arrItems = MakeRepeatedItems(4, 1, WonToMoney(800000));
        arrItems.push_back(MakeStatementItem(L"LM261003A-01", 1, SAGE_MONEY_UNITS_PER_WON / 2));
        SageStatementSplitter splitter;
        SageStatementSplitResultDto result;
        CString strError;
        Assert::IsFalse(splitter.Split(MakeRequest(arrItems, TRUE), result, strError) == TRUE);
        Assert::AreEqual(SAGE_UI_STATEMENT_SEARCH_TOO_LARGE, (LPCWSTR)strError);
    }

    TEST_METHOD(Split_WorstCaseMaxLinesStaysWithinPerSheetTime) {
        std::vector<SageStatementItemDto> arrItems;
        for (int nLine = 0; nLine < SAGE_STATEMENT_SPLIT_MAX_INPUT_LINES; ++nLine) {
            CString strOrderNo;
            strOrderNo.Format(L"LM261004A-%03d", nLine + 1);
            LONGLONG nPriceWon = WORST_CASE_BASE_PRICE_WON + WORST_CASE_PRICE_STEP_WON * nLine;
            arrItems.push_back(MakeStatementItem(strOrderNo, 1 + nLine % WORST_CASE_QUANTITY_CYCLE, WonToMoney(nPriceWon)));
        }

        std::chrono::steady_clock::time_point tStart = std::chrono::steady_clock::now();
        SageStatementSplitResultDto result = SplitOrFail(MakeRequest(arrItems, TRUE));
        long long nElapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - tStart).count();
        LogSheetTotals(result, nElapsedMs);

        AssertSplitKeepsRules(result, arrItems);
        Assert::IsTrue(nElapsedMs < SPLIT_TIME_LIMIT_PER_SHEET_MS * static_cast<long long>(result.m_arrSheets.size()));
    }
};

}
