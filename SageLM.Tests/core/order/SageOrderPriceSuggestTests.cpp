#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/order/SageOrderPriceSuggest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

std::vector<CString> BuildNames() {
    std::vector<SageOrderPriceItemDto> arrItems(4);
    arrItems[0].strItemName = L"Gibco, 25200072, Trypsin-EDTA (0.25%), 100mL";
    arrItems[1].strItemName = L"Gibco, 25300054, Trypsin-EDTA (0.05%), 100mL";
    arrItems[2].strItemName = L"Corning, 430641U, Flask";
    arrItems[3].strItemName = L"GIBCO, 25200056, Trypsin-EDTA (0.25%), 500mL";
    std::vector<CString> arrNames;
    SageOrderPriceSuggest::BuildSearchNames(arrItems, arrNames);
    return arrNames;
}

}

TEST_CLASS(SageOrderPriceSuggestTests) {
public:
    TEST_METHOD(SplitTerms_R_OR_2_SplitsBySpaceAndCommaAndLowers) {
        std::vector<CString> arrTerms;
        SageOrderPriceSuggest::SplitTerms(L" Gibco,  2520 ", arrTerms);
        Assert::AreEqual(static_cast<size_t>(2), arrTerms.size());
        Assert::AreEqual(L"gibco", static_cast<LPCWSTR>(arrTerms[0]));
        Assert::AreEqual(L"2520", static_cast<LPCWSTR>(arrTerms[1]));
    }

    TEST_METHOD(FindMatches_R_OR_2_EveryTermAnywhereIgnoringCase) {
        std::vector<CString> arrNames = BuildNames();
        std::vector<CString> arrTerms;
        std::vector<int> arrMatches;
        SageOrderPriceSuggest::SplitTerms(L"2520 gibco", arrTerms);
        SageOrderPriceSuggest::FindMatches(arrNames, arrTerms, arrMatches);
        Assert::AreEqual(static_cast<size_t>(2), arrMatches.size());
        Assert::AreEqual(0, arrMatches[0]);
        Assert::AreEqual(3, arrMatches[1]);
    }

    TEST_METHOD(FindMatches_R_OR_2_MissingTermExcludes) {
        std::vector<CString> arrNames = BuildNames();
        std::vector<CString> arrTerms;
        std::vector<int> arrMatches;
        SageOrderPriceSuggest::SplitTerms(L"gibco 500ml", arrTerms);
        SageOrderPriceSuggest::FindMatches(arrNames, arrTerms, arrMatches);
        Assert::AreEqual(static_cast<size_t>(1), arrMatches.size());
        Assert::AreEqual(3, arrMatches[0]);
    }

    TEST_METHOD(FindMatches_BlankInputFindsNothing) {
        std::vector<CString> arrNames = BuildNames();
        std::vector<CString> arrTerms;
        std::vector<int> arrMatches;
        SageOrderPriceSuggest::SplitTerms(L" , ", arrTerms);
        SageOrderPriceSuggest::FindMatches(arrNames, arrTerms, arrMatches);
        Assert::IsTrue(arrTerms.empty());
        Assert::IsTrue(arrMatches.empty());
    }

    TEST_METHOD(BuildBoldMask_MarksEveryOccurrenceIgnoringCase) {
        std::vector<CString> arrTerms;
        std::vector<BOOL> arrBold;
        SageOrderPriceSuggest::SplitTerms(L"ab", arrTerms);
        SageOrderPriceSuggest::BuildBoldMask(L"xAbyab", arrTerms, arrBold);
        Assert::AreEqual(static_cast<size_t>(6), arrBold.size());
        Assert::IsTrue(arrBold[0] == FALSE && arrBold[1] == TRUE && arrBold[2] == TRUE);
        Assert::IsTrue(arrBold[3] == FALSE && arrBold[4] == TRUE && arrBold[5] == TRUE);
    }
};

}
