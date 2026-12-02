#pragma once

#include "app/core/prepayment/SagePrepaymentDto.h"

class ISagePrepaymentStore
{
public:
    virtual ~ISagePrepaymentStore() {}

    virtual BOOL LoadBalances(std::vector<SagePrepaymentBalanceDto>& arrBalances, CString& strError) = 0;
    virtual BOOL LoadDetail(const CString& strCompany, const CString& strProfessor, SagePrepaymentDetailDto& outDetail,
                            CString& strError) = 0;
};
