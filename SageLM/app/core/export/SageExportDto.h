#pragma once

#include <vector>

enum SageExportCellKind
{
    SAGE_EXPORT_CELL_EMPTY,
    SAGE_EXPORT_CELL_TEXT,
    SAGE_EXPORT_CELL_NUMBER,
    SAGE_EXPORT_CELL_DATE,
    SAGE_EXPORT_CELL_PERCENT
};

struct SageExportCell
{
    SageExportCell() {
        nKind = SAGE_EXPORT_CELL_EMPTY;
        dNumber = 0.0;
    }

    SageExportCellKind nKind;
    double dNumber;
    CString strText;
};

struct SageExportTable
{
    CString strSheetName;
    std::vector<CString> arrHeaders;
    std::vector<std::vector<SageExportCell>> arrRows;
};
