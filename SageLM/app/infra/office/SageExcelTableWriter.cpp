#include "pch.h"
#include "app/infra/office/SageExcelTableWriter.h"
#include "app/infra/office/SageComObject.h"
#include "app/infra/office/SageOfficeDefine.h"
#include "app/infra/office/SageExcelApp.h"

namespace {

constexpr int SAGE_COM_SINGLE_ARG_COUNT = 1;

typedef std::vector<std::vector<SageExportCell>> SageExportRows;

void FillCellValue(const SageExportCell& cell, VARIANT& value) {
    switch (cell.nKind) {
    case SAGE_EXPORT_CELL_TEXT:
        value.vt = VT_BSTR;
        value.bstrVal = ::SysAllocString(CString(SAGE_EXCEL_TEXT_PREFIX) + cell.strText);
        return;
    case SAGE_EXPORT_CELL_DATE:
        value.vt = VT_BSTR;
        value.bstrVal = ::SysAllocString(cell.strText);
        return;
    case SAGE_EXPORT_CELL_NUMBER:
    case SAGE_EXPORT_CELL_PERCENT:
        value.vt = VT_R8;
        value.dblVal = cell.dNumber;
        return;
    default:
        return;
    }
}

BOOL PutRows(SageComObject& sheet, int nFirstSheetRow, const SageExportRows& arrRows, size_t nBegin, size_t nEnd,
             int nColumnCount, CString& strError) {
    LONG nRowCount = static_cast<LONG>(nEnd - nBegin);
    SAFEARRAYBOUND bounds[SAGE_EXCEL_ARRAY_DIMENSIONS];
    bounds[SAGE_EXCEL_ARRAY_ROW_DIMENSION - 1].lLbound = SAGE_EXCEL_FIRST_INDEX;
    bounds[SAGE_EXCEL_ARRAY_ROW_DIMENSION - 1].cElements = static_cast<ULONG>(nRowCount);
    bounds[SAGE_EXCEL_ARRAY_COLUMN_DIMENSION - 1].lLbound = SAGE_EXCEL_FIRST_INDEX;
    bounds[SAGE_EXCEL_ARRAY_COLUMN_DIMENSION - 1].cElements = static_cast<ULONG>(nColumnCount);

    VARIANT values;
    ::VariantInit(&values);
    values.vt = VT_ARRAY | VT_VARIANT;
    values.parray = ::SafeArrayCreate(VT_VARIANT, SAGE_EXCEL_ARRAY_DIMENSIONS, bounds);
    VARIANT* pData = NULL;
    if (values.parray == NULL || FAILED(::SafeArrayAccessData(values.parray, reinterpret_cast<void**>(&pData)))) {
        ::VariantClear(&values);
        strError.Format(SAGE_UI_COM_UNEXPECTED_RESULT_FORMAT, SAGE_EXCEL_PROP_VALUE2);
        return FALSE;
    }
    for (LONG nRow = 0; nRow < nRowCount; ++nRow) {
        const std::vector<SageExportCell>& arrCells = arrRows[nBegin + nRow];
        int nCellCount = static_cast<int>(arrCells.size()) < nColumnCount ? static_cast<int>(arrCells.size()) : nColumnCount;
        for (int nColumn = 0; nColumn < nCellCount; ++nColumn)
            FillCellValue(arrCells[nColumn], pData[nColumn * nRowCount + nRow]);
    }
    ::SafeArrayUnaccessData(values.parray);

    CString strAddress;
    strAddress.Format(SAGE_EXCEL_RANGE_ADDRESS_FORMAT, nFirstSheetRow,
        SageExcelApp::BuildColumnLetters(nColumnCount).GetString(), nFirstSheetRow + nRowCount - 1);
    SageComObject range;
    BOOL bPut = SageExcelApp::GetRange(sheet, strAddress, range, strError)
        && range.PutValue(SAGE_EXCEL_PROP_VALUE2, values, strError);
    ::VariantClear(&values);
    return bPut;
}

BOOL HasPercentCell(const SageExportRows& arrRows, int nColumn) {
    for (const std::vector<SageExportCell>& arrCells : arrRows) {
        if (nColumn < static_cast<int>(arrCells.size()) && arrCells[nColumn].nKind == SAGE_EXPORT_CELL_PERCENT)
            return TRUE;
    }
    return FALSE;
}

BOOL ApplyPercentFormats(SageComObject& sheet, const SageExportRows& arrRows, int nColumnCount, CString& strError) {
    int nFirstDataRow = SAGE_EXCEL_TABLE_HEADER_ROW + 1;
    int nLastDataRow = SAGE_EXCEL_TABLE_HEADER_ROW + static_cast<int>(arrRows.size());
    for (int nColumn = 0; nColumn < nColumnCount; ++nColumn) {
        if (!HasPercentCell(arrRows, nColumn))
            continue;
        CString strLetters = SageExcelApp::BuildColumnLetters(nColumn + SAGE_EXCEL_FIRST_INDEX);
        CString strAddress;
        strAddress.Format(SAGE_EXCEL_COLUMN_RANGE_FORMAT, strLetters.GetString(), nFirstDataRow,
            strLetters.GetString(), nLastDataRow);
        SageComObject range;
        VARIANT format;
        ::VariantInit(&format);
        format.vt = VT_BSTR;
        format.bstrVal = ::SysAllocString(SAGE_EXCEL_PERCENT_NUMBER_FORMAT);
        BOOL bApplied = SageExcelApp::GetRange(sheet, strAddress, range, strError)
            && range.PutValue(SAGE_EXCEL_PROP_NUMBER_FORMAT, format, strError);
        ::VariantClear(&format);
        if (!bApplied)
            return FALSE;
    }
    return TRUE;
}

BOOL FitColumnWidths(SageComObject& sheet, CString& strError) {
    SageComObject usedRange;
    SageComObject columns;
    if (!sheet.GetChild(SAGE_EXCEL_PROP_USED_RANGE, NULL, 0, usedRange, strError) ||
        !usedRange.GetChild(SAGE_EXCEL_PROP_COLUMNS, NULL, 0, columns, strError))
        return FALSE;
    VARIANT result;
    ::VariantInit(&result);
    BOOL bFitted = columns.CallMethod(SAGE_EXCEL_METHOD_AUTO_FIT, NULL, 0, result, strError);
    ::VariantClear(&result);
    return bFitted;
}

}

