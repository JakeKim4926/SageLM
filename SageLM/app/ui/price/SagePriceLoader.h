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

class SagePriceLoader
{
public:
    BOOL SubmitLoad(HWND hNotifyWnd);
    BOOL IsBusy() const;
    void WaitForIdle();
};
