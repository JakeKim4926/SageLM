#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/statement/SageStatementAmount.h"
#include "app/core/statement/SageStatementRuleChecker.h"
#include "SageSeptemberStatementFixture.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

constexpr SageMoney SUPPLY_FOR_TOTAL_2999999 = 272727182;
constexpr SageMoney SUPPLY_FOR_TOTAL_3000000 = 272727273;
constexpr int FULL_PRICE_LINES = 3;

SageStatementSheetDto MakeSheetWithSupply(SageMoney nSupply) {
    SageStatementSheetDto sheet;
    sheet.m_arrLines.push_back(MakeStatementItem(L"A", FULL_PRICE_LINES, SAGE_STATEMENT_UNIT_PRICE_LIMIT));
    sheet.m_arrLines.push_back(MakeStatementItem(L"B", 1, nSupply - SAGE_STATEMENT_UNIT_PRICE_LIMIT * FULL_PRICE_LINES));
    return sheet;
}

SageStatementSheetDto MakeSingleLineSheet(SageMoney nUnitPrice) {
    SageStatementSheetDto sheet;
    sheet.m_arrLines.push_back(MakeStatementItem(L"A", 1, nUnitPrice));
    return sheet;
}

int CountIssues(const std::vector<SageStatementIssueDto>& arrIssues, SageStatementIssueKind nKind) {
    int nCount = 0;
    for (const SageStatementIssueDto& issue : arrIssues) {
        if (issue.m_nKind == nKind)
            ++nCount;
    }
    return nCount;
}

SageStatementCheckResultDto CheckSheets(const std::vector<SageStatementSheetDto>& arrSheets) {
    SageStatementRuleChecker checker;
    SageStatementCheckResultDto result;
    checker.CheckSheets(arrSheets, result);
    return result;
}

}

TEST_CLASS(SageStatementRuleCheckerTests) {
public:
    TEST_METHOD(Check_R_TS_4_5_6_7_SeptemberSheetsHaveNoViolations) {
        SageStatementCheckResultDto result = CheckSheets(BuildSeptemberSheets());
        Assert::AreEqual(0, static_cast<int>(result.m_arrViolations.size()));
        Assert::AreEqual(1, static_cast<int>(result.m_arrNotices.size()));
        Assert::AreEqual(SEPTEMBER_OUTSIDE_TARGET_SHEET, result.m_arrNotices[0].m_nSheetIndex);
    }

    TEST_METHOD(Check_R_TS_4_Total2999999IsAllowed) {
        SageStatementSheetDto sheet = MakeSheetWithSupply(SUPPLY_FOR_TOTAL_2999999);
        Assert::AreEqual(WonToMoney(2999999), CalcSheetTotal(sheet));
        SageStatementCheckResultDto result = CheckSheets({ sheet });
        Assert::AreEqual(0, static_cast<int>(result.m_arrViolations.size()));
    }

    TEST_METHOD(Check_R_TS_4_Total3000000IsViolation) {
        SageStatementSheetDto sheet = MakeSheetWithSupply(SUPPLY_FOR_TOTAL_3000000);
        Assert::AreEqual(SAGE_STATEMENT_TOTAL_LIMIT, CalcSheetTotal(sheet));
        SageStatementCheckResultDto result = CheckSheets({ sheet });
        Assert::AreEqual(1, static_cast<int>(result.m_arrViolations.size()));
        Assert::AreEqual(1, CountIssues(result.m_arrViolations, SAGE_STATEMENT_TOTAL_OVER_LIMIT));
    }

    TEST_METHOD(Check_R_TS_5_OutsideTargetIsNoticeNotViolation) {
        SageStatementCheckResultDto result = CheckSheets({ MakeSingleLineSheet(WonToMoney(100000)) });
        Assert::AreEqual(0, static_cast<int>(result.m_arrViolations.size()));
        Assert::AreEqual(1, CountIssues(result.m_arrNotices, SAGE_STATEMENT_TOTAL_OUTSIDE_TARGET));
    }

    TEST_METHOD(Check_R_TS_6_DuplicateTotalsIsViolation) {
        std::vector<SageStatementSheetDto> arrSeptember = BuildSeptemberSheets();
        SageStatementCheckResultDto result = CheckSheets({ arrSeptember[0], arrSeptember[1], arrSeptember[0] });
        Assert::AreEqual(1, static_cast<int>(result.m_arrViolations.size()));
        Assert::AreEqual(1, CountIssues(result.m_arrViolations, SAGE_STATEMENT_DUPLICATE_TOTAL));
        Assert::AreEqual(0, result.m_arrViolations[0].m_nSheetIndex);
        Assert::AreEqual(2, result.m_arrViolations[0].m_nOtherSheetIndex);
    }

    TEST_METHOD(Check_R_TS_7_UnitPrice900000IsAllowed) {
        SageStatementCheckResultDto result = CheckSheets({ MakeSingleLineSheet(WonToMoney(900000)) });
        Assert::AreEqual(0, static_cast<int>(result.m_arrViolations.size()));
    }

    TEST_METHOD(Check_R_TS_7_UnitPrice900001IsViolation) {
        SageStatementCheckResultDto result = CheckSheets({ MakeSingleLineSheet(WonToMoney(900001)) });
        Assert::AreEqual(1, static_cast<int>(result.m_arrViolations.size()));
        Assert::AreEqual(1, CountIssues(result.m_arrViolations, SAGE_STATEMENT_UNIT_PRICE_OVER_LIMIT));
        Assert::AreEqual(0, result.m_arrViolations[0].m_nLineIndex);
    }

    TEST_METHOD(Check_R_TS_11_Over28LinesIsViolation) {
        SageStatementSheetDto sheet;
        for (int nLine = 0; nLine <= SAGE_STATEMENT_MAX_LINES_PER_SHEET; ++nLine)
            sheet.m_arrLines.push_back(MakeStatementItem(L"A", 1, WonToMoney(1000)));
        SageStatementCheckResultDto result = CheckSheets({ sheet });
        Assert::AreEqual(1, CountIssues(result.m_arrViolations, SAGE_STATEMENT_LINE_COUNT_OVER));
    }
};

}
