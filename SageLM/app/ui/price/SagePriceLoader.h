#pragma once

#include "pch.h"
#include "app/core/price/SagePriceDto.h"
#include <vector>

struct SagePriceLoadResult
{
    SagePriceLoadResult() {
        bSuccess = FALSE;
    }

    BOOL bSuccess;
    CString strError;
    std::vector<SagePriceItemDto> arrItems;
};

struct SagePriceSaveResult
{
    SagePriceSaveResult() {
        bSuccess = FALSE;
        nSavedId = 0;
    }

    BOOL bSuccess;
    CString strError;
    __int64 nSavedId;
};

struct SagePriceDeleteResult
{
    SagePriceDeleteResult() {
        bSuccess = FALSE;
        nDeletedCount = 0;
    }

    BOOL bSuccess;
    CString strError;
    int nDeletedCount;
};

class SagePriceLoader
{
public:
    BOOL SubmitLoad(HWND hNotifyWnd);
    BOOL SubmitSave(HWND hNotifyWnd, const SagePriceItemDto& item);
    BOOL SubmitDelete(HWND hNotifyWnd, const std::vector<__int64>& arrIds);
    BOOL IsBusy() const;
    void WaitForIdle();
};