BOOL SageExcelTableWriter::WriteTable(const SageExportTable& table, const CString& strOutputPath, CString& strError) {
    HRESULT hr = ::CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) {
        strError.Format(SAGE_UI_COM_INIT_FAILED_FORMAT, static_cast<unsigned int>(hr));
        return FALSE;
    }

    BOOL bResult = FALSE;
    {
        SageComObject excel;
        if (excel.CreateFromProgId(SAGE_EXCEL_PROG_ID, strError)) {
            SageExcelApp::ApplyQuietMode(excel);
            bResult = WriteWithExcel(excel, table, strOutputPath, strError);
            SageExcelApp::QuitExcel(excel);
        }
    }

    ::CoUninitialize();
    return bResult;
}

BOOL SageExcelTableWriter::WriteWithExcel(SageComObject& excel, const SageExportTable& table,
                                          const CString& strOutputPath, CString& strError) const {
    SageComObject workbooks;
    SageComObject workbook;
    if (!excel.GetChild(SAGE_EXCEL_PROP_WORKBOOKS, NULL, 0, workbooks, strError) ||
        !workbooks.GetChild(SAGE_EXCEL_METHOD_ADD, NULL, 0, workbook, strError))
        return FALSE;

    VARIANT sheetIndex;
    ::VariantInit(&sheetIndex);
    sheetIndex.vt = VT_I4;
    sheetIndex.lVal = SAGE_EXCEL_FIRST_INDEX;
    SageComObject worksheets;
    SageComObject sheet;
    BOOL bResult = workbook.GetChild(SAGE_EXCEL_PROP_WORKSHEETS, NULL, 0, worksheets, strError)
        && worksheets.GetChild(SAGE_EXCEL_PROP_ITEM, &sheetIndex, SAGE_COM_SINGLE_ARG_COUNT, sheet, strError)
        && WriteSheet(sheet, table, strError)
        && SageExcelApp::SaveWorkbookAs(workbook, strOutputPath, SAGE_EXCEL_FILE_FORMAT_XLSX, strError);
    SageExcelApp::CloseWorkbook(workbook);
    return bResult;
}

BOOL SageExcelTableWriter::WriteSheet(SageComObject& sheet, const SageExportTable& table, CString& strError) const {
    VARIANT sheetName;
    ::VariantInit(&sheetName);
    sheetName.vt = VT_BSTR;
    sheetName.bstrVal = ::SysAllocString(table.strSheetName);
    BOOL bNamed = sheet.PutValue(SAGE_EXCEL_PROP_NAME, sheetName, strError);
    ::VariantClear(&sheetName);
    if (!bNamed)
        return FALSE;

    int nColumnCount = static_cast<int>(table.arrHeaders.size());
    if (nColumnCount == 0)
        return TRUE;

    SageExportRows arrHeaderRows(1);
    for (const CString& strHeader : table.arrHeaders) {
        SageExportCell cell;
        cell.nKind = SAGE_EXPORT_CELL_TEXT;
        cell.strText = strHeader;
        arrHeaderRows.front().push_back(cell);
    }
    if (!PutRows(sheet, SAGE_EXCEL_TABLE_HEADER_ROW, arrHeaderRows, 0, arrHeaderRows.size(), nColumnCount, strError))
        return FALSE;

    for (size_t nBegin = 0; nBegin < table.arrRows.size(); nBegin += SAGE_EXCEL_TABLE_WRITE_CHUNK_ROWS) {
        size_t nEnd = nBegin + SAGE_EXCEL_TABLE_WRITE_CHUNK_ROWS;
        if (nEnd > table.arrRows.size())
            nEnd = table.arrRows.size();
        int nFirstSheetRow = SAGE_EXCEL_TABLE_HEADER_ROW + 1 + static_cast<int>(nBegin);
        if (!PutRows(sheet, nFirstSheetRow, table.arrRows, nBegin, nEnd, nColumnCount, strError))
            return FALSE;
    }
    return ApplyPercentFormats(sheet, table.arrRows, nColumnCount, strError) && FitColumnWidths(sheet, strError);
}
