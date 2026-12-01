#include "pch.h"
#include "app/core/delivery/SageDeliveryPlanner.h"
#include "app/core/statement/SageStatementAmount.h"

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

const int g_arrDaysInMonth[SAGE_DELIVERY_MONTHS_PER_YEAR] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

BOOL IsLeapYear(int nYear) {
    if (nYear % SAGE_DELIVERY_LEAP_KEEP_EVERY == 0)
        return TRUE;
    if (nYear % SAGE_DELIVERY_LEAP_SKIP_EVERY == 0)
        return FALSE;
    return (nYear % SAGE_DELIVERY_LEAP_EVERY == 0) ? TRUE : FALSE;
}

int GetDaysInMonth(int nYear, int nMonth) {
    if (nMonth == SAGE_DELIVERY_FEBRUARY && IsLeapYear(nYear))
        return SAGE_DELIVERY_LEAP_FEBRUARY_DAYS;
    return g_arrDaysInMonth[nMonth - 1];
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
    if (strDate.GetLength() != SAGE_DELIVERY_DATE_LENGTH)
        return FALSE;
    for (int i = 0; i < SAGE_DELIVERY_DATE_LENGTH; ++i) {
        BOOL bSeparator = (i == SAGE_DELIVERY_DATE_FIRST_SEPARATOR || i == SAGE_DELIVERY_DATE_SECOND_SEPARATOR) ? TRUE : FALSE;
        if (bSeparator ? strDate[i] != SAGE_DELIVERY_DATE_SEPARATOR : !iswdigit(strDate[i]))
            return FALSE;
    }
    int nYear = _wtoi(strDate.Left(SAGE_DELIVERY_DATE_YEAR_LENGTH));
    int nMonth = _wtoi(strDate.Mid(SAGE_DELIVERY_DATE_MONTH_START, SAGE_DELIVERY_DATE_PART_LENGTH));
    int nDay = _wtoi(strDate.Mid(SAGE_DELIVERY_DATE_DAY_START, SAGE_DELIVERY_DATE_PART_LENGTH));
    if (nMonth < 1 || nMonth > SAGE_DELIVERY_MONTHS_PER_YEAR || nDay < 1)
        return FALSE;
    return (nDay <= GetDaysInMonth(nYear, nMonth)) ? TRUE : FALSE;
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
