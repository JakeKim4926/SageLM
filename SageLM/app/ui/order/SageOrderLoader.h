#pragma once

#include "pch.h"
#include "app/core/ledger/SageLedgerTypes.h"
#include "app/core/order/SageOrderDto.h"

struct SageOrderPrepareResult
{
    SageOrderPrepareResult() {
        bSuccess = FALSE;
        bWithOptions = FALSE;
    }

    BOOL bSuccess;
    BOOL bWithOptions;
    CString strError;
    CString strDateCode;
    std::vector<CString> arrOrderNos;
    SageLedgerEditOptions options;
    std::vector<SageOrderPriceItemDto> arrPriceItems;
};

struct SageOrderSaveResult
{
    SageOrderSaveResult() {
        bSuccess = FALSE;
        nSavedCount = 0;
    }

    BOOL bSuccess;
    CString strError;
    std::vector<CString> arrExistingNos;
    int nSavedCount;
};

class SageOrderLoader
{
public:
    BOOL SubmitPrepare(HWND hNotifyWnd, const CString& strDateCode, BOOL bWithOptions);
    BOOL SubmitSave(HWND hNotifyWnd, const std::vector<SageLedgerRecord>& arrRecords);
    BOOL IsBusy() const;
    void WaitForIdle();
};
