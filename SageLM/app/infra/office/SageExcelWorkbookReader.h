#pragma once

#include "app/core/import/ISageWorkbookReader.h"

class SageComObject;

class SageExcelWorkbookReader : public ISageWorkbookReader
{
public:
    virtual BOOL ReadWorkbook(
        const CString& strPath,
        const std::vector<SageSheetReadRequest>& arrRequests,
        SageWorkbookContent& outContent,
        CString& strError);

private:
    BOOL ReadWithExcel(
        SageComObject& excel,
        const CString& strPath,
        const std::vector<SageSheetReadRequest>& arrRequests,
        SageWorkbookContent& outContent,
        CString& strError) const;
    BOOL ReadSheets(
        SageComObject& workbook,
        const std::vector<SageSheetReadRequest>& arrRequests,
        SageWorkbookContent& outContent,
        CString& strError) const;
    BOOL ReadSheetRows(
        SageComObject& sheet,
        const SageSheetReadRequest& request,
        std::vector<SageImportRow>& outRows,
        CString& strError) const;
    BOOL ReadSheetComments(
        SageComObject& sheet,
        int nSheetIndex,
        std::vector<SageImportComment>& outComments,
        CString& strError) const;
};
