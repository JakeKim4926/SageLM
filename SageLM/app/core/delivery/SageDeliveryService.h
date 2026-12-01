#pragma once

#include "app/core/delivery/ISageDeliveryStore.h"
#include "app/core/delivery/ISageDeliveryWriter.h"

namespace SageDeliveryService {
    BOOL Prepare(ISageDeliveryStore& store, const std::vector<__int64>& arrOrderItemIds, const CString& strToday,
                 SageDeliveryPreparedDto& outPrepared, CString& strError);
    void Issue(ISageDeliveryStore& store, ISageDeliveryWriter& writer, const SageDeliveryIssueRequestDto& request,
               SageDeliveryIssueResultDto& outResult);
    CString BuildFilePath(const CString& strFolder, const CString& strFileName);
}
