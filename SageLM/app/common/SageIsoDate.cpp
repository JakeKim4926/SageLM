#include "pch.h"
#include "app/common/SageIsoDate.h"

namespace {

constexpr int SAGE_ISO_DATE_LENGTH = 10;
constexpr LPCWSTR SAGE_ISO_DATE_FORMAT = L"%04d-%02d-%02d";
constexpr int SAGE_ISO_DATE_YEAR_LENGTH = 4;
constexpr int SAGE_ISO_DATE_MONTH_START = 5;
constexpr int SAGE_ISO_DATE_DAY_START = 8;
constexpr int SAGE_ISO_DATE_PART_LENGTH = 2;
constexpr int SAGE_ISO_DATE_FIRST_SEPARATOR = 4;
constexpr int SAGE_ISO_DATE_SECOND_SEPARATOR = 7;
constexpr WCHAR SAGE_ISO_DATE_SEPARATOR = L'-';
constexpr int SAGE_ISO_DATE_MONTHS_PER_YEAR = 12;
constexpr int SAGE_ISO_DATE_FEBRUARY = 2;
constexpr int SAGE_ISO_DATE_LEAP_FEBRUARY_DAYS = 29;
constexpr int SAGE_ISO_DATE_LEAP_EVERY = 4;
constexpr int SAGE_ISO_DATE_LEAP_SKIP_EVERY = 100;
constexpr int SAGE_ISO_DATE_LEAP_KEEP_EVERY = 400;

const int g_arrDaysInMonth[SAGE_ISO_DATE_MONTHS_PER_YEAR] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

BOOL IsLeapYear(int nYear) {
    if (nYear % SAGE_ISO_DATE_LEAP_KEEP_EVERY == 0)
        return TRUE;
    if (nYear % SAGE_ISO_DATE_LEAP_SKIP_EVERY == 0)
        return FALSE;
    return (nYear % SAGE_ISO_DATE_LEAP_EVERY == 0) ? TRUE : FALSE;
}

int GetDaysInMonth(int nYear, int nMonth) {
    if (nMonth == SAGE_ISO_DATE_FEBRUARY && IsLeapYear(nYear))
        return SAGE_ISO_DATE_LEAP_FEBRUARY_DAYS;
    return g_arrDaysInMonth[nMonth - 1];
}

}

CString SageIsoDate::Today() {
    SYSTEMTIME now = {};
    ::GetLocalTime(&now);
    CString strToday;
    strToday.Format(SAGE_ISO_DATE_FORMAT, now.wYear, now.wMonth, now.wDay);
    return strToday;
}

BOOL SageIsoDate::IsValid(const CString& strDate) {
    if (strDate.GetLength() != SAGE_ISO_DATE_LENGTH)
        return FALSE;
    for (int i = 0; i < SAGE_ISO_DATE_LENGTH; ++i) {
        BOOL bSeparator = (i == SAGE_ISO_DATE_FIRST_SEPARATOR || i == SAGE_ISO_DATE_SECOND_SEPARATOR) ? TRUE : FALSE;
        if (bSeparator ? strDate[i] != SAGE_ISO_DATE_SEPARATOR : !iswdigit(strDate[i]))
            return FALSE;
    }
    int nYear = _wtoi(strDate.Left(SAGE_ISO_DATE_YEAR_LENGTH));
    int nMonth = _wtoi(strDate.Mid(SAGE_ISO_DATE_MONTH_START, SAGE_ISO_DATE_PART_LENGTH));
    int nDay = _wtoi(strDate.Mid(SAGE_ISO_DATE_DAY_START, SAGE_ISO_DATE_PART_LENGTH));
    if (nMonth < 1 || nMonth > SAGE_ISO_DATE_MONTHS_PER_YEAR || nDay < 1)
        return FALSE;
    return (nDay <= GetDaysInMonth(nYear, nMonth)) ? TRUE : FALSE;
}
