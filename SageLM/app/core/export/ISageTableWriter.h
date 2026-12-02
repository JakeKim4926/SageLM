#pragma once

#include "app/core/export/SageExportDto.h"

class ISageTableWriter
{
public:
    virtual ~ISageTableWriter() {}

    virtual BOOL WriteTable(const SageExportTable& table, const CString& strOutputPath, CString& strError) = 0;
};
