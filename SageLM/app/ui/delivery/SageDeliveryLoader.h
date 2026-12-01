#pragma once

#include "pch.h"
#include "app/core/delivery/SageDeliveryDto.h"

struct SageDeliveryPrepareResult
{
    SageDeliveryPrepareResult() {
        bSuccess = FALSE;
    }

    BOOL bSuccess;
    CString strError;
    SageDeliveryPreparedDto prepared;
};

struct SageDeliveryIssueResult
{
    SageDeliveryIssueResult() {
        bSuccess = FALSE;
    }

    BOOL bSuccess;
    CString strError;
    CString strFolder;
    SageDeliveryIssueResultDto result;
};

class SageDeliveryLoader
{
public:
    BOOL SubmitPrepare(HWND hNotifyWnd, const std::vector<__int64>& arrOrderItemIds, const CString& strToday);
    BOOL SubmitIssue(HWND hNotifyWnd, const SageDeliveryIssueRequestDto& request);
    BOOL IsBusy() const;
    void WaitForIdle();
};
