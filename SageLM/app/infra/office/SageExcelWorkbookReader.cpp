#include "pch.h"
#include "app/infra/office/SageExcelWorkbookReader.h"
#include "app/infra/office/SageComObject.h"
#include "app/infra/office/SageOfficeDefine.h"

namespace {

constexpr int SAGE_COM_SINGLE_ARG_COUNT = 1;

struct SageExcelErrorText
{
    WORD wCode;
    LPCWSTR pszText;
};

const SageExcelErrorText g_excelErrors[] = {
    { SAGE_EXCEL_ERROR_NULL, SAGE_EXCEL_ERROR_TEXT_NULL },
    { SAGE_EXCEL_ERROR_DIV0, SAGE_EXCEL_ERROR_TEXT_DIV0 },
    { SAGE_EXCEL_ERROR_VALUE, SAGE_EXCEL_ERROR_TEXT_VALUE },
    { SAGE_EXCEL_ERROR_REF, SAGE_EXCEL_ERROR_TEXT_REF },
    { SAGE_EXCEL_ERROR_NAME, SAGE_EXCEL_ERROR_TEXT_NAME },
    { SAGE_EXCEL_ERROR_NUM, SAGE_EXCEL_ERROR_TEXT_NUM },
    { SAGE_EXCEL_ERROR_NA, SAGE_EXCEL_ERROR_TEXT_NA }
};

constexpr int SAGE_EXCEL_ERROR_COUNT = sizeof(g_excelErrors) / sizeof(g_excelErrors[0]);

CString FormatExcelError(SCODE scode) {
    WORD wCode = LOWORD(scode);
    for (int i = 0; i < SAGE_EXCEL_ERROR_COUNT; ++i) {
        if (g_excelErrors[i].wCode == wCode)
            return g_excelErrors[i].pszText;
    }
    CString strText;
    strText.Format(SAGE_EXCEL_ERROR_TEXT_UNKNOWN_FORMAT, static_cast<unsigned int>(wCode));
    return strText;
}

CString FormatExcelNumber(double dValue, _locale_t numberLocale) {
    wchar_t szBuffer[SAGE_EXCEL_NUMBER_BUFFER_SIZE];
    _snwprintf_s_l(szBuffer, SAGE_EXCEL_NUMBER_BUFFER_SIZE, _TRUNCATE, SAGE_EXCEL_NUMBER_FORMAT, numberLocale, dValue);
    return CString(szBuffer);
}

void ConvertVariantCell(const VARIANT& value, _locale_t numberLocale, SageImportCell& outCell) {
    outCell = SageImportCell();
    switch (value.vt) {
    case VT_EMPTY:
    case VT_NULL:
        return;
    case VT_R8:
        outCell = SageImportCell(SAGE_CELL_NUMBER, FormatExcelNumber(value.dblVal, numberLocale));
        return;
    case VT_BSTR:
        if (value.bstrVal != NULL && ::SysStringLen(value.bstrVal) > 0)
            outCell = SageImportCell(SAGE_CELL_TEXT, CString(value.bstrVal));
        return;
    case VT_ERROR:
        outCell = SageImportCell(SAGE_CELL_ERROR, FormatExcelError(value.scode));
        return;
    case VT_BOOL:
        outCell = SageImportCell(SAGE_CELL_TEXT,
            value.boolVal == VARIANT_FALSE ? SAGE_EXCEL_BOOL_FALSE_TEXT : SAGE_EXCEL_BOOL_TRUE_TEXT);
        return;
    default:
        break;
    }

    VARIANT number;
    ::VariantInit(&number);
    if (SUCCEEDED(::VariantChangeType(&number, const_cast<VARIANT*>(&value), 0, VT_R8)))
        outCell = SageImportCell(SAGE_CELL_NUMBER, FormatExcelNumber(number.dblVal, numberLocale));
    ::VariantClear(&number);
}

CString BuildColumnLetters(int nColumnCount) {
    CString strLetters;
    int nRemaining = nColumnCount;
    while (nRemaining > 0) {
        int nDigit = (nRemaining - 1) % SAGE_EXCEL_ALPHABET_SIZE;
        strLetters.Insert(0, static_cast<wchar_t>(SAGE_EXCEL_FIRST_COLUMN_LETTER + nDigit));
        nRemaining = (nRemaining - 1) / SAGE_EXCEL_ALPHABET_SIZE;
    }
    return strLetters;
}

BOOL GetLastUsedRow(SageComObject& sheet, int& nLastRow, CString& strError) {
    SageComObject usedRange;
    SageComObject usedRows;
    int nTopRow = 0;
    int nRowCount = 0;
    if (!sheet.GetChild(SAGE_EXCEL_PROP_USED_RANGE, NULL, 0, usedRange, strError) ||
        !usedRange.GetInt(SAGE_EXCEL_PROP_ROW, nTopRow, strError) ||
        !usedRange.GetChild(SAGE_EXCEL_PROP_ROWS, NULL, 0, usedRows, strError) ||
        !usedRows.GetInt(SAGE_EXCEL_PROP_COUNT, nRowCount, strError))
        return FALSE;
    nLastRow = nTopRow + nRowCount - 1;
    return TRUE;
}

BOOL CopyValueArray(
    const VARIANT& value,
    const SageSheetReadRequest& request,
    std::vector<SageImportRow>& outRows,
    CString& strError) {
    _locale_t numberLocale = _create_locale(LC_NUMERIC, SAGE_EXCEL_NUMBER_LOCALE);
    if ((value.vt & VT_ARRAY) == 0) {
        outRows.resize(1);
        outRows[0].nSourceRow = request.nFirstRow;
        outRows[0].arrCells.resize(1);
        ConvertVariantCell(value, numberLocale, outRows[0].arrCells[0]);
        _free_locale(numberLocale);
        return TRUE;
    }

    SAFEARRAY* pArray = value.parray;
    LONG nRowLower = 0;
    LONG nRowUpper = 0;
    LONG nColumnLower = 0;
    LONG nColumnUpper = 0;
    VARIANT* pData = NULL;
    if (pArray == NULL || ::SafeArrayGetDim(pArray) != SAGE_EXCEL_ARRAY_DIMENSIONS ||
        FAILED(::SafeArrayGetLBound(pArray, SAGE_EXCEL_ARRAY_ROW_DIMENSION, &nRowLower)) ||
        FAILED(::SafeArrayGetUBound(pArray, SAGE_EXCEL_ARRAY_ROW_DIMENSION, &nRowUpper)) ||
        FAILED(::SafeArrayGetLBound(pArray, SAGE_EXCEL_ARRAY_COLUMN_DIMENSION, &nColumnLower)) ||
        FAILED(::SafeArrayGetUBound(pArray, SAGE_EXCEL_ARRAY_COLUMN_DIMENSION, &nColumnUpper)) ||
        FAILED(::SafeArrayAccessData(pArray, reinterpret_cast<void**>(&pData)))) {
        _free_locale(numberLocale);
        strError.Format(SAGE_UI_COM_UNEXPECTED_RESULT_FORMAT, SAGE_EXCEL_PROP_VALUE2);
        return FALSE;
    }

    size_t nRowCount = static_cast<size_t>(nRowUpper - nRowLower + 1);
    size_t nColumnCount = static_cast<size_t>(nColumnUpper - nColumnLower + 1);
    outRows.resize(nRowCount);
    for (size_t nRow = 0; nRow < nRowCount; ++nRow) {
        SageImportRow& row = outRows[nRow];
        row.nSourceRow = request.nFirstRow + static_cast<int>(nRow);
        row.arrCells.resize(nColumnCount);
        for (size_t nColumn = 0; nColumn < nColumnCount; ++nColumn)
            ConvertVariantCell(pData[nColumn * nRowCount + nRow], numberLocale, row.arrCells[nColumn]);
    }

    ::SafeArrayUnaccessData(pArray);
    _free_locale(numberLocale);
    return TRUE;
}

BOOL OpenWorkbook(SageComObject& excel, const CString& strPath, SageComObject& outWorkbook, CString& strError) {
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

void CloseWorkbook(SageComObject& workbook) {
    VARIANT saveChanges;
    ::VariantInit(&saveChanges);
    saveChanges.vt = VT_BOOL;
    saveChanges.boolVal = VARIANT_FALSE;
    VARIANT result;
    ::VariantInit(&result);
    CString strIgnoredError;
    workbook.CallMethod(SAGE_EXCEL_METHOD_CLOSE, &saveChanges, SAGE_COM_SINGLE_ARG_COUNT, result, strIgnoredError);
    ::VariantClear(&result);
}

void QuitExcel(SageComObject& excel) {
    VARIANT result;
    ::VariantInit(&result);
    CString strIgnoredError;
    excel.CallMethod(SAGE_EXCEL_METHOD_QUIT, NULL, 0, result, strIgnoredError);
    ::VariantClear(&result);
}

void ApplyQuietMode(SageComObject& excel) {
    CString strIgnoredError;
    excel.PutBool(SAGE_EXCEL_PROP_DISPLAY_ALERTS, FALSE, strIgnoredError);
    excel.PutBool(SAGE_EXCEL_PROP_SCREEN_UPDATING, FALSE, strIgnoredError);
    excel.PutBool(SAGE_EXCEL_PROP_ASK_TO_UPDATE_LINKS, FALSE, strIgnoredError);
    excel.PutBool(SAGE_EXCEL_PROP_ENABLE_EVENTS, FALSE, strIgnoredError);
}

}

BOOL SageExcelWorkbookReader::ReadWorkbook(
    const CString& strPath,
    const std::vector<SageSheetReadRequest>& arrRequests,
    SageWorkbookContent& outContent,
    CString& strError) {
    outContent = SageWorkbookContent();

    HRESULT hr = ::CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) {
        strError.Format(SAGE_UI_COM_INIT_FAILED_FORMAT, static_cast<unsigned int>(hr));
        return FALSE;
    }

