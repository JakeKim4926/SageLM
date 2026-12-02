#pragma once

#include "SageDefine.h"

class SageComObject;

namespace SageExcelApp {
    BOOL OpenWorkbook(SageComObject& excel, const CString& strPath, SageComObject& outWorkbook, CString& strError);
    void CloseWorkbook(SageComObject& workbook);
    void QuitExcel(SageComObject& excel);
    void ApplyQuietMode(SageComObject& excel);
    BOOL GetRange(SageComObject& sheet, const CString& strAddress, SageComObject& outRange, CString& strError);
    CString BuildCellAddress(LPCWSTR pszColumn, int nRow);
    CString BuildColumnLetters(int nColumnNumber);
    BOOL PutText(SageComObject& sheet, LPCWSTR pszColumn, int nRow, const CString& strText, CString& strError);
    BOOL PutNumber(SageComObject& sheet, LPCWSTR pszColumn, int nRow, double dNumber, CString& strError);
    BOOL PutMoney(SageComObject& sheet, LPCWSTR pszColumn, int nRow, SageMoney nMoney, CString& strError);
    BOOL SaveWorkbookAsXls(SageComObject& workbook, const CString& strOutputPath, CString& strError);
    BOOL SaveWorkbookAs(SageComObject& workbook, const CString& strOutputPath, int nFileFormat, CString& strError);
}
