#pragma once

#include "app/core/import/SageImportTypes.h"

namespace SageLMTests {

struct SageTestCell
{
    int nColumn;
    SageCellKind nKind;
    LPCWSTR pszText;
};

inline SageImportRow MakeImportRow(int nSourceRow, int nColumnCount, std::initializer_list<SageTestCell> cells) {
    SageImportRow row;
    row.nSourceRow = nSourceRow;
    row.arrCells.resize(nColumnCount);
    for (const SageTestCell& cell : cells)
        row.arrCells[cell.nColumn] = SageImportCell(cell.nKind, cell.pszText);
    return row;
}

}
