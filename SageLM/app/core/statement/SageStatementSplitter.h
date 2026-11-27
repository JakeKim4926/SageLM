#pragma once

#include "app/core/statement/SageStatementDto.h"

class SageStatementSupplySearch;

class SageStatementSplitter
{
public:
    BOOL Split(
        const SageStatementSplitRequestDto& request,
        SageStatementSplitResultDto& outResult,
        CString& strError) const;

private:
    BOOL ValidateItems(const std::vector<SageStatementItemDto>& arrItems, CString& strError) const;
    void SplitByLineLimit(
        const std::vector<SageStatementItemDto>& arrItems,
        std::vector<SageStatementSheetDto>& outSheets) const;
    BOOL SplitByAmount(
        std::vector<SageStatementItemDto> arrRemaining,
        std::vector<SageStatementSheetDto>& outSheets,
        CString& strError) const;
    BOOL TakeNextSheet(
        std::vector<SageStatementItemDto>& arrRemaining,
        const std::vector<SageMoney>& arrUsedTotals,
        SageStatementSheetDto& outSheet,
        CString& strError) const;
    BOOL FindSheetStep(
        const SageStatementSupplySearch& search,
        SageMoney nRemainingSupply,
        const std::vector<SageMoney>& arrUsedTotals,
        BOOL bTargetRangeOnly,
        LONGLONG& outStep) const;
    BOOL IsAcceptableSheetSupply(
        SageMoney nSupply,
        SageMoney nRemainingSupply,
        const std::vector<SageMoney>& arrUsedTotals,
        BOOL bTargetRangeOnly) const;
    SageMoney CalcMaxSheetSupply() const;
};
