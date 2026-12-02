#include "pch.h"
#include "app/infra/office/SageStatementExcelWriter.h"
#include "app/infra/office/SageComObject.h"
#include "app/infra/office/SageExcelApp.h"
#include "app/infra/office/SageOfficeDefine.h"
#include "app/infra/file/SageFileUtils.h"

namespace {

constexpr LPCWSTR SAGE_STATEMENT_TEMPLATE_RELATIVE_PATH = L"templates\\statement.xls";
constexpr int SAGE_STATEMENT_ROW_DATE = 4;
constexpr int SAGE_STATEMENT_ROW_RECIPIENT = 6;
constexpr int SAGE_STATEMENT_ROW_AMOUNT = 8;
constexpr int SAGE_STATEMENT_ROW_FIRST_ITEM = 11;
constexpr int SAGE_STATEMENT_ROW_SUPPLY = 39;
constexpr int SAGE_STATEMENT_ROW_TAX = 40;
constexpr int SAGE_STATEMENT_ROW_TOTAL = 41;
constexpr int SAGE_STATEMENT_FIRST_SHEET = 1;
constexpr int SAGE_STATEMENT_SINGLE_ARG_COUNT = 1;
constexpr int SAGE_STATEMENT_MEASURE_ROW = 1;
constexpr wchar_t SAGE_STATEMENT_PATH_SEPARATOR_CHAR = L'\\';
constexpr int SAGE_STATEMENT_MEASURE_MIN_PASSES = 2;
constexpr int SAGE_STATEMENT_MEASURE_MAX_PASSES = 4;
constexpr LPCWSTR SAGE_STATEMENT_COL_NUMBER = L"A";
constexpr LPCWSTR SAGE_STATEMENT_COL_ITEM_NAME = L"B";
constexpr LPCWSTR SAGE_STATEMENT_COL_QUANTITY = L"D";
constexpr LPCWSTR SAGE_STATEMENT_COL_UNIT = L"E";
constexpr LPCWSTR SAGE_STATEMENT_COL_UNIT_PRICE = L"F";
constexpr LPCWSTR SAGE_STATEMENT_COL_AMOUNT = L"G";
constexpr LPCWSTR SAGE_STATEMENT_COL_MEASURE = L"A";
constexpr LPCWSTR SAGE_STATEMENT_ROWS_FORMAT = L"%d:%d";

CString BuildRowAddress(int nRow) {
    CString strAddress;
    strAddress.Format(SAGE_STATEMENT_ROWS_FORMAT, nRow, nRow);
    return strAddress;
}

BOOL GetDouble(SageComObject& object, LPCWSTR pszName, double& dValue, CString& strError) {
    VARIANT value;
    ::VariantInit(&value);
    if (!object.GetValue(pszName, NULL, 0, value, strError))
        return FALSE;
    HRESULT hr = ::VariantChangeType(&value, &value, 0, VT_R8);
    if (FAILED(hr)) {
        ::VariantClear(&value);
        strError.Format(SAGE_UI_COM_UNEXPECTED_RESULT_FORMAT, pszName);
        return FALSE;
    }
    dValue = value.dblVal;
    ::VariantClear(&value);
    return TRUE;
}

BOOL PutDouble(SageComObject& object, LPCWSTR pszName, double dValue, CString& strError) {
    VARIANT value;
    ::VariantInit(&value);
    value.vt = VT_R8;
    value.dblVal = dValue;
    return object.PutValue(pszName, value, strError);
}

BOOL CopyProperty(SageComObject& source, SageComObject& target, LPCWSTR pszName, CString& strError) {
    VARIANT value;
    ::VariantInit(&value);
    if (!source.GetValue(pszName, NULL, 0, value, strError))
        return FALSE;
    BOOL bPut = target.PutValue(pszName, value, strError);
    ::VariantClear(&value);
    return bPut;
}

BOOL GetRowRange(SageComObject& sheet, int nRow, SageComObject& outRow, CString& strError) {
    return SageExcelApp::GetRange(sheet, BuildRowAddress(nRow), outRow, strError);
}

BOOL AutoFitRow(SageComObject& sheet, int nRow, double& dHeight, CString& strError) {
    SageComObject row;
    SageComObject rows;
    if (!GetRowRange(sheet, nRow, row, strError) || !row.GetChild(SAGE_EXCEL_PROP_ROWS, NULL, 0, rows, strError))
        return FALSE;
    VARIANT result;
    ::VariantInit(&result);
    BOOL bFitted = rows.CallMethod(SAGE_EXCEL_METHOD_AUTO_FIT, NULL, 0, result, strError);
    ::VariantClear(&result);
    return bFitted && GetDouble(row, SAGE_EXCEL_PROP_ROW_HEIGHT, dHeight, strError);
}

}

