#pragma once

#include "app/core/price/SagePriceDto.h"
#include <vector>

enum SagePriceInputField
{
    SAGE_PRICE_INPUT_NONE,
    SAGE_PRICE_INPUT_NAME,
    SAGE_PRICE_INPUT_SALE,
    SAGE_PRICE_INPUT_COST,
    SAGE_PRICE_INPUT_EXPECTED_DATE
};

struct SagePriceInputDto
{
    SagePriceInputDto() {
        nStock = SAGE_PRICE_STOCK_UNKNOWN;
    }

    CString strItemName;
    CString strSalePrice;
    CString strCostPrice;
    SagePriceStock nStock;
    CString strLeadTime;
    CString strExpectedDate;
};

struct SagePriceIssueDto
{
    SagePriceIssueDto() {
        nField = SAGE_PRICE_INPUT_NONE;
        nDuplicateId = 0;
    }

    SagePriceInputField nField;
    CString strText;
    __int64 nDuplicateId;
};

namespace SagePriceItemEditor {
    SagePriceInputDto BuildInput(const SagePriceItemDto& item);
    BOOL IsSameInput(const SagePriceInputDto& left, const SagePriceInputDto& right);
    __int64 FindDuplicateId(const std::vector<SagePriceItemDto>& arrItems, const CString& strItemName, __int64 nSelfId);
    BOOL Validate(const SagePriceInputDto& input, __int64 nSelfId, const std::vector<SagePriceItemDto>& arrItems,
                  SagePriceItemDto& outItem, std::vector<SagePriceIssueDto>& arrIssues);
}
