#pragma once

#include "app/core/import/SageImportTypes.h"

class ISageWorkbookReader
{
public:
    virtual ~ISageWorkbookReader() {}

    virtual BOOL ReadWorkbook(
        const CString& strPath,
        const std::vector<SageSheetReadRequest>& arrRequests,
        SageWorkbookContent& outContent,
        CString& strError) = 0;
};