    BOOL bResult = FALSE;
    {
        SageComObject excel;
        if (excel.CreateFromProgId(SAGE_EXCEL_PROG_ID, strError)) {
            ApplyQuietMode(excel);
            bResult = ReadWithExcel(excel, strPath, arrRequests, outContent, strError);
            QuitExcel(excel);
        }
    }

    ::CoUninitialize();
    return bResult;
}

BOOL SageExcelWorkbookReader::ReadWithExcel(
    SageComObject& excel,
    const CString& strPath,
    const std::vector<SageSheetReadRequest>& arrRequests,
    SageWorkbookContent& outContent,
    CString& strError) const {
    SageComObject workbook;
    if (!OpenWorkbook(excel, strPath, workbook, strError))
        return FALSE;

    BOOL bResult = ReadSheets(workbook, arrRequests, outContent, strError);
    CloseWorkbook(workbook);
    return bResult;
}

BOOL SageExcelWorkbookReader::ReadSheets(
    SageComObject& workbook,
    const std::vector<SageSheetReadRequest>& arrRequests,
    SageWorkbookContent& outContent,
    CString& strError) const {
    SageComObject worksheets;
    if (!workbook.GetChild(SAGE_EXCEL_PROP_WORKSHEETS, NULL, 0, worksheets, strError))
        return FALSE;

    outContent.arrSheetRows.resize(arrRequests.size());
    for (size_t i = 0; i < arrRequests.size(); ++i) {
        VARIANT nameArg;
        ::VariantInit(&nameArg);
        nameArg.vt = VT_BSTR;
        nameArg.bstrVal = ::SysAllocString(arrRequests[i].strSheetName);
        SageComObject sheet;
        BOOL bFound = worksheets.GetChild(SAGE_EXCEL_PROP_ITEM, &nameArg, SAGE_COM_SINGLE_ARG_COUNT, sheet, strError);
        ::VariantClear(&nameArg);
        if (!bFound) {
            strError.Format(SAGE_UI_EXCEL_SHEET_NOT_FOUND_FORMAT, arrRequests[i].strSheetName.GetString());
            return FALSE;
        }

        if (!ReadSheetRows(sheet, arrRequests[i], outContent.arrSheetRows[i], strError))
            return FALSE;
        if (!ReadSheetComments(sheet, static_cast<int>(i), outContent.arrComments, strError))
            return FALSE;
    }
    return TRUE;
}

