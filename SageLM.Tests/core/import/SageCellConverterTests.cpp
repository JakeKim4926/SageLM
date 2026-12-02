#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/import/SageCellConverter.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

TEST_CLASS(SageCellConverterTests) {
public:
    TEST_METHOD(ParseDecimalToCents_HalfWonVat_KeepsCentsExactly) {
        __int64 nCents = 0;
        BOOL bExact = FALSE;
        Assert::IsTrue(SageCellConverter::ParseDecimalToCents(L"5154.5", nCents, bExact) == TRUE);
        Assert::AreEqual(515450LL, nCents);
        Assert::IsTrue(bExact == TRUE);
    }

    TEST_METHOD(ParseDecimalToCents_WholeWon_ScalesByHundred) {
        __int64 nCents = 0;
        BOOL bExact = FALSE;
        Assert::IsTrue(SageCellConverter::ParseDecimalToCents(L"17771274895", nCents, bExact) == TRUE);
        Assert::AreEqual(1777127489500LL, nCents);
        Assert::IsTrue(bExact == TRUE);
    }

    TEST_METHOD(ParseDecimalToCents_RepeatingFraction_RoundsAndMarksInexact) {
        __int64 nCents = 0;
        BOOL bExact = TRUE;
        Assert::IsTrue(SageCellConverter::ParseDecimalToCents(L"23333.3333333333", nCents, bExact) == TRUE);
        Assert::AreEqual(2333333LL, nCents);
        Assert::IsTrue(bExact == FALSE);
    }

    TEST_METHOD(ParseDecimalToCents_HalfCent_RoundsAwayFromZero) {
        __int64 nCents = 0;
        BOOL bExact = TRUE;
        Assert::IsTrue(SageCellConverter::ParseDecimalToCents(L"69999.995", nCents, bExact) == TRUE);
        Assert::AreEqual(7000000LL, nCents);
        Assert::IsTrue(SageCellConverter::ParseDecimalToCents(L"-0.005", nCents, bExact) == TRUE);
        Assert::AreEqual(-1LL, nCents);
    }

    TEST_METHOD(ParseDecimalToCents_Exponent_ShiftsDecimalPoint) {
        __int64 nCents = 0;
        BOOL bExact = FALSE;
        Assert::IsTrue(SageCellConverter::ParseDecimalToCents(L"1.5E+3", nCents, bExact) == TRUE);
        Assert::AreEqual(150000LL, nCents);
        Assert::IsTrue(bExact == TRUE);
        Assert::IsTrue(SageCellConverter::ParseDecimalToCents(L"2.27373675443232E-13", nCents, bExact) == TRUE);
        Assert::AreEqual(0LL, nCents);
        Assert::IsTrue(bExact == FALSE);
    }

    TEST_METHOD(ParseDecimalToCents_NotANumber_Fails) {
        __int64 nCents = 0;
        BOOL bExact = FALSE;
        Assert::IsFalse(SageCellConverter::ParseDecimalToCents(L"처리", nCents, bExact) == TRUE);
        Assert::IsFalse(SageCellConverter::ParseDecimalToCents(L"", nCents, bExact) == TRUE);
        Assert::IsFalse(SageCellConverter::ParseDecimalToCents(L"12a", nCents, bExact) == TRUE);
        Assert::IsFalse(SageCellConverter::ParseDecimalToCents(L"1e20", nCents, bExact) == TRUE);
    }

    TEST_METHOD(ConvertExcelSerialToIsoDate_LedgerSerial_MatchesOrderNumberDate) {
        CString strDate;
        Assert::IsTrue(SageCellConverter::ConvertExcelSerialToIsoDate(44566, strDate) == TRUE);
        Assert::AreEqual(L"2022-01-05", (LPCWSTR)strDate);
    }

    TEST_METHOD(ConvertExcelSerialToIsoDate_AroundFakeLeapDay_SkipsIt) {
        CString strDate;
        Assert::IsTrue(SageCellConverter::ConvertExcelSerialToIsoDate(59, strDate) == TRUE);
        Assert::AreEqual(L"1900-02-28", (LPCWSTR)strDate);
        Assert::IsTrue(SageCellConverter::ConvertExcelSerialToIsoDate(61, strDate) == TRUE);
        Assert::AreEqual(L"1900-03-01", (LPCWSTR)strDate);
        Assert::IsFalse(SageCellConverter::ConvertExcelSerialToIsoDate(60, strDate) == TRUE);
        Assert::IsFalse(SageCellConverter::ConvertExcelSerialToIsoDate(0, strDate) == TRUE);
    }

    TEST_METHOD(ConvertCell_R_IM_3_WordInNumberColumn_PreservesRaw) {
        SageFieldValue value;
        SageCellConverter::ConvertCell(SageImportCell(SAGE_CELL_TEXT, L"처리"), SAGE_FIELD_INTEGER, value);
        Assert::IsFalse(value.bHasValue == TRUE);
        Assert::AreEqual(L"처리", (LPCWSTR)value.strRaw);
    }

    TEST_METHOD(ConvertCell_R_IM_3_ErrorInMoneyColumn_PreservesRaw) {
        SageFieldValue value;
        SageCellConverter::ConvertCell(SageImportCell(SAGE_CELL_ERROR, L"#VALUE!"), SAGE_FIELD_MONEY, value);
        Assert::IsFalse(value.bHasValue == TRUE);
        Assert::AreEqual(L"#VALUE!", (LPCWSTR)value.strRaw);
    }

    TEST_METHOD(ConvertCell_R_IM_3_InexactMoney_KeepsRoundedValueAndRaw) {
        SageFieldValue value;
        SageCellConverter::ConvertCell(SageImportCell(SAGE_CELL_NUMBER, L"23333.3333333333"), SAGE_FIELD_MONEY, value);
        Assert::IsTrue(value.bHasValue == TRUE);
        Assert::AreEqual(2333333LL, value.nNumber);
        Assert::AreEqual(L"23333.3333333333", (LPCWSTR)value.strRaw);
    }

    TEST_METHOD(ConvertCell_FractionInIntegerColumn_PreservesRaw) {
        SageFieldValue value;
        SageCellConverter::ConvertCell(SageImportCell(SAGE_CELL_NUMBER, L"1.5"), SAGE_FIELD_INTEGER, value);
        Assert::IsFalse(value.bHasValue == TRUE);
        Assert::AreEqual(L"1.5", (LPCWSTR)value.strRaw);
    }

    TEST_METHOD(ConvertCell_DateSerial_StoresIsoDateWithoutRaw) {
        SageFieldValue value;
        SageCellConverter::ConvertCell(SageImportCell(SAGE_CELL_NUMBER, L"44566"), SAGE_FIELD_DATE, value);
        Assert::IsTrue(value.bHasValue == TRUE);
        Assert::AreEqual(L"2022-01-05", (LPCWSTR)value.strText);
        Assert::IsTrue(value.strRaw.IsEmpty() == TRUE);
    }

    TEST_METHOD(ConvertCell_NumberInTextColumn_KeepsText) {
        SageFieldValue value;
        SageCellConverter::ConvertCell(SageImportCell(SAGE_CELL_NUMBER, L"45280"), SAGE_FIELD_TEXT, value);
        Assert::IsTrue(value.bHasValue == TRUE);
        Assert::AreEqual(L"45280", (LPCWSTR)value.strText);
        Assert::IsTrue(value.strRaw.IsEmpty() == TRUE);
    }

    TEST_METHOD(ConvertCell_R_IM_8_NameColumnTrimsSpacesAndNewlines) {
        SageFieldValue value;
        SageCellConverter::ConvertCell(SageImportCell(SAGE_CELL_TEXT, L" 고대구로병원\r\n"), SAGE_FIELD_NAME, value);
        Assert::IsTrue(value.bHasValue == TRUE);
        Assert::AreEqual(L"고대구로병원", (LPCWSTR)value.strText);
        SageCellConverter::ConvertCell(SageImportCell(SAGE_CELL_TEXT, L" 고려대 "), SAGE_FIELD_TEXT, value);
        Assert::AreEqual(L" 고려대 ", (LPCWSTR)value.strText);
    }

    TEST_METHOD(ConvertCell_WhitespaceOnly_IsBlank) {
        SageFieldValue value;
        SageCellConverter::ConvertCell(SageImportCell(SAGE_CELL_TEXT, L" \r\n"), SAGE_FIELD_TEXT, value);
        Assert::IsFalse(value.bHasValue == TRUE);
        Assert::IsTrue(value.strRaw.IsEmpty() == TRUE);
    }
};

}
