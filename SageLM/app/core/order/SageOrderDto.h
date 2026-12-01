#pragma once

#include "app/core/order/SageOrderDefine.h"
#include "app/core/import/SageImportDefine.h"

struct SageOrderHeaderDto
{
    SageOrderHeaderDto() {
        nStatus = SAGE_ORDER_STATUS_CONFIRMED;
    }

    CString strCompany;
    CString strProfessor;
    CString strOrderDate;
    CString strPrefix;
    CString strMemo;
    int nStatus;
};

struct SageOrderLineDto
{
    SageOrderLineDto() {
        bOrderNoEdited = FALSE;
    }

    CString strItemName;
    CString strQuantity;
    CString strUnit;
    CString strUnitPrice;
    CString strUnitCost;
    CString strOrderNo;
    BOOL bOrderNoEdited;
};

struct SageOrderPriceItemDto
{
    SageOrderPriceItemDto() {
        bHasSalePrice = FALSE;
        nSalePrice = 0;
        bHasCostPrice = FALSE;
        nCostPrice = 0;
    }

    CString strItemName;
    BOOL bHasSalePrice;
    SageMoney nSalePrice;
    BOOL bHasCostPrice;
    SageMoney nCostPrice;
};

struct SageOrderIssueDto
{
    SageOrderIssueDto() {
        nLine = SAGE_ORDER_HEADER_LINE;
        nField = SAGE_ORDER_FIELD_NONE;
    }

    int nLine;
    SageOrderLineField nField;
    CString strText;
};

struct SageOrderTotalsDto
{
    SageOrderTotalsDto() {
        nLineCount = 0;
        nSupply = 0;
        nTax = 0;
        nTotal = 0;
    }

    int nLineCount;
    SageMoney nSupply;
    SageMoney nTax;
    SageMoney nTotal;
};
