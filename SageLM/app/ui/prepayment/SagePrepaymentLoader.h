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

struct SagePrepaymentCandidatesResult
{
    SagePrepaymentCandidatesResult() {
        bSuccess = FALSE;
    }

    BOOL bSuccess;
    CString strError;
    std::vector<SagePrepaymentOrderCandidateDto> arrCandidates;
};

enum SagePrepaymentSaveAction
{
    SAGE_PREPAYMENT_SAVE_DEPOSIT,
    SAGE_PREPAYMENT_SAVE_SETTLE,
    SAGE_PREPAYMENT_SAVE_DELETE
};

struct SagePrepaymentSaveResult
{
    SagePrepaymentSaveResult() {
        bSuccess = FALSE;
        nAction = SAGE_PREPAYMENT_SAVE_DEPOSIT;
        nSavedId = 0;
    }

    BOOL bSuccess;
    CString strError;
    SagePrepaymentSaveAction nAction;
    __int64 nSavedId;
    CString strCompany;
    CString strProfessor;
};

class SagePrepaymentLoader
{
public:
    BOOL SubmitLoadBalances(HWND hNotifyWnd);
    BOOL SubmitLoadDetail(HWND hNotifyWnd, const CString& strCompany, const CString& strProfessor);
    BOOL SubmitLoadCandidates(HWND hNotifyWnd);
    BOOL SubmitSaveDeposit(HWND hNotifyWnd, const SagePrepaymentDepositSaveDto& deposit);
    BOOL SubmitSaveSettle(HWND hNotifyWnd, const SagePrepaymentSettleSaveDto& settle);
    BOOL SubmitDelete(HWND hNotifyWnd, __int64 nId);
    BOOL IsBusy() const;
    void WaitForIdle();
};
