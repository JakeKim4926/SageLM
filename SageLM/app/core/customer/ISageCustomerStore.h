#pragma once

#include "app/core/customer/SageCustomerDto.h"
#include <vector>

class ISageCustomerStore
{
public:
    virtual ~ISageCustomerStore() {}

    virtual BOOL LoadCompanyNames(std::vector<SageCompanyNameDto>& arrCompanies, CString& strError) = 0;
    virtual BOOL LoadCustomerRules(std::vector<SageCustomerRuleDto>& arrCustomers, CString& strError) = 0;
    virtual BOOL SaveCompanyNames(const std::vector<SageCompanyNameDto>& arrCompanies, CString& strError) = 0;
    virtual BOOL SaveCustomerRules(const std::vector<SageCustomerRuleDto>& arrCustomers, CString& strError) = 0;
};
