#include "pch.h"
#include "CppUnitTest.h"
#include "app/common/SageNumberFormat.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

TEST_CLASS(SageNumberFormatTests) {
public:
    TEST_METHOD(FormatPrice_InsertsThousandSeparators) {
        Assert::AreEqual(L"2,951,300", (LPCWSTR)FormatPrice(2951300));
    }

    TEST_METHOD(FormatPrice_LeavesSmallNumbersAlone) {
        Assert::AreEqual(L"900", (LPCWSTR)FormatPrice(900));
    }

    TEST_METHOD(PriceTextToInt_IgnoresSeparatorsAndSpaces) {
        Assert::AreEqual(2683000, PriceTextToInt(L" 2,683,000 "));
    }

    TEST_METHOD(PriceTextToInt_EmptyTextIsZero) {
        Assert::AreEqual(0, PriceTextToInt(L""));
    }
};

}
