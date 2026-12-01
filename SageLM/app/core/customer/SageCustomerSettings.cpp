#include "pch.h"
#include "app/core/customer/SageCustomerSettings.h"
#include "app/core/import/SageCellConverter.h"
#include "app/core/order/SageOrderPriceSuggest.h"
#include <algorithm>

namespace {

bool IsLowerCompany(const SageCompanyNameDto& left, const SageCompanyNameDto& right) {
    return left.strLedgerName.Compare(right.strLedgerName) < 0;
}

bool IsLowerCustomer(const SageCustomerRuleDto& left, const SageCustomerRuleDto& right) {
    int nCompare = left.strCompany.Compare(right.strCompany);
    if (nCompare != 0)
        return nCompare < 0;
    return left.strProfessor.Compare(right.strProfessor) < 0;
}

BOOL ContainsAllTerms(const std::vector<CString>& arrTerms, const CString& strFirst, const CString& strSecond,
                      const CString& strThird) {
    CString strJoined = strFirst + SAGE_CUSTOMER_SEARCH_JOINER + strSecond + SAGE_CUSTOMER_SEARCH_JOINER + strThird;
    strJoined.MakeLower();
    for (const CString& strTerm : arrTerms) {
        if (strJoined.Find(strTerm) < 0)
            return FALSE;
    }
    return TRUE;
}

BOOL MatchesSplitFilter(const SageCustomerRuleDto& customer, SageCustomerSplitFilter nFilter) {
    if (nFilter == SAGE_CUSTOMER_SPLIT_FILTER_ON)
        return customer.bSplitRule;
    if (nFilter == SAGE_CUSTOMER_SPLIT_FILTER_OFF)
        return customer.bSplitRule ? FALSE : TRUE;
    return TRUE;
}

}

CString SageCustomerSettings::TrimName(const CString& strName) {
    return SageCellConverter::TrimImportText(strName);
}

void SageCustomerSettings::SortCompanies(std::vector<SageCompanyNameDto>& arrCompanies) {
    std::stable_sort(arrCompanies.begin(), arrCompanies.end(), IsLowerCompany);
}

void SageCustomerSettings::SortCustomers(std::vector<SageCustomerRuleDto>& arrCustomers) {
    std::stable_sort(arrCustomers.begin(), arrCustomers.end(), IsLowerCustomer);
}

BOOL SageCustomerSettings::IsSameNames(const SageCompanyNameDto& left, const SageCompanyNameDto& right) {
    return (left.strLedgerName == right.strLedgerName && left.strFormalName == right.strFormalName
        && left.strFileShortName == right.strFileShortName) ? TRUE : FALSE;
}

int SageCustomerSettings::CountMissingFormalName(const std::vector<SageCompanyNameDto>& arrCompanies) {
    int nCount = 0;
    for (const SageCompanyNameDto& company : arrCompanies) {
        if (TrimName(company.strFormalName).IsEmpty())
            ++nCount;
    }
    return nCount;
}

void SageCustomerSettings::FilterCompanies(const std::vector<SageCompanyNameDto>& arrCompanies, const CString& strKeyword,
                                           std::vector<int>& arrRows) {
    arrRows.clear();
    std::vector<CString> arrTerms;
    SageOrderPriceSuggest::SplitTerms(strKeyword, arrTerms);
    for (size_t i = 0; i < arrCompanies.size(); ++i) {
        const SageCompanyNameDto& company = arrCompanies[i];
        if (ContainsAllTerms(arrTerms, company.strLedgerName, company.strFormalName, company.strFileShortName))
            arrRows.push_back(static_cast<int>(i));
    }
}

void SageCustomerSettings::FilterCustomers(const std::vector<SageCustomerRuleDto>& arrCustomers, const CString& strKeyword,
                                           SageCustomerSplitFilter nFilter, std::vector<int>& arrRows) {
    arrRows.clear();
    std::vector<CString> arrTerms;
    SageOrderPriceSuggest::SplitTerms(strKeyword, arrTerms);
    for (size_t i = 0; i < arrCustomers.size(); ++i) {
        const SageCustomerRuleDto& customer = arrCustomers[i];
        if (MatchesSplitFilter(customer, nFilter)
            && ContainsAllTerms(arrTerms, customer.strCompany, customer.strProfessor, CString()))
            arrRows.push_back(static_cast<int>(i));
    }
}

void SageCustomerSettings::CountSplitRules(const std::vector<SageCustomerRuleDto>& arrCustomers, const CString& strKeyword,
                                           int& nOnCount, int& nOffCount) {
    nOnCount = 0;
    nOffCount = 0;
    std::vector<int> arrRows;
    FilterCustomers(arrCustomers, strKeyword, SAGE_CUSTOMER_SPLIT_FILTER_ALL, arrRows);
    for (int nRow : arrRows) {
        if (arrCustomers[nRow].bSplitRule)
            ++nOnCount;
        else
            ++nOffCount;
    }
}

BOOL SageCustomerSettings::ValidateNewCompany(const SageCompanyNameDto& input, const std::vector<SageCompanyNameDto>& arrCompanies,
                                              SageCompanyNameField& nErrorField, CString& strError) {
    nErrorField = SAGE_COMPANY_FIELD_NONE;
    strError.Empty();
    CString strLedgerName = TrimName(input.strLedgerName);
    if (strLedgerName.IsEmpty()) {
        nErrorField = SAGE_COMPANY_FIELD_LEDGER_NAME;
        strError = SAGE_UI_CUSTOMER_ISSUE_LEDGER_EMPTY;
        return FALSE;
    }
    for (const SageCompanyNameDto& company : arrCompanies) {
        if (TrimName(company.strLedgerName) == strLedgerName) {
            nErrorField = SAGE_COMPANY_FIELD_LEDGER_NAME;
            strError = SAGE_UI_CUSTOMER_ISSUE_LEDGER_DUPLICATE;
            return FALSE;
        }
    }
    if (TrimName(input.strFormalName).IsEmpty()) {
        nErrorField = SAGE_COMPANY_FIELD_FORMAL_NAME;
        strError = SAGE_UI_CUSTOMER_ISSUE_FORMAL_EMPTY;
        return FALSE;
    }
    return TRUE;
}
