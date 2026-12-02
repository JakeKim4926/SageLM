#pragma once

#include "pch.h"
#include "app/core/prepayment/SagePrepaymentDto.h"

struct SagePrepaymentBalancesResult
{
    SagePrepaymentBalancesResult() {
        bSuccess = FALSE;
    }

    BOOL bSuccess;
    CString strError;
    std::vector<SagePrepaymentBalanceDto> arrBalances;
};

struct SagePrepaymentDetailResult
{
    SagePrepaymentDetailResult() {
        bSuccess = FALSE;
    }

    BOOL bSuccess;
    CString strError;
    CString strCompany;
    CString strProfessor;
    SagePrepaymentDetailDto detail;
};

class SagePrepaymentLoader
{
public:
    BOOL SubmitLoadBalances(HWND hNotifyWnd);
    BOOL SubmitLoadDetail(HWND hNotifyWnd, const CString& strCompany, const CString& strProfessor);
    BOOL IsBusy() const;
    void WaitForIdle();
};
