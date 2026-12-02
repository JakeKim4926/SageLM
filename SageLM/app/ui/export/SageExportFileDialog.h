#pragma once

#include "pch.h"

namespace SageExportFileDialog {
    BOOL AskSavePath(CWnd* pParent, LPCWSTR pszTitle, LPCWSTR pszFileNameFormat, CString& strPath);
    CString FormatDoneStatus(int nRowCount, DWORD dwElapsedMs);
    CString FormatRunningStatus(int nRowCount);
}
