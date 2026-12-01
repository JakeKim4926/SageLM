#include "pch.h"
#include "app/infra/office/SageExcelApp.h"
#include "app/infra/office/SageComObject.h"
#include "app/infra/office/SageOfficeDefine.h"

namespace {

constexpr int SAGE_EXCEL_SINGLE_ARG_COUNT = 1;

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