BOOL SageStatementExcelWriter::HasFile(const CString& strPath) {
    return FileExists(strPath);
}

BOOL SageStatementExcelWriter::WriteStatementFile(const SageStatementFileContentDto& content, const CString& strOutputPath,
                                                  CString& strError) {
    CString strTemplatePath;
    if (!FindTemplatePath(strTemplatePath, strError))
        return FALSE;
    CString strFolder = strOutputPath.Left(strOutputPath.ReverseFind(SAGE_STATEMENT_PATH_SEPARATOR_CHAR));
    if (!FolderExists(strFolder)) {
        strError.Format(SAGE_UI_STATEMENT_FOLDER_MISSING_FORMAT, static_cast<LPCWSTR>(strFolder));
        return FALSE;
    }
    if (FileExists(strOutputPath)) {
        strError.Format(SAGE_UI_STATEMENT_FILE_EXISTS_FORMAT, static_cast<LPCWSTR>(strOutputPath));
        return FALSE;
    }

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
            bResult = WriteWithExcel(excel, content, strTemplatePath, strOutputPath, strError);
            SageExcelApp::QuitExcel(excel);
        }
    }

    ::CoUninitialize();
    return bResult;
}

BOOL SageStatementExcelWriter::FindTemplatePath(CString& strTemplatePath, CString& strError) const {
    CString strDirectory;
    if (!GetExecutableDirectory(strDirectory)) {
        strError = SAGE_UI_STATEMENT_PATH_FAILED;
        return FALSE;
    }
    strTemplatePath = CombinePath(strDirectory, SAGE_STATEMENT_TEMPLATE_RELATIVE_PATH);
    if (!FileExists(strTemplatePath)) {
        strError.Format(SAGE_UI_STATEMENT_TEMPLATE_MISSING_FORMAT, static_cast<LPCWSTR>(strTemplatePath));
        return FALSE;
    }
    return TRUE;
}

BOOL SageStatementExcelWriter::WriteWithExcel(SageComObject& excel, const SageStatementFileContentDto& content,
                                              const CString& strTemplatePath, const CString& strOutputPath,
                                              CString& strError) const {
    SageComObject workbook;
    if (!SageExcelApp::OpenWorkbook(excel, strTemplatePath, workbook, strError))
        return FALSE;

    SageComObject worksheets;
    SageComObject sheet;
    VARIANT indexArg;
    ::VariantInit(&indexArg);
    indexArg.vt = VT_I4;
    indexArg.lVal = SAGE_STATEMENT_FIRST_SHEET;
    BOOL bResult = workbook.GetChild(SAGE_EXCEL_PROP_WORKSHEETS, NULL, 0, worksheets, strError)
        && worksheets.GetChild(SAGE_EXCEL_PROP_ITEM, &indexArg, SAGE_STATEMENT_SINGLE_ARG_COUNT, sheet, strError)
        && WriteSheet(sheet, content, strError)
        && FitItemRowHeights(worksheets, sheet, content, strError)
        && SageExcelApp::SaveWorkbookAsXls(workbook, strOutputPath, strError);
    SageExcelApp::CloseWorkbook(workbook);
    return bResult;
}

