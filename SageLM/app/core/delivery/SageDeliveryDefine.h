#pragma once

#include "SageDefine.h"

constexpr int SAGE_DELIVERY_LINES_PER_PAGE = 31;
constexpr int SAGE_DELIVERY_MIN_PAGE_COUNT = 1;
constexpr LPCWSTR SAGE_DELIVERY_FILE_NAME_FORMAT = L"%s 납품서 (%s).xls";
constexpr LPCWSTR SAGE_DELIVERY_PATH_SEPARATOR = L"\\";
constexpr LPCWSTR SAGE_UI_DELIVERY_STORE_MISSING = L"납품서 저장소가 연결되지 않았습니다.";
constexpr LPCWSTR SAGE_UI_DELIVERY_RECORD_FAILED_FORMAT = L"파일은 저장했지만 발행 기록을 남기지 못했습니다: %s";

enum SageDeliveryPriceChange
{
    SAGE_DELIVERY_PRICE_NEW,
    SAGE_DELIVERY_PRICE_DIFFERENT
};
