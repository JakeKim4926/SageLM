#include "pch.h"
#include "app/core/delivery/SageDeliveryPlanner.h"
#include "app/core/statement/SageStatementAmount.h"
#include "app/common/SageIsoDate.h"

namespace {

SageDeliveryFileDto& FindOrAddFile(std::vector<SageDeliveryFileDto>& arrFiles, const CString& strCompany) {
    for (SageDeliveryFileDto& file : arrFiles) {
        if (file.m_strCompany == strCompany)
            return file;
    }
    arrFiles.push_back(SageDeliveryFileDto());
    arrFiles.back().m_strCompany = strCompany;
    return arrFiles.back();
}

SageDeliveryBlockDto& FindOrAddBlock(SageDeliveryFileDto& file, const CString& strProfessor, const CString& strDate) {
    for (SageDeliveryBlockDto& block : file.m_arrBlocks) {
        if (block.m_strProfessor == strProfessor)
            return block;
    }
    file.m_arrBlocks.push_back(SageDeliveryBlockDto());
    file.m_arrBlocks.back().m_strProfessor = strProfessor;
    file.m_arrBlocks.back().m_strDate = strDate;
    return file.m_arrBlocks.back();
}

}

void SageDeliveryPlanner::BuildFiles(const std::vector<SageDeliveryItemDto>& arrItems, const CString& strDefaultDate,
                                     std::vector<SageDeliveryFileDto>& outFiles) {
    outFiles.clear();
    for (const SageDeliveryItemDto& item : arrItems) {
        SageDeliveryFileDto& file = FindOrAddFile(outFiles, item.m_strCompany);
        SageDeliveryBlockDto& block = FindOrAddBlock(file, item.m_strProfessor, strDefaultDate);
        block.m_arrItems.push_back(item);
    }
}

int SageDeliveryPlanner::CountPages(const SageDeliveryBlockDto& block) {
    int nLineCount = static_cast<int>(block.m_arrItems.size());
    if (nLineCount <= SAGE_DELIVERY_LINES_PER_PAGE)
        return SAGE_DELIVERY_MIN_PAGE_COUNT;
    return (nLineCount + SAGE_DELIVERY_LINES_PER_PAGE - 1) / SAGE_DELIVERY_LINES_PER_PAGE;
}

SageDeliveryPageRangeDto SageDeliveryPlanner::GetPageRange(const SageDeliveryBlockDto& block, int nPage) {
    SageDeliveryPageRangeDto range;
    int nLineCount = static_cast<int>(block.m_arrItems.size());
    range.m_nFirstLine = nPage * SAGE_DELIVERY_LINES_PER_PAGE;
    int nRemaining = nLineCount - range.m_nFirstLine;
    range.m_nLineCount = (nRemaining < SAGE_DELIVERY_LINES_PER_PAGE) ? nRemaining : SAGE_DELIVERY_LINES_PER_PAGE;
    if (range.m_nLineCount < 0)
        range.m_nLineCount = 0;
    range.m_bLastPage = (nPage == CountPages(block) - 1) ? TRUE : FALSE;
    return range;
}

SageMoney SageDeliveryPlanner::CalcLineSupply(const SageDeliveryItemDto& item) {
    return item.m_nUnitPrice * item.m_nQuantity;
}

SageMoney SageDeliveryPlanner::CalcBlockSupply(const SageDeliveryBlockDto& block) {
    SageMoney nSupply = 0;
    for (const SageDeliveryItemDto& item : block.m_arrItems)
        nSupply += CalcLineSupply(item);
    return nSupply;
}

SageMoney SageDeliveryPlanner::CalcBlockTax(const SageDeliveryBlockDto& block) {
    return CalcStatementTax(CalcBlockSupply(block));
}

SageMoney SageDeliveryPlanner::CalcBlockTotal(const SageDeliveryBlockDto& block) {
    return CalcStatementTotal(CalcBlockSupply(block));
}

CString SageDeliveryPlanner::BuildFileName(const CString& strCompany, const CString& strDate) {
    CString strFileName;
    strFileName.Format(SAGE_DELIVERY_FILE_NAME_FORMAT, static_cast<LPCWSTR>(strCompany), static_cast<LPCWSTR>(strDate));
    return strFileName;
}

BOOL SageDeliveryPlanner::IsValidDate(const CString& strDate) {
    return SageIsoDate::IsValid(strDate);
}

SageDeliveryNoticeDto SageDeliveryPlanner::CollectNotices(const std::vector<SageDeliveryItemDto>& arrItems) {
    SageDeliveryNoticeDto notice;
    for (const SageDeliveryItemDto& item : arrItems) {
        if (item.m_nStatus == SAGE_ORDER_STATUS_QUOTE)
            ++notice.m_nQuoteCount;
        if (item.m_nReceived == SAGE_ORDER_RECEIVED_NO)
            ++notice.m_nNotReceivedCount;
        if (item.m_bIssued)
            ++notice.m_nIssuedCount;
    }
    return notice;
}
