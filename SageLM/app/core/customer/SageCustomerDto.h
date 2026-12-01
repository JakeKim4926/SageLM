#pragma once

#include "SageDefine.h"

enum SageCustomerSplitFilter
{
    SAGE_CUSTOMER_SPLIT_FILTER_ALL,
    SAGE_CUSTOMER_SPLIT_FILTER_ON,
    SAGE_CUSTOMER_SPLIT_FILTER_OFF,
    SAGE_CUSTOMER_SPLIT_FILTER_COUNT
};

enum SageCompanyNameField
{
    SAGE_COMPANY_FIELD_NONE,
    SAGE_COMPANY_FIELD_LEDGER_NAME,
    SAGE_COMPANY_FIELD_FORMAL_NAME,
    SAGE_COMPANY_FIELD_FILE_SHORT_NAME
};

struct SageCompanyNameDto
{
    SageCompanyNameDto() {
        nProfessorCount = 0;
    }

    CString strLedgerName;
    CString strFormalName;
    CString strFileShortName;
    int nProfessorCount;
};

struct SageCustomerRuleDto
{
    SageCustomerRuleDto() {
        bSplitRule = FALSE;
    }

    CString strCompany;
    CString strProfessor;
    BOOL bSplitRule;
    CString strLastStatementDate;
};
