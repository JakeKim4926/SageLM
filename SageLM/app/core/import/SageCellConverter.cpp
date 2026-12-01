#include "pch.h"
#include "app/core/import/SageCellConverter.h"
#include "app/core/import/SageImportDefine.h"
#include "SageDefine.h"
#include <chrono>

namespace {

struct SageDecimalDigits
{
    BOOL bNegative;
    CString strDigits;
    int nPointPos;
};

BOOL IsDigitChar(wchar_t ch) {
    return ch >= L'0' && ch <= L'9';
}

int GetDigitValue(wchar_t ch) {
    return ch - L'0';
}

BOOL ParseExponent(const CString& strText, int nStart, int& nExponent) {
    int nPos = nStart;
    BOOL bNegative = FALSE;
    if (nPos < strText.GetLength() && (strText[nPos] == L'+' || strText[nPos] == L'-')) {
        bNegative = strText[nPos] == L'-';
        ++nPos;
    }
    if (nPos >= strText.GetLength())
        return FALSE;

    nExponent = 0;
    for (; nPos < strText.GetLength(); ++nPos) {
        if (!IsDigitChar(strText[nPos]))
            return FALSE;
        nExponent = nExponent * SAGE_DECIMAL_BASE + GetDigitValue(strText[nPos]);
        if (nExponent > SAGE_DECIMAL_MAX_EXPONENT)
            return FALSE;
    }
    if (bNegative)
        nExponent = -nExponent;
    return TRUE;
}

BOOL SplitDecimal(const CString& strText, SageDecimalDigits& outDigits) {
    int nPos = 0;
    int nLength = strText.GetLength();
    outDigits.bNegative = FALSE;
    outDigits.strDigits.Empty();
    outDigits.nPointPos = 0;

    if (nPos < nLength && (strText[nPos] == L'+' || strText[nPos] == L'-')) {
        outDigits.bNegative = strText[nPos] == L'-';
        ++nPos;
    }

    BOOL bSeenPoint = FALSE;
    BOOL bSeenDigit = FALSE;
    for (; nPos < nLength; ++nPos) {
        wchar_t ch = strText[nPos];
        if (IsDigitChar(ch)) {
            outDigits.strDigits += ch;
            if (!bSeenPoint)
                ++outDigits.nPointPos;
            bSeenDigit = TRUE;
            continue;
        }
        if (ch == L'.' && !bSeenPoint) {
            bSeenPoint = TRUE;
            continue;
        }
        break;
    }
    if (!bSeenDigit)
        return FALSE;

    if (nPos < nLength) {
        if (strText[nPos] != L'e' && strText[nPos] != L'E')
            return FALSE;
        int nExponent = 0;
        if (!ParseExponent(strText, nPos + 1, nExponent))
            return FALSE;
        outDigits.nPointPos += nExponent;
    }

    while (!outDigits.strDigits.IsEmpty() && outDigits.strDigits[0] == L'0') {
        outDigits.strDigits.Delete(0);
        --outDigits.nPointPos;
    }
    outDigits.strDigits.TrimRight(L'0');
    return TRUE;
}

BOOL ParseWholeNumber(const CString& strText, __int64& nWhole) {
    __int64 nCents = 0;
    BOOL bExact = FALSE;
    if (!SageCellConverter::ParseDecimalToCents(strText, nCents, bExact))
        return FALSE;
    if (!bExact || nCents % SAGE_MONEY_UNITS_PER_WON != 0)
        return FALSE;
    nWhole = nCents / SAGE_MONEY_UNITS_PER_WON;
    return TRUE;
}

void ConvertTypedValue(const CString& strText, SageFieldType nType, SageFieldValue& outValue) {
    if (nType == SAGE_FIELD_MONEY) {
        BOOL bExact = FALSE;
        if (!SageCellConverter::ParseDecimalToCents(strText, outValue.nNumber, bExact)) {
            outValue.strRaw = strText;
            return;
        }
        outValue.bHasValue = TRUE;
        if (!bExact)
            outValue.strRaw = strText;
        return;
    }

    __int64 nWhole = 0;
    if (!ParseWholeNumber(strText, nWhole)) {
        outValue.strRaw = strText;
        return;
    }
    if (nType == SAGE_FIELD_INTEGER) {
        outValue.bHasValue = TRUE;
        outValue.nNumber = nWhole;
        return;
    }
    if (!SageCellConverter::ConvertExcelSerialToIsoDate(nWhole, outValue.strText)) {
        outValue.strRaw = strText;
        return;
    }
    outValue.bHasValue = TRUE;
    outValue.nNumber = nWhole;
}

}

