#pragma once

#include "app/core/export/ISageTableWriter.h"

class SageComObject;

class SageExcelTableWriter : public ISageTableWriter
{
public:
    virtual BOOL WriteTable(const SageExportTable& table, const CString& strOutputPath, CString& strError);

private:
    BOOL WriteWithExcel(SageComObject& excel, const SageExportTable& table, const CString& strOutputPath,
                        CString& strError) const;
    BOOL WriteSheet(SageComObject& sheet, const SageExportTable& table, CString& strError) const;
};
