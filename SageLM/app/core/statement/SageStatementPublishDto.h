#pragma once

#include "app/core/statement/SageStatementDto.h"

struct SageStatementSourceDto
{
    SageStatementSourceDto() {
        m_nOrderItemId = 0;
        m_bHasQuantity = FALSE;
        m_nQuantity = 0;
        m_bHasUnitPrice = FALSE;
        m_nUnitPrice = 0;
        m_nIssuedQuantity = 0;
    }

    __int64 m_nOrderItemId;
    CString m_strOrderNo;
    CString m_strItemName;
    CString m_strUnit;
    BOOL m_bHasQuantity;
    int m_nQuantity;
    BOOL m_bHasUnitPrice;
    SageMoney m_nUnitPrice;
    int m_nIssuedQuantity;
};

struct SageStatementTargetsDto
{
    SageStatementTargetsDto() {
        m_nMissingValueCount = 0;
    }

    std::vector<SageStatementItemDto> m_arrItems;
    int m_nMissingValueCount;
};

struct SageStatementCustomerDto
{
    CString m_strCompany;
    CString m_strProfessor;
    CString m_strFormalName;
    CString m_strFileShortName;
};

struct SageStatementDocumentDto
{
    CString m_strDate;
    std::vector<SageStatementItemDto> m_arrLines;
};

struct SageStatementFileLineDto
{
    SageStatementFileLineDto() {
        m_nQuantity = 0;
        m_nUnitPrice = 0;
        m_nSupply = 0;
    }

    CString m_strItemName;
    int m_nQuantity;
    CString m_strUnit;
    SageMoney m_nUnitPrice;
    SageMoney m_nSupply;
};

struct SageStatementFileContentDto
{
    SageStatementFileContentDto() {
        m_nSupply = 0;
        m_nTax = 0;
        m_nTotal = 0;
    }

    CString m_strDateText;
    CString m_strRecipientText;
    CString m_strAmountText;
    std::vector<SageStatementFileLineDto> m_arrLines;
    SageMoney m_nSupply;
    SageMoney m_nTax;
    SageMoney m_nTotal;
};

struct SageStatementPublishRequestDto
{
    SageStatementCustomerDto m_customer;
    CString m_strFolder;
    std::vector<SageStatementDocumentDto> m_arrDocuments;
};

struct SageStatementFileResultDto
{
    SageStatementFileResultDto() {
        m_nTotal = 0;
        m_bSaved = FALSE;
    }

    CString m_strDate;
    CString m_strFileName;
    CString m_strFilePath;
    SageMoney m_nTotal;
    BOOL m_bSaved;
    CString m_strError;
};

struct SageStatementPublishResultDto
{
    CString m_strError;
    std::vector<SageStatementFileResultDto> m_arrFiles;
};
