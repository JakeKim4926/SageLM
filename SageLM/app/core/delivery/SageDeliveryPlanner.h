#pragma once

#include "app/core/delivery/SageDeliveryDto.h"

namespace SageDeliveryPlanner {
    void BuildFiles(const std::vector<SageDeliveryItemDto>& arrItems, const CString& strDefaultDate,
                    std::vector<SageDeliveryFileDto>& outFiles);
    int CountPages(const SageDeliveryBlockDto& block);
    SageDeliveryPageRangeDto GetPageRange(const SageDeliveryBlockDto& block, int nPage);
    SageMoney CalcLineSupply(const SageDeliveryItemDto& item);
    SageMoney CalcBlockSupply(const SageDeliveryBlockDto& block);
    SageMoney CalcBlockTax(const SageDeliveryBlockDto& block);
    SageMoney CalcBlockTotal(const SageDeliveryBlockDto& block);
    CString BuildFileName(const CString& strCompany, const CString& strDate);
    BOOL IsValidDate(const CString& strDate);
    SageDeliveryNoticeDto CollectNotices(const std::vector<SageDeliveryItemDto>& arrItems);
}
