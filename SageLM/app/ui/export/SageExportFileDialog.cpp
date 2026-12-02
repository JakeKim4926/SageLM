#include "pch.h"
#include "app/ui/export/SageExportFileDialog.h"
#include "app/common/SageIsoDate.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "SageDefine.h"

namespace SageExportFileDialog {

BOOL AskSavePath(CWnd* pParent, LPCWSTR pszTitle, LPCWSTR pszFileNameFormat, CString& strPath) {
    CString strFileName;
    strFileName.Format(pszFileNameFormat, SageIsoDate::Today().GetString());
    CFileDialog dlg(FALSE, SAGE_UI_EXPORT_DEFAULT_EXT, strFileName,
        OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY, SAGE_UI_EXPORT_FILTER, pParent);
    dlg.m_ofn.lpstrTitle = pszTitle;
    if (dlg.DoModal() != IDOK)
        return FALSE;
    strPath = dlg.GetPathName();
    return TRUE;
}

CString FormatDoneStatus(int nRowCount, DWORD dwElapsedMs) {
    CString strStatus;
    strStatus.Format(SAGE_UI_EXPORT_DONE_FORMAT,
        SageLedgerFormatter::FormatInteger(nRowCount).GetString(),
        static_cast<unsigned long>(dwElapsedMs / SAGE_LEDGER_MS_PER_SECOND),
        static_cast<unsigned long>((dwElapsedMs % SAGE_LEDGER_MS_PER_SECOND) / SAGE_LEDGER_CENTISECOND_MS));
    return strStatus;
}

CString FormatRunningStatus(int nRowCount) {
    CString strStatus;
    strStatus.Format(SAGE_UI_EXPORT_RUNNING_FORMAT, SageLedgerFormatter::FormatInteger(nRowCount).GetString());
    return strStatus;
}

}
