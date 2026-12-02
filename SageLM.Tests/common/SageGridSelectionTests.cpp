#include "pch.h"
#include "CppUnitTest.h"
#include "app/common/SageGridSelection.h"
#include "app/common/SageGridLayout.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

TEST_CLASS(SageGridSelectionTests) {
public:
    TEST_METHOD(SelectOnly_ReplacesSelection) {
        SageGridSelection selection;
        selection.Reset(10);
        selection.Toggle(2);
        selection.SelectOnly(5);
        Assert::AreEqual(1, selection.GetSelectedCount());
        Assert::IsTrue(selection.IsSelected(5) == TRUE);
        Assert::IsTrue(selection.IsSelected(2) == FALSE);
    }

    TEST_METHOD(Toggle_AddsAndRemoves) {
        SageGridSelection selection;
        selection.Reset(10);
        selection.Toggle(1);
        selection.Toggle(3);
        selection.Toggle(1);
        Assert::AreEqual(1, selection.GetSelectedCount());
        Assert::AreEqual(3, selection.GetFirstSelectedRow());
    }

    TEST_METHOD(SelectRange_WorksBackwardAndKeepsAnchor) {
        SageGridSelection selection;
        selection.Reset(10);
        selection.SelectOnly(7);
        selection.SelectRange(selection.GetAnchorRow(), 4);
        Assert::AreEqual(4, selection.GetSelectedCount());
        Assert::AreEqual(7, selection.GetAnchorRow());
        std::vector<int> arrRows;
        selection.GetSelectedRows(arrRows);
        Assert::AreEqual(4, arrRows.front());
        Assert::AreEqual(7, arrRows.back());
    }

    TEST_METHOD(SelectRange_WithoutAnchorSelectsOneRow) {
        SageGridSelection selection;
        selection.Reset(10);
        selection.SelectRange(SAGE_GRID_NO_ROW, 6);
        Assert::AreEqual(1, selection.GetSelectedCount());
    }

    TEST_METHOD(Reset_ClearsAndIgnoresOutOfRange) {
        SageGridSelection selection;
        selection.Reset(100000);
        selection.SelectAll();
        Assert::AreEqual(100000, selection.GetSelectedCount());
        selection.Reset(3);
        selection.Toggle(5);
        Assert::AreEqual(0, selection.GetSelectedCount());
        Assert::AreEqual(SAGE_GRID_NO_ROW, selection.GetFirstSelectedRow());
    }
};

}
