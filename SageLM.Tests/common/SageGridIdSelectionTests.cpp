#include "pch.h"
#include "CppUnitTest.h"
#include "app/common/SageGridIdSelection.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

TEST_CLASS(SageGridIdSelectionTests) {
public:
    TEST_METHOD(CollectIds_MapsSelectedRowsToIds) {
        std::vector<__int64> arrRowIds = { 30, 10, 20 };
        std::vector<int> arrRows = { 0, 2, 7 };
        std::vector<__int64> arrIds;
        SageGridIdSelection::CollectIds(arrRowIds, arrRows, arrIds);
        Assert::AreEqual(static_cast<size_t>(2), arrIds.size());
        Assert::AreEqual(30LL, arrIds[0]);
        Assert::AreEqual(20LL, arrIds[1]);
    }

    TEST_METHOD(FindRows_R_RC_2_KeepsSelectionAfterRequeryReorders) {
        std::vector<__int64> arrRowIds = { 20, 40, 10, 30 };
        std::set<__int64> setIds = { 10, 30, 99 };
        std::vector<int> arrRows;
        SageGridIdSelection::FindRows(arrRowIds, setIds, arrRows);
        Assert::AreEqual(static_cast<size_t>(2), arrRows.size());
        Assert::AreEqual(2, arrRows[0]);
        Assert::AreEqual(3, arrRows[1]);
    }

    TEST_METHOD(FindRows_NoIds_NoRows) {
        std::vector<__int64> arrRowIds = { 1, 2 };
        std::set<__int64> setIds;
        std::vector<int> arrRows;
        SageGridIdSelection::FindRows(arrRowIds, setIds, arrRows);
        Assert::IsTrue(arrRows.empty());
    }
};

}
