#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/statement/SageStatementBoard.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

const LPCWSTR BOARD_TODAY = L"2026-12-02";

SageStatementItemDto MakeTarget(__int64 nId, int nQuantity, SageMoney nUnitPrice) {
    SageStatementItemDto item;
    item.m_nOrderItemId = nId;
    item.m_strOrderNo.Format(L"LM261202A-%02d", static_cast<int>(nId));
    item.m_strItemName = L"Falcon, 352052, 5ml FACS Tube";
    item.m_strUnit = L"ea";
    item.m_nQuantity = nQuantity;
    item.m_nUnitPrice = nUnitPrice;
    return item;
}

std::vector<SageStatementItemDto> MakeTargets(int nCount, SageMoney nUnitPrice) {
    std::vector<SageStatementItemDto> arrTargets;
    for (int i = 0; i < nCount; ++i)
        arrTargets.push_back(MakeTarget(i + 1, 1, nUnitPrice));
    return arrTargets;
}

}

TEST_CLASS(SageStatementBoardTests) {
public:
    TEST_METHOD(Start_R_TS_9_RuleOnStartsWithOneSheet) {
        SageStatementBoard board;
        board.Start(MakeTargets(30, WonToMoney(1000)), TRUE, BOARD_TODAY);
        Assert::AreEqual(static_cast<size_t>(1), board.GetSheets().size());
        Assert::AreEqual(static_cast<size_t>(30), board.GetSheets()[0].m_arrLines.size());
        SageStatementBoardCheckDto check;
        board.BuildCheck(check);
        Assert::AreEqual(1, check.m_nLinesOverSheets);
        Assert::IsFalse(check.m_bCanSave == TRUE);
    }

    TEST_METHOD(Start_R_TS_14_RuleOffSplitsBy28Lines) {
        SageStatementBoard board;
        board.Start(MakeTargets(30, WonToMoney(1000)), FALSE, BOARD_TODAY);
        Assert::AreEqual(static_cast<size_t>(2), board.GetSheets().size());
        Assert::AreEqual(static_cast<size_t>(28), board.GetSheets()[0].m_arrLines.size());
        Assert::AreEqual(static_cast<size_t>(2), board.GetSheets()[1].m_arrLines.size());
        SageStatementBoardCheckDto check;
        board.BuildCheck(check);
        Assert::IsTrue(check.m_bCanSave == TRUE);
        Assert::IsTrue(check.m_arrSheets[0].m_nBadge == SAGE_STATEMENT_BADGE_NONE);
        std::vector<SageStatementDocumentDto> arrDocuments;
        board.BuildDocuments(arrDocuments);
        Assert::AreEqual(static_cast<size_t>(2), arrDocuments.size());
        Assert::AreEqual(BOARD_TODAY, static_cast<LPCWSTR>(arrDocuments[1].m_strDate));
    }

    TEST_METHOD(Start_R_TS_7_OnlyRuleOnLeavesOutOver900000) {
        std::vector<SageStatementItemDto> arrTargets;
        arrTargets.push_back(MakeTarget(1, 1, WonToMoney(900000)));
        arrTargets.push_back(MakeTarget(2, 1, WonToMoney(900001)));
        SageStatementBoard ruleOn;
        ruleOn.Start(arrTargets, TRUE, BOARD_TODAY);
        Assert::AreEqual(1, ruleOn.GetIncludedCount());
        Assert::IsFalse(ruleOn.IsIncluded(1) == TRUE);
        Assert::AreEqual(1, ruleOn.GetLeftOutOverLimitCount());
        SageStatementBoard ruleOff;
        ruleOff.Start(arrTargets, FALSE, BOARD_TODAY);
        Assert::AreEqual(2, ruleOff.GetIncludedCount());
        Assert::AreEqual(0, ruleOff.GetLeftOutOverLimitCount());
    }

    TEST_METHOD(SetIncluded_R_TS_7_ReincludedOverLimitIsViolation) {
        std::vector<SageStatementItemDto> arrTargets;
        arrTargets.push_back(MakeTarget(1, 1, WonToMoney(100000)));
        arrTargets.push_back(MakeTarget(2, 1, WonToMoney(900001)));
        SageStatementBoard board;
        board.Start(arrTargets, TRUE, BOARD_TODAY);
        board.SetIncluded(1, TRUE);
        SageStatementBoardCheckDto check;
        board.BuildCheck(check);
        Assert::AreEqual(1, check.m_nUnitPriceSheets);
        Assert::IsFalse(check.m_bCanSave == TRUE);
    }

    TEST_METHOD(NeedsSplitQuestion_R_TS_9_Q_13_Over2900000Asks) {
        std::vector<SageStatementItemDto> arrAtLimit = MakeTargets(4, 65909091);
        std::vector<SageStatementItemDto> arrOverLimit = arrAtLimit;
        arrOverLimit.back().m_nUnitPrice = 65909092;
        SageStatementBoard atLimit;
        atLimit.Start(arrAtLimit, TRUE, BOARD_TODAY);
        Assert::IsFalse(atLimit.NeedsSplitQuestion() == TRUE);
        SageStatementBoard overLimit;
        overLimit.Start(arrOverLimit, TRUE, BOARD_TODAY);
        Assert::IsTrue(overLimit.NeedsSplitQuestion() == TRUE);
        SageStatementBoard ruleOff;
        ruleOff.Start(arrOverLimit, FALSE, BOARD_TODAY);
        Assert::IsFalse(ruleOff.NeedsSplitQuestion() == TRUE);
    }

    TEST_METHOD(SetIncluded_R_TS_17_ReincludedGoesToLastSheet) {
        std::vector<SageStatementItemDto> arrTargets = MakeTargets(30, WonToMoney(1000));
        SageStatementBoard board;
        board.Start(arrTargets, FALSE, BOARD_TODAY);
        board.SetIncluded(0, FALSE);
        Assert::AreEqual(static_cast<size_t>(27), board.GetSheets()[0].m_arrLines.size());
        board.SetIncluded(0, TRUE);
        Assert::AreEqual(static_cast<size_t>(27), board.GetSheets()[0].m_arrLines.size());
        Assert::AreEqual(static_cast<__int64>(1), board.GetSheets()[1].m_arrLines.back().m_nOrderItemId);
    }

    TEST_METHOD(Check_R_TS_14_RuleOffChecksOnlyLineCount) {
        SageStatementBoard board;
        board.Start(MakeTargets(1, WonToMoney(3000000)), FALSE, BOARD_TODAY);
        SageStatementBoardCheckDto check;
        board.BuildCheck(check);
        Assert::AreEqual(0, check.m_nOverLimitSheets);
        Assert::AreEqual(0, check.m_nUnitPriceSheets);
        Assert::IsTrue(check.m_bCanSave == TRUE);
    }

    TEST_METHOD(Check_R_TS_4_RuleOnOverLimitBlocksSave) {
        std::vector<SageStatementItemDto> arrTargets;
        arrTargets.push_back(MakeTarget(1, 2, WonToMoney(800000)));
        arrTargets.push_back(MakeTarget(2, 2, WonToMoney(800000)));
        SageStatementBoard board;
        board.Start(arrTargets, TRUE, BOARD_TODAY);
        SageStatementBoardCheckDto check;
        board.BuildCheck(check);
        Assert::AreEqual(1, check.m_nOverLimitSheets);
        Assert::AreEqual(0, check.m_nOutsideTargetSheets);
        Assert::IsFalse(check.m_bCanSave == TRUE);
    }

    TEST_METHOD(Check_R_TS_5_SheetBadges) {
        SageStatementBoard target;
        target.Start(MakeTargets(3, WonToMoney(900000)), TRUE, BOARD_TODAY);
        SageStatementBoardCheckDto targetCheck;
        target.BuildCheck(targetCheck);
        Assert::IsTrue(targetCheck.m_arrSheets[0].m_nBadge == SAGE_STATEMENT_BADGE_TARGET);
        SageStatementBoard remainder;
        remainder.Start(MakeTargets(2, WonToMoney(500000)), TRUE, BOARD_TODAY);
        SageStatementBoardCheckDto remainderCheck;
        remainder.BuildCheck(remainderCheck);
        Assert::IsTrue(remainderCheck.m_arrSheets[0].m_nBadge == SAGE_STATEMENT_BADGE_REMAINDER);
        Assert::AreEqual(0, remainderCheck.m_nOutsideTargetSheets);
        Assert::AreEqual(WonToMoney(1100000), remainderCheck.m_nTotal);
    }

    TEST_METHOD(Check_R_TS_16_EmptySheetBlocksSave) {
        SageStatementBoard board;
        board.Start(MakeTargets(1, WonToMoney(1000)), TRUE, BOARD_TODAY);
        board.SetIncluded(0, FALSE);
        SageStatementBoardCheckDto check;
        board.BuildCheck(check);
        Assert::AreEqual(1, check.m_nEmptySheets);
        Assert::IsTrue(check.m_arrSheets[0].m_nBadge == SAGE_STATEMENT_BADGE_EMPTY);
        Assert::IsFalse(check.m_bCanSave == TRUE);
    }

    TEST_METHOD(IsDirty_R_TS_18_OnlyUserChangesCount) {
        SageStatementBoard board;
        board.Start(MakeTargets(2, WonToMoney(1000)), TRUE, BOARD_TODAY);
        Assert::IsFalse(board.IsDirty() == TRUE);
        board.SetSheetDate(0, BOARD_TODAY);
        Assert::IsFalse(board.IsDirty() == TRUE);
        board.SetSheetDate(0, L"2026-13-01");
        Assert::IsTrue(board.IsDirty() == TRUE);
        SageStatementBoardCheckDto check;
        board.BuildCheck(check);
        Assert::AreEqual(1, check.m_nInvalidDates);
        Assert::IsFalse(check.m_bCanSave == TRUE);
    }
};

}