BOOL SageStatementExcelWriter::WriteSheet(SageComObject& sheet, const SageStatementFileContentDto& content,
                                          CString& strError) const {
    if (!SageExcelApp::PutText(sheet, SAGE_STATEMENT_COL_NUMBER, SAGE_STATEMENT_ROW_DATE, content.m_strDateText, strError) ||
        !SageExcelApp::PutText(sheet, SAGE_STATEMENT_COL_NUMBER, SAGE_STATEMENT_ROW_RECIPIENT, content.m_strRecipientText, strError) ||
        !SageExcelApp::PutText(sheet, SAGE_STATEMENT_COL_NUMBER, SAGE_STATEMENT_ROW_AMOUNT, content.m_strAmountText, strError))
        return FALSE;
    for (size_t i = 0; i < content.m_arrLines.size(); ++i) {
        int nIndex = static_cast<int>(i);
        if (!WriteItemRow(sheet, SAGE_STATEMENT_ROW_FIRST_ITEM + nIndex, nIndex + 1, content.m_arrLines[i], strError))
            return FALSE;
    }
    return SageExcelApp::PutMoney(sheet, SAGE_STATEMENT_COL_AMOUNT, SAGE_STATEMENT_ROW_SUPPLY, content.m_nSupply, strError)
        && SageExcelApp::PutMoney(sheet, SAGE_STATEMENT_COL_AMOUNT, SAGE_STATEMENT_ROW_TAX, content.m_nTax, strError)
        && SageExcelApp::PutMoney(sheet, SAGE_STATEMENT_COL_AMOUNT, SAGE_STATEMENT_ROW_TOTAL, content.m_nTotal, strError);
}

BOOL SageStatementExcelWriter::WriteItemRow(SageComObject& sheet, int nRow, int nNumber, const SageStatementFileLineDto& line,
                                            CString& strError) const {
    return SageExcelApp::PutNumber(sheet, SAGE_STATEMENT_COL_NUMBER, nRow, nNumber, strError)
        && SageExcelApp::PutText(sheet, SAGE_STATEMENT_COL_ITEM_NAME, nRow, line.m_strItemName, strError)
        && SageExcelApp::PutNumber(sheet, SAGE_STATEMENT_COL_QUANTITY, nRow, line.m_nQuantity, strError)
        && SageExcelApp::PutText(sheet, SAGE_STATEMENT_COL_UNIT, nRow, line.m_strUnit, strError)
        && SageExcelApp::PutMoney(sheet, SAGE_STATEMENT_COL_UNIT_PRICE, nRow, line.m_nUnitPrice, strError)
        && SageExcelApp::PutMoney(sheet, SAGE_STATEMENT_COL_AMOUNT, nRow, line.m_nSupply, strError);
}

BOOL SageStatementExcelWriter::FitItemRowHeights(SageComObject& worksheets, SageComObject& sheet,
                                                 const SageStatementFileContentDto& content, CString& strError) const {
    SageComObject measureSheet;
    if (!worksheets.GetChild(SAGE_EXCEL_METHOD_ADD, NULL, 0, measureSheet, strError))
        return FALSE;
    BOOL bMeasured = MeasureItemRowHeights(measureSheet, sheet, content, strError);
    VARIANT result;
    ::VariantInit(&result);
    CString strDeleteError;
    BOOL bDeleted = measureSheet.CallMethod(SAGE_EXCEL_METHOD_DELETE, NULL, 0, result, strDeleteError);
    ::VariantClear(&result);
    if (bMeasured && !bDeleted)
        strError = strDeleteError;
    return bMeasured && bDeleted;
}

