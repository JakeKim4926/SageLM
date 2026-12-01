#pragma once

#include "app/core/delivery/SageDeliveryDefine.h"
#include "app/core/import/SageImportDefine.h"

struct SageDeliveryItemDto
{
    SageDeliveryItemDto() {
        m_nOrderItemId = 0;
        m_nQuantity = 0;
        m_nUnitPrice = 0;
        m_bHasUnitPrice = FALSE;
        m_nStatus = SAGE_ORDER_STATUS_CONFIRMED;
        m_nReceived = SAGE_ORDER_RECEIVED_YES;
        m_bIssued = FALSE;
    }

    __int64 m_nOrderItemId;
    CString m_strCompany;
    CString m_strProfessor;
    CString m_strOrderNo;
    CString m_strItemName;
    CString m_strUnit;
    int m_nQuantity;
    SageMoney m_nUnitPrice;
    BOOL m_bHasUnitPrice;
    int m_nStatus;
    int m_nReceived;
    BOOL m_bIssued;
};

struct SageDeliveryBlockDto
{
    CString m_strProfessor;
    CString m_strDate;
    std::vector<SageDeliveryItemDto> m_arrItems;
};

struct SageDeliveryFileDto
{
    CString m_strCompany;
    std::vector<SageDeliveryBlockDto> m_arrBlocks;
};

struct SageDeliveryPageRangeDto
{
    SageDeliveryPageRangeDto() {
        m_nFirstLine = 0;
        m_nLineCount = 0;
        m_bLastPage = FALSE;
    }

    int m_nFirstLine;
    int m_nLineCount;
    BOOL m_bLastPage;
};

struct SageDeliveryNoticeDto
{
    SageDeliveryNoticeDto() {
        m_nQuoteCount = 0;
        m_nNotReceivedCount = 0;
        m_nIssuedCount = 0;
    }

    int m_nQuoteCount;
    int m_nNotReceivedCount;
    int m_nIssuedCount;
};

struct SageStoredPriceDto
{
    SageStoredPriceDto() {
        m_bHasSalePrice = FALSE;
        m_nSalePrice = 0;
    }

    BOOL m_bHasSalePrice;
    SageMoney m_nSalePrice;
};

struct SageDeliveryPriceCheckDto
{
    SageDeliveryPriceCheckDto() {
        m_nChange = SAGE_DELIVERY_PRICE_NEW;
        m_nNewPrice = 0;
        m_bHasStoredPrice = FALSE;
        m_nStoredPrice = 0;
        m_bApply = TRUE;
    }

    SageDeliveryPriceChange m_nChange;
    CString m_strItemName;
    CString m_strCompany;
    CString m_strProfessor;
    SageMoney m_nNewPrice;
    BOOL m_bHasStoredPrice;
    SageMoney m_nStoredPrice;
    BOOL m_bApply;
};

struct SageDeliveryPreparedDto
{
    std::vector<SageDeliveryFileDto> m_arrFiles;
    SageDeliveryNoticeDto m_notice;
    std::vector<SageDeliveryPriceCheckDto> m_arrPriceChecks;
};

struct SageDeliveryIssueRequestDto
{
    std::vector<SageDeliveryFileDto> m_arrFiles;
    std::vector<SageDeliveryPriceCheckDto> m_arrPriceChecks;
    CString m_strFolder;
    CString m_strCreatedDate;
};

struct SageDeliveryFileResultDto
{
    SageDeliveryFileResultDto() {
        m_bSaved = FALSE;
    }

    SageDeliveryFileDto m_file;
    CString m_strFilePath;
    BOOL m_bSaved;
    CString m_strError;
};

struct SageDeliveryIssueResultDto
{
    SageDeliveryIssueResultDto() {
        m_nSavedPriceCount = 0;
    }

    std::vector<SageDeliveryFileResultDto> m_arrFiles;
    int m_nSavedPriceCount;
    CString m_strPriceError;
};
