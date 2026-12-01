#pragma once

#include "app/core/statement/ISageStatementWriter.h"

class SageComObject;

class SageStatementExcelWriter : public ISageStatementWriter
{
public:
    virtual BOOL HasFile(const CString& strPath);
    virtual BOOL WriteStatementFile(const SageStatementFileContentDto& content, const CString& strOutputPath,
                                    CString& strError);

private:
    BOOL FindTemplatePath(CString& strTemplatePath, CString& strError) const;
    BOOL WriteWithExcel(SageComObject& excel, const SageStatementFileContentDto& content, const CString& strTemplatePath,
                        const CString& strOutputPath, CString& strError) const;
    BOOL WriteSheet(SageComObject& sheet, const SageStatementFileContentDto& content, CString& strError) const;
    BOOL WriteItemRow(SageComObject& sheet, int nRow, int nNumber, const SageStatementFileLineDto& line,
                      CString& strError) const;
    BOOL FitItemRowHeights(SageComObject& worksheets, SageComObject& sheet, const SageStatementFileContentDto& content,
                           CString& strError) const;
    BOOL MeasureItemRowHeights(SageComObject& measureSheet, SageComObject& sheet,
                               const SageStatementFileContentDto& content, CString& strError) const;
    BOOL PrepareMeasureCell(SageComObject& measureCell, SageComObject& sheet, CString& strError) const;
};
