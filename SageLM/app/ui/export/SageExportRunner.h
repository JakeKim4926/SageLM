#pragma once

#include "pch.h"
#include "app/core/export/SageExportDto.h"

struct SageExportRunResult
{
    SageExportRunResult() {
        bSuccess = FALSE;
        nRowCount = 0;
        dwElapsedMs = 0;
    }

    BOOL bSuccess;
    CString strError;
    int nRowCount;
    DWORD dwElapsedMs;
};

class SageExportRunner
{
public:
    BOOL SubmitWrite(HWND hNotifyWnd, UINT nDoneMessage, const SageExportTable& table, const CString& strOutputPath);
    BOOL IsBusy() const;
    void WaitForIdle();
};
