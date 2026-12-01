#pragma once

#include "app/core/customer/SageCustomerDto.h"
#include <vector>

namespace SageCustomerSettings {
    CString TrimName(const CString& strName);
    void SortCompanies(std::vector<SageCompanyNameDto>& arrCompanies);
    void SortCustomers(std::vector<SageCustomerRuleDto>& arrCustomers);
    BOOL IsSameNames(const SageCompanyNameDto& left, const SageCompanyNameDto& right);
    int  CountMissingFormalName(const std::vector<SageCompanyNameDto>& arrCompanies);
    void FilterCompanies(const std::vector<SageCompanyNameDto>& arrCompanies, const CString& strKeyword, std::vector<int>& arrRows);
    void FilterCustomers(const std::vector<SageCustomerRuleDto>& arrCustomers, const CString& strKeyword,
                         SageCustomerSplitFilter nFilter, std::vector<int>& arrRows);
    void CountSplitRules(const std::vector<SageCustomerRuleDto>& arrCustomers, const CString& strKeyword, int& nOnCount, int& nOffCount);
    BOOL ValidateNewCompany(const SageCompanyNameDto& input, const std::vector<SageCompanyNameDto>& arrCompanies,
                            SageCompanyNameField& nErrorField, CString& strError);
}
