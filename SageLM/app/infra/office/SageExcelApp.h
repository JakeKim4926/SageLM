#pragma once

class SageComObject;

namespace SageExcelApp {
    BOOL OpenWorkbook(SageComObject& excel, const CString& strPath, SageComObject& outWorkbook, CString& strError);
    void CloseWorkbook(SageComObject& workbook);
    void QuitExcel(SageComObject& excel);
    void ApplyQuietMode(SageComObject& excel);
    BOOL GetRange(SageComObject& sheet, const CString& strAddress, SageComObject& outRange, CString& strError);
}