namespace SageCellConverter {

CString TrimImportText(const CString& strText) {
    CString strTrimmed = strText;
    strTrimmed.Trim(SAGE_IMPORT_TRIM_CHARS);
    return strTrimmed;
}

BOOL IsBlankCell(const SageImportCell& cell) {
    if (cell.nKind == SAGE_CELL_BLANK)
        return TRUE;
    return TrimImportText(cell.strText).IsEmpty();
}

BOOL ParseDecimalToCents(const CString& strText, __int64& nCents, BOOL& bExact) {
    SageDecimalDigits digits;
    if (!SplitDecimal(TrimImportText(strText), digits))
        return FALSE;

    int nDigitCount = digits.strDigits.GetLength();
    if (nDigitCount == 0) {
        nCents = 0;
        bExact = TRUE;
        return TRUE;
    }

    int nKeep = digits.nPointPos + SAGE_MONEY_FRACTION_DIGITS;
    if (nKeep > SAGE_DECIMAL_MAX_DIGITS)
        return FALSE;

    __int64 nValue = 0;
    for (int i = 0; i < nKeep; ++i) {
        int nDigit = (i < nDigitCount) ? GetDigitValue(digits.strDigits[i]) : 0;
        nValue = nValue * SAGE_DECIMAL_BASE + nDigit;
    }

    int nRoundDigit = (nKeep >= 0 && nKeep < nDigitCount) ? GetDigitValue(digits.strDigits[nKeep]) : 0;
    if (nRoundDigit >= SAGE_ROUND_HALF_DIGIT)
        ++nValue;

    bExact = nDigitCount <= nKeep;
    nCents = digits.bNegative ? -nValue : nValue;
    return TRUE;
}

BOOL ConvertExcelSerialToIsoDate(__int64 nSerial, CString& strIsoDate) {
    if (nSerial < SAGE_EXCEL_SERIAL_MIN || nSerial > SAGE_EXCEL_SERIAL_MAX)
        return FALSE;
    if (nSerial == SAGE_EXCEL_SERIAL_FAKE_LEAP_DAY)
        return FALSE;

    int nEpochDay = (nSerial < SAGE_EXCEL_SERIAL_FAKE_LEAP_DAY)
        ? SAGE_EXCEL_EPOCH_DAY_BEFORE_LEAP
        : SAGE_EXCEL_EPOCH_DAY_AFTER_LEAP;
    std::chrono::year_month_day epoch{
        std::chrono::year{ SAGE_EXCEL_EPOCH_YEAR },
        std::chrono::month{ SAGE_EXCEL_EPOCH_MONTH },
        std::chrono::day{ static_cast<unsigned>(nEpochDay) } };
    std::chrono::year_month_day date{
        std::chrono::sys_days{ epoch } + std::chrono::days{ static_cast<int>(nSerial) } };

    int nYear = static_cast<int>(date.year());
    int nMonth = static_cast<int>(static_cast<unsigned>(date.month()));
    int nDay = static_cast<int>(static_cast<unsigned>(date.day()));
    strIsoDate.Format(SAGE_ISO_DATE_FORMAT, nYear, nMonth, nDay);
    return TRUE;
}

void ConvertCell(const SageImportCell& cell, SageFieldType nType, SageFieldValue& outValue) {
    outValue = SageFieldValue();
    if (IsBlankCell(cell))
        return;

    if (nType == SAGE_FIELD_TEXT) {
        outValue.bHasValue = TRUE;
        outValue.strText = cell.strText;
        return;
    }

    if (nType == SAGE_FIELD_NAME) {
        outValue.bHasValue = TRUE;
        outValue.strText = TrimImportText(cell.strText);
        return;
    }

    if (cell.nKind == SAGE_CELL_ERROR) {
        outValue.strRaw = cell.strText;
        return;
    }
    ConvertTypedValue(cell.strText, nType, outValue);
}

}
