#pragma once

#include "pch.h"
#include "app/core/customer/SageCustomerDto.h"
#include <vector>

struct SageCustomerLoadResult
{
    SageCustomerLoadResult() {
        bSuccess = FALSE;
    }

    BOOL bSuccess;
    CString strError;
    std::vector<SageCompanyNameDto> arrCompanies;
    std::vector<SageCustomerRuleDto> arrCustomers;
};

struct SageCustomerSaveResult
{
    SageCustomerSaveResult() {
        bSuccess = FALSE;
        nSavedCount = 0;
    }

    BOOL bSuccess;
    CString strError;
    int nSavedCount;
};

class SageCustomerLoader
{
public:
    BOOL SubmitLoad(HWND hNotifyWnd);
    BOOL SubmitSaveNames(HWND hNotifyWnd, const std::vector<SageCompanyNameDto>& arrCompanies);
    BOOL SubmitSaveRules(HWND hNotifyWnd, const std::vector<SageCustomerRuleDto>& arrCustomers);
    BOOL IsBusy() const;
    void WaitForIdle();
};
