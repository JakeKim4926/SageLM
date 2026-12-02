#include "pch.h"
#include "app/infra/office/SageExcelApp.h"
#include "app/infra/office/SageComObject.h"
#include "app/infra/office/SageOfficeDefine.h"

namespace {

constexpr int SAGE_EXCEL_SINGLE_ARG_COUNT = 1;
constexpr double SAGE_EXCEL_MONEY_UNITS_PER_WON = static_cast<double>(SAGE_MONEY_UNITS_PER_WON);

enum SageExcelSaveAsArg
{
    SAGE_EXCEL_SAVE_AS_ARG_FILENAME,
    SAGE_EXCEL_SAVE_AS_ARG_FORMAT,
    SAGE_EXCEL_SAVE_AS_ARG_COUNT
};

BOOL PutCell(SageComObject& sheet, LPCWSTR pszColumn, int nRow, const VARIANT& value, CString& strError) {
    SageComObject range;
    if (!SageExcelApp::GetRange(sheet, SageExcelApp::BuildCellAddress(pszColumn, nRow), range, strError))
        return FALSE;
    return range.PutValue(SAGE_EXCEL_PROP_VALUE2, value, strError);
}

}

BOOL SageExcelApp::OpenWorkbook(SageComObject& excel, const CString& strPath, SageComObject& outWorkbook, CString& strError) {
    SageComObject workbooks;
    if (!excel.GetChild(SAGE_EXCEL_PROP_WORKBOOKS, NULL, 0, workbooks, strError))
        return FALSE;

    VARIANT args[SAGE_EXCEL_OPEN_ARG_COUNT];
    for (int i = 0; i < SAGE_EXCEL_OPEN_ARG_COUNT; ++i)
        ::VariantInit(&args[i]);
    args[SAGE_EXCEL_OPEN_ARG_FILENAME].vt = VT_BSTR;
    args[SAGE_EXCEL_OPEN_ARG_FILENAME].bstrVal = ::SysAllocString(strPath);
    args[SAGE_EXCEL_OPEN_ARG_UPDATE_LINKS].vt = VT_I4;
    args[SAGE_EXCEL_OPEN_ARG_UPDATE_LINKS].lVal = SAGE_EXCEL_UPDATE_LINKS_NEVER;
    args[SAGE_EXCEL_OPEN_ARG_READ_ONLY].vt = VT_BOOL;
    args[SAGE_EXCEL_OPEN_ARG_READ_ONLY].boolVal = VARIANT_TRUE;

    BOOL bOpened = workbooks.GetChild(SAGE_EXCEL_METHOD_OPEN, args, SAGE_EXCEL_OPEN_ARG_COUNT, outWorkbook, strError);
    for (int i = 0; i < SAGE_EXCEL_OPEN_ARG_COUNT; ++i)
        ::VariantClear(&args[i]);
    return bOpened;
}

void SageExcelApp::CloseWorkbook(SageComObject& workbook) {
    VARIANT saveChanges;
    ::VariantInit(&saveChanges);
    saveChanges.vt = VT_BOOL;
    saveChanges.boolVal = VARIANT_FALSE;
    VARIANT result;
    ::VariantInit(&result);
    CString strIgnoredError;
    workbook.CallMethod(SAGE_EXCEL_METHOD_CLOSE, &saveChanges, SAGE_EXCEL_SINGLE_ARG_COUNT, result, strIgnoredError);
    ::VariantClear(&result);
}

void SageExcelApp::QuitExcel(SageComObject& excel) {
    VARIANT result;
    ::VariantInit(&result);
    CString strIgnoredError;
    excel.CallMethod(SAGE_EXCEL_METHOD_QUIT, NULL, 0, result, strIgnoredError);
    ::VariantClear(&result);
}

void SageExcelApp::ApplyQuietMode(SageComObject& excel) {
    CString strIgnoredError;
    excel.PutBool(SAGE_EXCEL_PROP_DISPLAY_ALERTS, FALSE, strIgnoredError);
    excel.PutBool(SAGE_EXCEL_PROP_SCREEN_UPDATING, FALSE, strIgnoredError);
    excel.PutBool(SAGE_EXCEL_PROP_ASK_TO_UPDATE_LINKS, FALSE, strIgnoredError);
    excel.PutBool(SAGE_EXCEL_PROP_ENABLE_EVENTS, FALSE, strIgnoredError);
}

