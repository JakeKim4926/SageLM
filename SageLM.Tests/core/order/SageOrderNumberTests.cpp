#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/order/SageOrderNumber.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

TEST_CLASS(SageOrderNumberTests) {
public:
    TEST_METHOD(BuildDateCode_R_OR_4_TakesYyMmDd) {
        Assert::AreEqual(L"260904", static_cast<LPCWSTR>(SageOrderNumber::BuildDateCode(L"2026-09-04")));
        Assert::IsTrue(SageOrderNumber::BuildDateCode(L"9/4").IsEmpty() == TRUE);
    }

    TEST_METHOD(NextSerial_R_OR_4_StartsAtA) {
        std::set<CString> setUsed;
        Assert::AreEqual(L"A", static_cast<LPCWSTR>(SageOrderNumber::NextSerial(setUsed)));
        setUsed.insert(L"A");
        setUsed.insert(L"B");
        Assert::AreEqual(L"C", static_cast<LPCWSTR>(SageOrderNumber::NextSerial(setUsed)));
    }

    TEST_METHOD(NextSerial_Q_4_AfterZComesLowercaseThenNumber) {
        std::set<CString> setUsed;
        CString strUpper = L"ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        for (int i = 0; i < strUpper.GetLength(); ++i)
            setUsed.insert(CString(strUpper[i]));
        Assert::AreEqual(L"a", static_cast<LPCWSTR>(SageOrderNumber::NextSerial(setUsed)));
        CString strLower = L"abcdefghijklmnopqrstuvwxyz";
        for (int i = 0; i < strLower.GetLength(); ++i)
            setUsed.insert(CString(strLower[i]));
        Assert::AreEqual(L"1", static_cast<LPCWSTR>(SageOrderNumber::NextSerial(setUsed)));
        setUsed.insert(L"1");
        Assert::AreEqual(L"2", static_cast<LPCWSTR>(SageOrderNumber::NextSerial(setUsed)));
    }

    TEST_METHOD(NextSerial_Q_4_LowercaseIsDifferentFromUppercase) {
        std::set<CString> setUsed;
        setUsed.insert(L"a");
        Assert::AreEqual(L"A", static_cast<LPCWSTR>(SageOrderNumber::NextSerial(setUsed)));
    }

    TEST_METHOD(FindSerial_ReadsExistingNumbers) {
        CString strSerial;
        Assert::IsTrue(SageOrderNumber::FindSerial(L"LM260331a-06", L"260331", strSerial) == TRUE);
        Assert::AreEqual(L"a", static_cast<LPCWSTR>(strSerial));
        Assert::IsTrue(SageOrderNumber::FindSerial(L"LM2604012-01", L"260401", strSerial) == TRUE);
        Assert::AreEqual(L"2", static_cast<LPCWSTR>(strSerial));
        Assert::IsFalse(SageOrderNumber::FindSerial(L"LM260402A-01", L"260401", strSerial) == TRUE);
    }

    TEST_METHOD(BuildItemNumber_R_OR_4_TwoDigitIndex) {
        CString strPrefix = SageOrderNumber::BuildPrefix(L"260904", L"A");
        Assert::AreEqual(L"LM260904A", static_cast<LPCWSTR>(strPrefix));
        Assert::AreEqual(L"LM260904A-01", static_cast<LPCWSTR>(SageOrderNumber::BuildItemNumber(strPrefix, 0)));
        Assert::AreEqual(L"LM260904A-12", static_cast<LPCWSTR>(SageOrderNumber::BuildItemNumber(strPrefix, 11)));
    }
};

}
