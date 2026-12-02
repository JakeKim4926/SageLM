#pragma once

#include "app/core/prepayment/SagePrepaymentDto.h"

namespace SagePrepaymentLedger {
    SageMoney CalcBalance(const SagePrepaymentBalanceDto& balance);
    void SortBalances(std::vector<SagePrepaymentBalanceDto>& arrBalances);
    void FilterBalances(const std::vector<SagePrepaymentBalanceDto>& arrBalances, const CString& strKeyword,
                        SagePrepaymentFilter nFilter, std::vector<int>& arrRows);
    void CountFilters(const std::vector<SagePrepaymentBalanceDto>& arrBalances, const CString& strKeyword,
                      int (&arrCounts)[SAGE_PREPAYMENT_FILTER_COUNT]);
    SageMoney SumBalances(const std::vector<SagePrepaymentBalanceDto>& arrBalances, const std::vector<int>& arrRows);
    CString FormatSettleDate(const CString& strStored);
    CString FormatDepositDate(const SagePrepaymentDepositDto& deposit);
}
