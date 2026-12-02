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

struct SagePrepaymentDepositSaveDto
{
    SagePrepaymentDepositSaveDto() {
        nId = 0;
        nYear = 0;
        nMonth = 0;
        nDay = 0;
        nSupply = 0;
        nTotal = 0;
    }

    __int64 nId;
    CString strCompany;
    CString strProfessor;
    LONGLONG nYear;
    LONGLONG nMonth;
    LONGLONG nDay;
    SageMoney nSupply;
    SageMoney nTotal;
    CString strMemo;
};

struct SagePrepaymentSettleSaveDto
{
    SagePrepaymentSettleSaveDto() {
        nId = 0;
        nQuantity = 0;
        nUnitPrice = 0;
        nSupply = 0;
        nVat = 0;
        nTotal = 0;
    }

    __int64 nId;
    CString strCompany;
    CString strProfessor;
    CString strSettleDate;
    CString strOrderNo;
    CString strItemName;
    LONGLONG nQuantity;
    CString strUnit;
    SageMoney nUnitPrice;
    SageMoney nSupply;
    SageMoney nVat;
    SageMoney nTotal;
    CString strMemo;
};

struct SagePrepaymentOrderCandidateDto
{
    CString strOrderNo;
    CString strItemName;
    SagePrepaymentNumberDto quantity;
    CString strUnit;
    SagePrepaymentNumberDto unitPrice;
};