BOOL SageStatementExcelWriter::MeasureItemRowHeights(SageComObject& measureSheet, SageComObject& sheet,
                                                     const SageStatementFileContentDto& content, CString& strError) const {
    SageComObject measureCell;
    if (!SageExcelApp::GetRange(measureSheet, SageExcelApp::BuildCellAddress(SAGE_STATEMENT_COL_MEASURE, SAGE_STATEMENT_MEASURE_ROW),
                                measureCell, strError) ||
        !PrepareMeasureCell(measureCell, sheet, strError))
        return FALSE;

    for (size_t i = 0; i < content.m_arrLines.size(); ++i) {
        int nRow = SAGE_STATEMENT_ROW_FIRST_ITEM + static_cast<int>(i);
        SageComObject itemRow;
        double dTemplateHeight = 0.0;
        double dNeededHeight = 0.0;
        if (!SageExcelApp::PutText(measureSheet, SAGE_STATEMENT_COL_MEASURE, SAGE_STATEMENT_MEASURE_ROW, content.m_arrLines[i].m_strItemName,
                     strError) ||
            !AutoFitRow(measureSheet, SAGE_STATEMENT_MEASURE_ROW, dNeededHeight, strError) ||
            !GetRowRange(sheet, nRow, itemRow, strError) ||
            !GetDouble(itemRow, SAGE_EXCEL_PROP_ROW_HEIGHT, dTemplateHeight, strError))
            return FALSE;
        if (dNeededHeight > dTemplateHeight && !PutDouble(itemRow, SAGE_EXCEL_PROP_ROW_HEIGHT, dNeededHeight, strError))
            return FALSE;
    }
    return TRUE;
}

BOOL SageStatementExcelWriter::PrepareMeasureCell(SageComObject& measureCell, SageComObject& sheet,
                                                  CString& strError) const {
    SageComObject itemCell;
    SageComObject mergeArea;
    SageComObject itemFont;
    SageComObject measureFont;
    double dItemWidth = 0.0;
    if (!SageExcelApp::GetRange(sheet, SageExcelApp::BuildCellAddress(SAGE_STATEMENT_COL_ITEM_NAME, SAGE_STATEMENT_ROW_FIRST_ITEM),
                                itemCell, strError) ||
        !itemCell.GetChild(SAGE_EXCEL_PROP_MERGE_AREA, NULL, 0, mergeArea, strError) ||
        !GetDouble(mergeArea, SAGE_EXCEL_PROP_WIDTH, dItemWidth, strError) ||
        !itemCell.GetChild(SAGE_EXCEL_PROP_FONT, NULL, 0, itemFont, strError) ||
        !measureCell.GetChild(SAGE_EXCEL_PROP_FONT, NULL, 0, measureFont, strError) ||
        !CopyProperty(itemFont, measureFont, SAGE_EXCEL_PROP_NAME, strError) ||
        !CopyProperty(itemFont, measureFont, SAGE_EXCEL_PROP_SIZE, strError) ||
        !measureCell.PutBool(SAGE_EXCEL_PROP_WRAP_TEXT, TRUE, strError))
        return FALSE;

    for (int nPass = 0; nPass < SAGE_STATEMENT_MEASURE_MAX_PASSES; ++nPass) {
        double dColumnWidth = 0.0;
        double dWidth = 0.0;
        if (!GetDouble(measureCell, SAGE_EXCEL_PROP_COLUMN_WIDTH, dColumnWidth, strError) ||
            !GetDouble(measureCell, SAGE_EXCEL_PROP_WIDTH, dWidth, strError))
            return FALSE;
        if (nPass >= SAGE_STATEMENT_MEASURE_MIN_PASSES && dWidth <= dItemWidth)
            return TRUE;
        double dTargetWidth = (dWidth > dItemWidth) ? dItemWidth - (dWidth - dItemWidth) : dItemWidth;
        if (!PutDouble(measureCell, SAGE_EXCEL_PROP_COLUMN_WIDTH, dColumnWidth * dTargetWidth / dWidth, strError))
            return FALSE;
    }
    double dFinalWidth = 0.0;
    if (!GetDouble(measureCell, SAGE_EXCEL_PROP_WIDTH, dFinalWidth, strError))
        return FALSE;
    if (dFinalWidth > dItemWidth) {
        strError = SAGE_UI_STATEMENT_MEASURE_WIDTH_FAILED;
        return FALSE;
    }
    return TRUE;
}
