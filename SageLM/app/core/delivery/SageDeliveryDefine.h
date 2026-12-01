#pragma once

#include "SageDefine.h"

constexpr int SAGE_DELIVERY_LINES_PER_PAGE = 31;
constexpr int SAGE_DELIVERY_MIN_PAGE_COUNT = 1;
constexpr LPCWSTR SAGE_DELIVERY_FILE_NAME_FORMAT = L"%s 납품서 (%s).xls";

enum SageDeliveryPriceChange
{
    SAGE_DELIVERY_PRICE_NEW,
    SAGE_DELIVERY_PRICE_DIFFERENT
};
