#pragma once

#include "app/core/prepayment/SagePrepaymentDto.h"

class ISagePrepaymentStore
{
public:
    virtual ~ISagePrepaymentStore() {}

    virtual BOOL LoadBalances(std::vector<SagePrepaymentBalanceDto>& arrBalances, CString& strError) = 0;
    virtual BOOL LoadDetail(const CString& strCompany, const CString& strProfessor, SagePrepaymentDetailDto& outDetail,
                            CString& strError) = 0;
    virtual BOOL LoadOrderCandidates(std::vector<SagePrepaymentOrderCandidateDto>& arrCandidates, CString& strError) = 0;
    virtual BOOL SaveDeposit(const SagePrepaymentDepositSaveDto& deposit, __int64& nSavedId, CString& strError) = 0;
    virtual BOOL SaveSettle(const SagePrepaymentSettleSaveDto& settle, __int64& nSavedId, CString& strError) = 0;
    virtual BOOL DeleteEntry(__int64 nId, CString& strError) = 0;
};