BOOL SageExcelApp::GetRange(SageComObject& sheet, const CString& strAddress, SageComObject& outRange, CString& strError) {
    VARIANT addressArg;
    ::VariantInit(&addressArg);
    addressArg.vt = VT_BSTR;
    addressArg.bstrVal = ::SysAllocString(strAddress);
    BOOL bFound = sheet.GetChild(SAGE_EXCEL_PROP_RANGE, &addressArg, SAGE_EXCEL_SINGLE_ARG_COUNT, outRange, strError);
    ::VariantClear(&addressArg);
    return bFound;
}

CString SageExcelApp::BuildCellAddress(LPCWSTR pszColumn, int nRow) {
    CString strAddress;
    strAddress.Format(SAGE_EXCEL_CELL_ADDRESS_FORMAT, pszColumn, nRow);
    return strAddress;
}

CString SageExcelApp::BuildColumnLetters(int nColumnNumber) {
    CString strLetters;
    int nRemaining = nColumnNumber;
    while (nRemaining > 0) {
        int nDigit = (nRemaining - 1) % SAGE_EXCEL_ALPHABET_SIZE;
        strLetters.Insert(0, static_cast<wchar_t>(SAGE_EXCEL_FIRST_COLUMN_LETTER + nDigit));
        nRemaining = (nRemaining - 1) / SAGE_EXCEL_ALPHABET_SIZE;
    }
    return strLetters;
}

BOOL SageExcelApp::PutText(SageComObject& sheet, LPCWSTR pszColumn, int nRow, const CString& strText, CString& strError) {
    VARIANT value;
    ::VariantInit(&value);
    value.vt = VT_BSTR;
    value.bstrVal = ::SysAllocString(strText);
    BOOL bPut = PutCell(sheet, pszColumn, nRow, value, strError);
    ::VariantClear(&value);
    return bPut;
}

BOOL SageExcelApp::PutNumber(SageComObject& sheet, LPCWSTR pszColumn, int nRow, double dNumber, CString& strError) {
    VARIANT value;
    ::VariantInit(&value);
    value.vt = VT_R8;
    value.dblVal = dNumber;
    return PutCell(sheet, pszColumn, nRow, value, strError);
}

BOOL SageExcelApp::PutMoney(SageComObject& sheet, LPCWSTR pszColumn, int nRow, SageMoney nMoney, CString& strError) {
    return PutNumber(sheet, pszColumn, nRow, static_cast<double>(nMoney) / SAGE_EXCEL_MONEY_UNITS_PER_WON, strError);
}

BOOL SageExcelApp::SaveWorkbookAsXls(SageComObject& workbook, const CString& strOutputPath, CString& strError) {
    return SaveWorkbookAs(workbook, strOutputPath, SAGE_EXCEL_FILE_FORMAT_XLS, strError);
}

BOOL SageExcelApp::SaveWorkbookAs(SageComObject& workbook, const CString& strOutputPath, int nFileFormat, CString& strError) {
    VARIANT args[SAGE_EXCEL_SAVE_AS_ARG_COUNT];
    for (int i = 0; i < SAGE_EXCEL_SAVE_AS_ARG_COUNT; ++i)
        ::VariantInit(&args[i]);
    args[SAGE_EXCEL_SAVE_AS_ARG_FILENAME].vt = VT_BSTR;
    args[SAGE_EXCEL_SAVE_AS_ARG_FILENAME].bstrVal = ::SysAllocString(strOutputPath);
    args[SAGE_EXCEL_SAVE_AS_ARG_FORMAT].vt = VT_I4;
    args[SAGE_EXCEL_SAVE_AS_ARG_FORMAT].lVal = nFileFormat;
    VARIANT result;
    ::VariantInit(&result);
    BOOL bSaved = workbook.CallMethod(SAGE_EXCEL_METHOD_SAVE_AS, args, SAGE_EXCEL_SAVE_AS_ARG_COUNT, result, strError);
    ::VariantClear(&result);
    for (int i = 0; i < SAGE_EXCEL_SAVE_AS_ARG_COUNT; ++i)
        ::VariantClear(&args[i]);
    return bSaved;
}