BOOL SageExcelWorkbookReader::ReadSheetRows(
    SageComObject& sheet,
    const SageSheetReadRequest& request,
    std::vector<SageImportRow>& outRows,
    CString& strError) const {
    outRows.clear();
    int nLastRow = 0;
    if (!GetLastUsedRow(sheet, nLastRow, strError))
        return FALSE;
    if (nLastRow < request.nFirstRow)
        return TRUE;

    CString strAddress;
    strAddress.Format(SAGE_EXCEL_RANGE_ADDRESS_FORMAT,
        request.nFirstRow, BuildColumnLetters(request.nColumnCount).GetString(), nLastRow);
    VARIANT addressArg;
    ::VariantInit(&addressArg);
    addressArg.vt = VT_BSTR;
    addressArg.bstrVal = ::SysAllocString(strAddress);
    SageComObject range;
    BOOL bRange = sheet.GetChild(SAGE_EXCEL_PROP_RANGE, &addressArg, SAGE_COM_SINGLE_ARG_COUNT, range, strError);
    ::VariantClear(&addressArg);
    if (!bRange)
        return FALSE;

    VARIANT values;
    ::VariantInit(&values);
    if (!range.GetValue(SAGE_EXCEL_PROP_VALUE2, NULL, 0, values, strError))
        return FALSE;
    BOOL bCopied = CopyValueArray(values, request, outRows, strError);
    ::VariantClear(&values);
    return bCopied;
}

