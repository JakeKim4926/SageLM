#include "pch.h"
#include "app/core/delivery/SageDeliveryService.h"
#include "app/core/delivery/SageDeliveryPlanner.h"
#include "app/core/delivery/SageDeliveryPriceCheck.h"

namespace {

void CollectAppliedPrices(const std::vector<SageDeliveryPriceCheckDto>& arrChecks,
                          std::vector<SageDeliveryPriceCheckDto>& outApplied) {
    outApplied.clear();
    for (const SageDeliveryPriceCheckDto& check : arrChecks) {
        if (check.m_bApply)
            outApplied.push_back(check);
    }
}

}

BOOL SageDeliveryService::Prepare(ISageDeliveryStore& store, const std::vector<__int64>& arrOrderItemIds,
                                  const CString& strToday, SageDeliveryPreparedDto& outPrepared, CString& strError) {
    outPrepared = SageDeliveryPreparedDto();
    std::vector<SageDeliveryItemDto> arrItems;
    if (!store.LoadDeliveryItems(arrOrderItemIds, arrItems, strError))
        return FALSE;

    std::vector<CString> arrNames;
    SageDeliveryPriceCheck::CollectItemNames(arrItems, arrNames);
    std::map<CString, SageStoredPriceDto> mapStoredPrices;
    if (!store.LoadStoredPrices(arrNames, mapStoredPrices, strError))
        return FALSE;

    SageDeliveryPlanner::BuildFiles(arrItems, strToday, outPrepared.m_arrFiles);
    outPrepared.m_notice = SageDeliveryPlanner::CollectNotices(arrItems);
    SageDeliveryPriceCheck::Compare(arrItems, mapStoredPrices, outPrepared.m_arrPriceChecks);
    return TRUE;
}

void SageDeliveryService::Issue(ISageDeliveryStore& store, ISageDeliveryWriter& writer,
                                const SageDeliveryIssueRequestDto& request, SageDeliveryIssueResultDto& outResult) {
    outResult = SageDeliveryIssueResultDto();
    BOOL bAnySaved = FALSE;
    for (const SageDeliveryFileDto& file : request.m_arrFiles) {
        SageDeliveryFileResultDto fileResult;
        fileResult.m_file = file;
        fileResult.m_strFilePath = BuildFilePath(request.m_strFolder,
            SageDeliveryPlanner::BuildFileName(file.m_strCompany, request.m_strCreatedDate));
        if (writer.WriteDeliveryFile(file, fileResult.m_strFilePath, fileResult.m_strError)) {
            CString strRecordError;
            fileResult.m_bSaved = TRUE;
            bAnySaved = TRUE;
            if (!store.SaveIssuedFile(file, fileResult.m_strFilePath, strRecordError))
                fileResult.m_strError.Format(SAGE_UI_DELIVERY_RECORD_FAILED_FORMAT, static_cast<LPCWSTR>(strRecordError));
        }
        outResult.m_arrFiles.push_back(fileResult);
    }

    std::vector<SageDeliveryPriceCheckDto> arrApplied;
    CollectAppliedPrices(request.m_arrPriceChecks, arrApplied);
    if (!bAnySaved || arrApplied.empty())
        return;
    if (store.SaveSalePrices(arrApplied, outResult.m_strPriceError))
        outResult.m_nSavedPriceCount = static_cast<int>(arrApplied.size());
}

CString SageDeliveryService::BuildFilePath(const CString& strFolder, const CString& strFileName) {
    CString strPath = strFolder;
    if (!strPath.IsEmpty() && strPath.Right(1) != SAGE_DELIVERY_PATH_SEPARATOR)
        strPath += SAGE_DELIVERY_PATH_SEPARATOR;
    return strPath + strFileName;
}
