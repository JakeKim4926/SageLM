#pragma once

#include "SageDefine.h"
#include <vector>

enum SagePrepaymentFilter
{
    SAGE_PREPAYMENT_FILTER_ALL,
    SAGE_PREPAYMENT_FILTER_POSITIVE,
    SAGE_PREPAYMENT_FILTER_NEGATIVE,
    SAGE_PREPAYMENT_FILTER_COUNT
};

struct SagePrepaymentBalanceDto
{
    SagePrepaymentBalanceDto() {
        nDepositTotal = 0;
        nSettleTotal = 0;
        nDepositCount = 0;
        nSettleCount = 0;
    }

    CString strCompany;
    CString strProfessor;
    SageMoney nDepositTotal;
    SageMoney nSettleTotal;
    int nDepositCount;
    int nSettleCount;
};

struct SagePrepaymentNumberDto
{
    SagePrepaymentNumberDto() {
        bHasValue = FALSE;
        nValue = 0;
    }

    BOOL bHasValue;
    LONGLONG nValue;
    CString strRaw;
};

struct SagePrepaymentDepositDto
{
    SagePrepaymentDepositDto() {
        nId = 0;
    }

    __int64 nId;
    SagePrepaymentNumberDto year;
    SagePrepaymentNumberDto month;
    SagePrepaymentNumberDto day;
    SagePrepaymentNumberDto supply;
    SagePrepaymentNumberDto total;
    CString strMemo;
};

struct SagePrepaymentSettleDto
{
    SagePrepaymentSettleDto() {
        nId = 0;
    }

    __int64 nId;
    CString strSettleDate;
    CString strOrderNo;
    CString strItemName;
    SagePrepaymentNumberDto quantity;
    CString strUnit;
    SagePrepaymentNumberDto unitPrice;
    SagePrepaymentNumberDto supply;
    SagePrepaymentNumberDto vat;
    SagePrepaymentNumberDto total;
    CString strMemo;
};

struct SagePrepaymentDetailDto
{
    std::vector<SagePrepaymentDepositDto> arrDeposits;
    std::vector<SagePrepaymentSettleDto> arrSettles;
};
