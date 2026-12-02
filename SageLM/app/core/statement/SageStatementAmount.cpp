#include "pch.h"
#include "app/core/statement/SageStatementAmount.h"

SageMoney CalcLineSupply(const SageStatementItemDto& item) {
    return item.m_nUnitPrice * item.m_nQuantity;
}

SageMoney CalcItemsSupply(const std::vector<SageStatementItemDto>& arrItems) {
    SageMoney nSupply = 0;
    for (const SageStatementItemDto& item : arrItems)
        nSupply += CalcLineSupply(item);
    return nSupply;
}

SageMoney CalcStatementTax(SageMoney nSupply) {
    if (nSupply < 0)
        return -CalcStatementTax(-nSupply);
    return (nSupply * SAGE_STATEMENT_TAX_PERCENT + SAGE_PERCENT_BASE / 2) / SAGE_PERCENT_BASE;
}

SageMoney CalcStatementTotal(SageMoney nSupply) {
    return nSupply + CalcStatementTax(nSupply);
}

SageMoney CalcSheetSupply(const SageStatementSheetDto& sheet) {
    return CalcItemsSupply(sheet.m_arrLines);
}

SageMoney CalcSheetTotal(const SageStatementSheetDto& sheet) {
    return CalcStatementTotal(CalcSheetSupply(sheet));
}
