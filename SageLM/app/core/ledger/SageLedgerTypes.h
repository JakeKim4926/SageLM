#pragma once

#include "app/core/import/SageImportTypes.h"
#include "app/core/workflow/SageWorkflowResultTable.h"
#include "SageDefine.h"

enum SageLedgerViewColumn
{
    SAGE_LEDGER_VIEW_COL_CHECK,
    SAGE_LEDGER_VIEW_COL_STATUS,
    SAGE_LEDGER_VIEW_COL_RECEIVED,
    SAGE_LEDGER_VIEW_COL_ORDER_DATE,
    SAGE_LEDGER_VIEW_COL_COMPANY,
    SAGE_LEDGER_VIEW_COL_PROFESSOR,
    SAGE_LEDGER_VIEW_COL_ORDER_NO,
    SAGE_LEDGER_VIEW_COL_ITEM_NAME,
    SAGE_LEDGER_VIEW_COL_QUANTITY,
    SAGE_LEDGER_VIEW_COL_UNIT,
    SAGE_LEDGER_VIEW_COL_UNIT_PRICE,
    SAGE_LEDGER_VIEW_COL_SUPPLY,
    SAGE_LEDGER_VIEW_COL_VAT,
    SAGE_LEDGER_VIEW_COL_TOTAL,
    SAGE_LEDGER_VIEW_COL_PREPAID_YEAR,
    SAGE_LEDGER_VIEW_COL_PREPAID_MONTH,
    SAGE_LEDGER_VIEW_COL_PREPAID_DAY,
    SAGE_LEDGER_VIEW_COL_INVOICE_YEAR,
    SAGE_LEDGER_VIEW_COL_INVOICE_MONTH,
    SAGE_LEDGER_VIEW_COL_INVOICE_DAY,
    SAGE_LEDGER_VIEW_COL_INVOICE_ISSUER,
    SAGE_LEDGER_VIEW_COL_PREPAY_SETTLEMENT,
    SAGE_LEDGER_VIEW_COL_COLLECTION,
    SAGE_LEDGER_VIEW_COL_COLLECTION_DATE,
    SAGE_LEDGER_VIEW_COL_PAYMENT_METHOD,
    SAGE_LEDGER_VIEW_COL_PURCHASE_QUANTITY,
    SAGE_LEDGER_VIEW_COL_UNIT_COST,
    SAGE_LEDGER_VIEW_COL_COST_AMOUNT,
    SAGE_LEDGER_VIEW_COL_PROFIT_RATE,
    SAGE_LEDGER_VIEW_COL_CATEGORY,
    SAGE_LEDGER_VIEW_COL_PURCHASE_INVOICE_DATE,
    SAGE_LEDGER_VIEW_COL_SUPPLIER,
    SAGE_LEDGER_VIEW_COL_PURCHASE_ORDER_DATE,
    SAGE_LEDGER_VIEW_COL_RECEIVING_NOTE,
    SAGE_LEDGER_VIEW_COL_MEMO,
    SAGE_LEDGER_VIEW_COL_COUNT
};

enum SageLedgerGroup
{
    SAGE_LEDGER_GROUP_ORDER,
    SAGE_LEDGER_GROUP_SALE,
    SAGE_LEDGER_GROUP_PREPAID,
    SAGE_LEDGER_GROUP_PAYMENT,
    SAGE_LEDGER_GROUP_PURCHASE,
    SAGE_LEDGER_GROUP_COUNT
};

enum SageLedgerStatusFilter
{
    SAGE_LEDGER_STATUS_ALL,
    SAGE_LEDGER_STATUS_QUOTE,
    SAGE_LEDGER_STATUS_CONFIRMED
};

enum SageLedgerReceivedFilter
{
    SAGE_LEDGER_RECEIVED_ALL,
    SAGE_LEDGER_RECEIVED_NO,
    SAGE_LEDGER_RECEIVED_YES
};

enum SageLedgerUpdateKind
{
    SAGE_LEDGER_UPDATE_RECEIVE,
    SAGE_LEDGER_UPDATE_UNRECEIVE,
    SAGE_LEDGER_UPDATE_CONFIRM,
    SAGE_LEDGER_UPDATE_QUOTE,
    SAGE_LEDGER_UPDATE_DELETE
};

enum SageLedgerFieldKind
{
    SAGE_LEDGER_FIELD_NONE,
    SAGE_LEDGER_FIELD_TEXT,
    SAGE_LEDGER_FIELD_MONEY,
    SAGE_LEDGER_FIELD_INTEGER,
    SAGE_LEDGER_FIELD_PLAIN_INTEGER,
    SAGE_LEDGER_FIELD_PERCENT
};

struct SageLedgerColumnSpec
{
    LPCWSTR pszLetter;
    LPCWSTR pszLabel;
    int nWidth;
    SageColumnAlign nAlign;
    int nGroup;
    SageLedgerFieldKind nKind;
};

struct SageLedgerFilter
{
    SageLedgerFilter() {
        nStatus = SAGE_LEDGER_STATUS_ALL;
        nReceived = SAGE_LEDGER_RECEIVED_ALL;
    }

    CString strDateFrom;
    CString strDateTo;
    CString strCompany;
    CString strProfessor;
    CString strItemName;
    CString strOrderNo;
    SageLedgerStatusFilter nStatus;
    SageLedgerReceivedFilter nReceived;
};

struct SageLedgerSort
{
    SageLedgerSort() {
        nColumn = SAGE_LEDGER_VIEW_COL_ORDER_DATE;
        bAscending = FALSE;
    }

    int nColumn;
    BOOL bAscending;
};

struct SageLedgerSummary
{
    SageLedgerSummary() {
        nCount = 0;
        nSupplySum = 0;
        nTotalSum = 0;
        nQuoteCount = 0;
        nConfirmedCount = 0;
        nNotReceivedCount = 0;
        nReceivedCount = 0;
    }

    int nCount;
    SageMoney nSupplySum;
    SageMoney nTotalSum;
    int nQuoteCount;
    int nConfirmedCount;
    int nNotReceivedCount;
    int nReceivedCount;
};

struct SageLedgerRecord
{
    SageLedgerRecord() {
        nId = 0;
        nStatus = 0;
        nReceived = 0;
        arrFields.resize(SAGE_LEDGER_VIEW_COL_COUNT);
    }

    __int64 nId;
    int nStatus;
    int nReceived;
    std::vector<SageFieldValue> arrFields;
};

struct SageLedgerCustomerPair
{
    CString strCompany;
    CString strProfessor;
};

struct SageLedgerEditOptions
{
    std::vector<CString> arrCompanies;
    std::vector<SageLedgerCustomerPair> arrCustomers;
    std::vector<CString> arrUnits;
    std::vector<CString> arrPaymentMethods;
};

struct SageLedgerCustomerOptions
{
    std::vector<CString> arrCompanies;
    std::vector<CString> arrProfessors;
};
