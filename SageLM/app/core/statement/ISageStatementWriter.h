#pragma once

#include "app/core/statement/SageStatementPublishDto.h"

class ISageStatementWriter
{
public:
    virtual ~ISageStatementWriter() {}

    virtual BOOL HasFile(const CString& strPath) = 0;
    virtual BOOL WriteStatementFile(const SageStatementFileContentDto& content, const CString& strOutputPath,
                                    CString& strError) = 0;
};
