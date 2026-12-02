#pragma once

#include "app/core/order/SageOrderDto.h"
#include <vector>

namespace SageOrderPriceSuggest {
    void SplitTerms(const CString& strInput, std::vector<CString>& arrTerms);
    void BuildSearchNames(const std::vector<SageOrderPriceItemDto>& arrItems, std::vector<CString>& arrSearchNames);
    void FindMatches(const std::vector<CString>& arrSearchNames, const std::vector<CString>& arrTerms, std::vector<int>& arrMatches);
    void BuildBoldMask(const CString& strName, const std::vector<CString>& arrTerms, std::vector<BOOL>& arrBold);
}
