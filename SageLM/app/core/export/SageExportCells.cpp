#include "pch.h"
#include "app/core/export/SageExportCells.h"

namespace SageExportCells {

SageExportCell MakeText(const CString& strText) {
    SageExportCell cell;
    if (strText.IsEmpty())
        return cell;
    cell.nKind = SAGE_EXPORT_CELL_TEXT;
    cell.strText = strText;
    return cell;
}

SageExportCell MakeDate(const CString& strText) {
    SageExportCell cell = MakeText(strText);
    if (cell.nKind == SAGE_EXPORT_CELL_TEXT)
        cell.nKind = SAGE_EXPORT_CELL_DATE;
    return cell;
}

SageExportCell MakeNumber(double dNumber) {
    SageExportCell cell;
    cell.nKind = SAGE_EXPORT_CELL_NUMBER;
    cell.dNumber = dNumber;
    return cell;
}

SageExportCell MakeMoney(SageMoney nMoney) {
    return MakeNumber(static_cast<double>(nMoney) / static_cast<double>(SAGE_MONEY_UNITS_PER_WON));
}

SageExportCell MakeOptionalMoney(BOOL bHasValue, SageMoney nMoney) {
    return bHasValue ? MakeMoney(nMoney) : SageExportCell();
}

}
