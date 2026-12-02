#pragma once

#include "pch.h"
#include "app/core/customer/SageCustomerDto.h"
#include "app/core/statement/SageStatementPublishDto.h"
#include <vector>

struct SageStatementCustomersResult
{
    SageStatementCustomersResult() {
        bSuccess = FALSE;
    }

    BOOL bSuccess;
    CString strError;
    std::vector<SageCustomerRuleDto> arrCustomers;
};

struct SageStatementTargetsResult
{
    SageStatementTargetsResult() {
        bSuccess = FALSE;
    }

    BOOL bSuccess;
    CString strError;
    CString strCompany;
    CString strProfessor;
    SageStatementCustomerDto customer;
    SageStatementTargetsDto targets;
};

struct SageStatementPublishProgress
{
    SageStatementPublishProgress() {
        nFileIndex = 0;
        nFileCount = 0;
    }

    int nFileIndex;
    int nFileCount;
    CString strFileName;
};

struct SageStatementPublishedResult
{
    SageStatementPublishedResult() {
        bSuccess = FALSE;
    }

    BOOL bSuccess;
    CString strError;
    CString strFolder;
    SageStatementPublishResultDto result;
};

class SageStatementLoader
{
public:
    BOOL SubmitLoadCustomers(HWND hNotifyWnd);
    BOOL SubmitLoadTargets(HWND hNotifyWnd, const CString& strCompany, const CString& strProfessor);
    BOOL SubmitPublish(HWND hNotifyWnd, const SageStatementPublishRequestDto& request);
    BOOL IsBusy() const;
    void WaitForIdle();
};
