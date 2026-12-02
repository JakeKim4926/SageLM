#include "pch.h"
#include "app/core/price/SagePriceCatalog.h"
#include "app/core/order/SageOrderPriceSuggest.h"
#include <algorithm>

namespace {

constexpr int SAGE_PRICE_COMPARE_EQUAL = 0;
constexpr int SAGE_PRICE_COMPARE_LESS = -1;
constexpr int SAGE_PRICE_COMPARE_GREATER = 1;

int CompareMoney(BOOL bLeftHas, SageMoney nLeft, BOOL bRightHas, SageMoney nRight) {
    if (bLeftHas != bRightHas)
        return bLeftHas ? SAGE_PRICE_COMPARE_LESS : SAGE_PRICE_COMPARE_GREATER;
    if (!bLeftHas || nLeft == nRight)
        return SAGE_PRICE_COMPARE_EQUAL;
    return (nLeft < nRight) ? SAGE_PRICE_COMPARE_LESS : SAGE_PRICE_COMPARE_GREATER;
}

int CompareText(const CString& strLeft, const CString& strRight) {
    BOOL bLeftHas = strLeft.IsEmpty() ? FALSE : TRUE;
    BOOL bRightHas = strRight.IsEmpty() ? FALSE : TRUE;
    if (bLeftHas != bRightHas)
        return bLeftHas ? SAGE_PRICE_COMPARE_LESS : SAGE_PRICE_COMPARE_GREATER;
    return strLeft.CompareNoCase(strRight);
}

int CompareStock(SagePriceStock nLeft, SagePriceStock nRight) {
    if (nLeft == nRight)
        return SAGE_PRICE_COMPARE_EQUAL;
    if (nLeft == SAGE_PRICE_STOCK_UNKNOWN)
        return SAGE_PRICE_COMPARE_GREATER;
    if (nRight == SAGE_PRICE_STOCK_UNKNOWN)
        return SAGE_PRICE_COMPARE_LESS;
    return (nLeft == SAGE_PRICE_STOCK_YES) ? SAGE_PRICE_COMPARE_LESS : SAGE_PRICE_COMPARE_GREATER;
}

BOOL IsEmptyValue(const SagePriceItemDto& item, SagePriceSortColumn nColumn) {
    switch (nColumn) {
    case SAGE_PRICE_SORT_SALE:          return item.bHasSalePrice ? FALSE : TRUE;
    case SAGE_PRICE_SORT_COST:          return item.bHasCostPrice ? FALSE : TRUE;
    case SAGE_PRICE_SORT_STOCK:         return (item.nStock == SAGE_PRICE_STOCK_UNKNOWN) ? TRUE : FALSE;
    case SAGE_PRICE_SORT_LEAD_TIME:     return item.strLeadTime.IsEmpty() ? TRUE : FALSE;
    case SAGE_PRICE_SORT_EXPECTED_DATE: return item.strExpectedDate.IsEmpty() ? TRUE : FALSE;
    default:                            return item.strItemName.IsEmpty() ? TRUE : FALSE;
    }
}

int CompareColumn(const SagePriceItemDto& left, const SagePriceItemDto& right, SagePriceSortColumn nColumn) {
    switch (nColumn) {
    case SAGE_PRICE_SORT_SALE:          return CompareMoney(left.bHasSalePrice, left.nSalePrice, right.bHasSalePrice, right.nSalePrice);
    case SAGE_PRICE_SORT_COST:          return CompareMoney(left.bHasCostPrice, left.nCostPrice, right.bHasCostPrice, right.nCostPrice);
    case SAGE_PRICE_SORT_STOCK:         return CompareStock(left.nStock, right.nStock);
    case SAGE_PRICE_SORT_LEAD_TIME:     return CompareText(left.strLeadTime, right.strLeadTime);
    case SAGE_PRICE_SORT_EXPECTED_DATE: return CompareText(left.strExpectedDate, right.strExpectedDate);
    default:                            return CompareText(left.strItemName, right.strItemName);
    }
}

class SagePriceRowLess
{
public:
    SagePriceRowLess(const std::vector<SagePriceItemDto>& arrItems, const SagePriceSort& sort)
        : m_arrItems(arrItems), m_sort(sort) {
    }

