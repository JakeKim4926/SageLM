#include "pch.h"
#include "CppUnitTest.h"
#include "app/common/SageGridLayout.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

SageGridLayout MakeLedgerLikeLayout() {
    SageGridLayout layout;
    std::vector<int> arrWidths = { 36, 56, 320, 56, 96, 60, 40 };
    std::vector<int> arrGroups = { SAGE_GRID_NO_GROUP, SAGE_GRID_NO_GROUP, 0, 1, 1, 2, 2 };
    layout.SetColumns(arrWidths, arrGroups, 3);
    return layout;
}

}

TEST_CLASS(SageGridLayoutTests) {
public:
    TEST_METHOD(FrozenWidth_SumsFrozenColumnsOnly) {
        SageGridLayout layout = MakeLedgerLikeLayout();
        Assert::AreEqual(412, layout.GetFrozenWidth());
        Assert::AreEqual(252, layout.GetScrollContentWidth());
    }

    TEST_METHOD(FindColumnLeft_FrozenColumnIgnoresScroll) {
        SageGridLayout layout = MakeLedgerLikeLayout();
        int nLeft = 0;
        Assert::IsTrue(layout.FindColumnLeft(2, 100, nLeft) == TRUE);
        Assert::AreEqual(92, nLeft);
    }

    TEST_METHOD(FindColumnLeft_ScrollColumnMovesWithOffset) {
        SageGridLayout layout = MakeLedgerLikeLayout();
        int nLeft = 0;
        Assert::IsTrue(layout.FindColumnLeft(4, 50, nLeft) == TRUE);
        Assert::AreEqual(412 + 56 - 50, nLeft);
    }

    TEST_METHOD(HiddenGroup_RemovesColumnsAndShiftsLaterOnes) {
        SageGridLayout layout = MakeLedgerLikeLayout();
        layout.SetGroupVisible(1, FALSE);
        int nLeft = 0;
        Assert::IsTrue(layout.FindColumnLeft(3, 0, nLeft) == FALSE);
        Assert::IsTrue(layout.FindColumnLeft(5, 0, nLeft) == TRUE);
        Assert::AreEqual(412, nLeft);
        Assert::AreEqual(100, layout.GetScrollContentWidth());
    }

    TEST_METHOD(HiddenGroup_NeverHidesFrozenColumns) {
        SageGridLayout layout = MakeLedgerLikeLayout();
        layout.SetGroupVisible(0, FALSE);
        Assert::IsTrue(layout.IsColumnVisible(2) == TRUE);
    }

    TEST_METHOD(HitTestColumn_FrozenAndScrolledColumns) {
        SageGridLayout layout = MakeLedgerLikeLayout();
        Assert::AreEqual(0, layout.HitTestColumn(10, 0));
        Assert::AreEqual(2, layout.HitTestColumn(411, 500));
        Assert::AreEqual(3, layout.HitTestColumn(412, 0));
        Assert::AreEqual(4, layout.HitTestColumn(412, 56));
        Assert::AreEqual(SAGE_GRID_NO_COLUMN, layout.HitTestColumn(412 + 252, 0));
    }

    TEST_METHOD(ClampScrollOffset_StaysInsideContent) {
        SageGridLayout layout = MakeLedgerLikeLayout();
        Assert::AreEqual(152, layout.ClampScrollOffset(1000, 100));
        Assert::AreEqual(0, layout.ClampScrollOffset(-5, 100));
        Assert::AreEqual(0, layout.ClampScrollOffset(30, 500));
    }

    TEST_METHOD(VisibleRows_PartialLastRowCounts) {
        Assert::AreEqual(3, SageGridLayout::CalcVisibleRowCount(70, 34));
        SageGridRowRange range = SageGridLayout::CalcVisibleRows(99998, 3, 100000);
        Assert::AreEqual(99998, range.nFirst);
        Assert::AreEqual(99999, range.nLast);
    }

    TEST_METHOD(ClampTopRow_KeepsLastPageFull) {
        Assert::AreEqual(99970, SageGridLayout::ClampTopRow(100000, 100000, 30));
        Assert::AreEqual(0, SageGridLayout::ClampTopRow(5, 10, 30));
    }

    TEST_METHOD(HitTestRow_OutsideRowsIsNoRow) {
        Assert::AreEqual(12, SageGridLayout::HitTestRow(70, 10, 34, 100));
        Assert::AreEqual(SAGE_GRID_NO_ROW, SageGridLayout::HitTestRow(70, 99, 34, 100));
    }
};

}