BOOL SageExcelWorkbookReader::ReadSheetComments(
    SageComObject& sheet,
    int nSheetIndex,
    std::vector<SageImportComment>& outComments,
    CString& strError) const {
    SageComObject comments;
    int nCount = 0;
    if (!sheet.GetChild(SAGE_EXCEL_PROP_COMMENTS, NULL, 0, comments, strError) ||
        !comments.GetInt(SAGE_EXCEL_PROP_COUNT, nCount, strError))
        return FALSE;

    for (int i = SAGE_EXCEL_FIRST_INDEX; i <= nCount; ++i) {
        VARIANT indexArg;
        ::VariantInit(&indexArg);
        indexArg.vt = VT_I4;
        indexArg.lVal = i;
        SageComObject comment;
        SageComObject cell;
        SageImportComment item;
        item.nSheetIndex = nSheetIndex;
        if (!comments.GetChild(SAGE_EXCEL_PROP_ITEM, &indexArg, SAGE_COM_SINGLE_ARG_COUNT, comment, strError) ||
            !comment.GetChild(SAGE_EXCEL_PROP_PARENT, NULL, 0, cell, strError) ||
            !cell.GetInt(SAGE_EXCEL_PROP_ROW, item.nRow, strError) ||
            !cell.GetInt(SAGE_EXCEL_PROP_COLUMN, item.nColumn, strError))
            return FALSE;

        VARIANT text;
        ::VariantInit(&text);
        if (!comment.CallMethod(SAGE_EXCEL_METHOD_TEXT, NULL, 0, text, strError))
            return FALSE;
        if (text.vt == VT_BSTR && text.bstrVal != NULL)
            item.strText = text.bstrVal;
        ::VariantClear(&text);
        outComments.push_back(item);
    }
    return TRUE;
}
