#include "pch.h"
#include "app/core/export/SagePrepaymentExport.h"
#include "app/core/export/SageExportCells.h"
#include "app/core/export/SageExportDefine.h"
#include "app/core/prepayment/SagePrepaymentLedger.h"

namespace SagePrepaymentExport {

void BuildTable(const std::vector<SagePrepaymentBalanceDto>& arrBalances, const std::vector<int>& arrRows,
                SageExportTable& table) {
    table = SageExportTable();
    table.strSheetName = SAGE_UI_PREPAYMENT_EXPORT_SHEET_NAME;
    table.arrHeaders.push_back(SAGE_UI_PREPAYMENT_EXPORT_HEADER_COMPANY);
    table.arrHeaders.push_back(SAGE_UI_PREPAYMENT_EXPORT_HEADER_PROFESSOR);
    table.arrHeaders.push_back(SAGE_UI_PREPAYMENT_EXPORT_HEADER_DEPOSIT);
    table.arrHeaders.push_back(SAGE_UI_PREPAYMENT_EXPORT_HEADER_SETTLE);
    table.arrHeaders.push_back(SAGE_UI_PREPAYMENT_EXPORT_HEADER_BALANCE);
    table.arrRows.reserve(arrRows.size());
    for (int nRow : arrRows) {
        if (nRow < 0 || nRow >= static_cast<int>(arrBalances.size()))
            continue;
        const SagePrepaymentBalanceDto& balance = arrBalances[nRow];
        std::vector<SageExportCell> arrCells;
        arrCells.push_back(SageExportCells::MakeText(balance.strCompany));
        arrCells.push_back(SageExportCells::MakeText(balance.strProfessor));
        arrCells.push_back(SageExportCells::MakeMoney(balance.nDepositTotal));
        arrCells.push_back(SageExportCells::MakeMoney(balance.nSettleTotal));
        arrCells.push_back(SageExportCells::MakeMoney(SagePrepaymentLedger::CalcBalance(balance)));
        table.arrRows.push_back(arrCells);
    }
}

}