    bool operator()(int nLeft, int nRight) const {
        const SagePriceItemDto& left = m_arrItems[nLeft];
        const SagePriceItemDto& right = m_arrItems[nRight];
        BOOL bLeftEmpty = IsEmptyValue(left, m_sort.nColumn);
        BOOL bRightEmpty = IsEmptyValue(right, m_sort.nColumn);
        if (bLeftEmpty != bRightEmpty)
            return bRightEmpty ? true : false;
        int nCompare = CompareColumn(left, right, m_sort.nColumn);
        if (nCompare != SAGE_PRICE_COMPARE_EQUAL)
            return m_sort.bAscending ? (nCompare < 0) : (nCompare > 0);
        nCompare = CompareText(left.strItemName, right.strItemName);
        if (nCompare != SAGE_PRICE_COMPARE_EQUAL)
            return nCompare < 0;
        return left.nId < right.nId;
    }

private:
    const std::vector<SagePriceItemDto>& m_arrItems;
    SagePriceSort m_sort;
};

}

void SagePriceCatalog::BuildSearchNames(const std::vector<SagePriceItemDto>& arrItems, std::vector<CString>& arrSearchNames) {
    arrSearchNames.clear();
    arrSearchNames.reserve(arrItems.size());
    for (const SagePriceItemDto& item : arrItems) {
        CString strLower = item.strItemName;
        strLower.MakeLower();
        arrSearchNames.push_back(strLower);
    }
}

BOOL SagePriceCatalog::MatchesStock(const SagePriceItemDto& item, SagePriceStockFilter nFilter) {
    switch (nFilter) {
    case SAGE_PRICE_STOCK_FILTER_YES:     return (item.nStock == SAGE_PRICE_STOCK_YES) ? TRUE : FALSE;
    case SAGE_PRICE_STOCK_FILTER_NO:      return (item.nStock == SAGE_PRICE_STOCK_NO) ? TRUE : FALSE;
    case SAGE_PRICE_STOCK_FILTER_UNKNOWN: return (item.nStock == SAGE_PRICE_STOCK_UNKNOWN) ? TRUE : FALSE;
    default:                              return TRUE;
    }
}

void SagePriceCatalog::BuildView(const std::vector<SagePriceItemDto>& arrItems, const std::vector<CString>& arrSearchNames,
                                 const SagePriceFilter& filter, const SagePriceSort& sort, std::vector<int>& arrRows) {
    arrRows.clear();
    std::vector<CString> arrTerms;
    SageOrderPriceSuggest::SplitTerms(filter.strKeyword, arrTerms);
    if (arrTerms.empty()) {
        for (size_t i = 0; i < arrItems.size(); ++i)
            arrRows.push_back(static_cast<int>(i));
    }
    else {
        SageOrderPriceSuggest::FindMatches(arrSearchNames, arrTerms, arrRows);
    }
    std::vector<int> arrKept;
    arrKept.reserve(arrRows.size());
    for (int nRow : arrRows) {
        if (MatchesStock(arrItems[nRow], filter.nStock))
            arrKept.push_back(nRow);
    }
    std::sort(arrKept.begin(), arrKept.end(), SagePriceRowLess(arrItems, sort));
    arrRows.swap(arrKept);
}

int SagePriceCatalog::FindRowById(const std::vector<SagePriceItemDto>& arrItems, const std::vector<int>& arrRows, __int64 nId) {
    for (size_t i = 0; i < arrRows.size(); ++i) {
        if (arrItems[arrRows[i]].nId == nId)
            return static_cast<int>(i);
    }
    return SAGE_PRICE_NO_ROW;
}
