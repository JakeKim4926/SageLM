#pragma once

#include "app/core/price/SagePriceDefine.h"
#include "app/core/ledger/SageLedgerTypes.h"

struct SagePriceItemDto
{
    SagePriceItemDto() {
        nId = 0;
        bHasSalePrice = FALSE;
        nSalePrice = 0;
        bHasCostPrice = FALSE;
        nCostPrice = 0;
        nStock = SAGE_PRICE_STOCK_UNKNOWN;
    }

    __int64 nId;
    CString strItemName;
    BOOL bHasSalePrice;
    SageMoney nSalePrice;
    BOOL bHasCostPrice;
    SageMoney nCostPrice;
    SagePriceStock nStock;
    CString strLeadTime;
    CString strExpectedDate;
};

struct SagePriceFilter
{
    SagePriceFilter() {
        nStock = SAGE_PRICE_STOCK_FILTER_ALL;
    }

    CString strKeyword;
    SagePriceStockFilter nStock;
};

struct SagePriceSort
{
    SagePriceSort() {
        nColumn = SAGE_PRICE_SORT_NAME;
        bAscending = TRUE;
    }

    SagePriceSortColumn nColumn;
    BOOL bAscending;
};
