#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/customer/SageCustomerSettings.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

SageCompanyNameDto MakeCompany(LPCWSTR pszLedger, LPCWSTR pszFormal, LPCWSTR pszShort) {
    SageCompanyNameDto company;
    company.strLedgerName = pszLedger;
    company.strFormalName = pszFormal;
    company.strFileShortName = pszShort;
    return company;
}

SageCustomerRuleDto MakeCustomer(LPCWSTR pszCompany, LPCWSTR pszProfessor, BOOL bSplitRule) {
    SageCustomerRuleDto customer;
    customer.strCompany = pszCompany;
    customer.strProfessor = pszProfessor;
    customer.bSplitRule = bSplitRule;
    return customer;
}

std::vector<SageCompanyNameDto> BuildCompanies() {
    std::vector<SageCompanyNameDto> arrCompanies;
    arrCompanies.push_back(MakeCompany(L"고대구로병원", L"고려대학교구로병원", L"고대구로"));
    arrCompanies.push_back(MakeCompany(L"고려대", L"고려대학교", L"고려대"));
    arrCompanies.push_back(MakeCompany(L"가톨릭대", L"", L""));
    arrCompanies.push_back(MakeCompany(L"셀루메드", L" ", L"셀루메드"));
    return arrCompanies;
}

std::vector<SageCustomerRuleDto> BuildCustomers() {
    std::vector<SageCustomerRuleDto> arrCustomers;
    arrCustomers.push_back(MakeCustomer(L"고대구로병원", L"최은서", TRUE));
    arrCustomers.push_back(MakeCustomer(L"고대구로병원", L"정하은", FALSE));
    arrCustomers.push_back(MakeCustomer(L"고려대", L"이수연", FALSE));
    return arrCustomers;
}

}

TEST_CLASS(SageCustomerSettingsTests) {
public:
    TEST_METHOD(SortCompanies_UsesCodePointOrder) {
        std::vector<SageCompanyNameDto> arrCompanies = BuildCompanies();
        SageCustomerSettings::SortCompanies(arrCompanies);
        Assert::AreEqual(L"가톨릭대", static_cast<LPCWSTR>(arrCompanies[0].strLedgerName));
        Assert::AreEqual(L"고대구로병원", static_cast<LPCWSTR>(arrCompanies[1].strLedgerName));
        Assert::AreEqual(L"고려대", static_cast<LPCWSTR>(arrCompanies[2].strLedgerName));
        Assert::AreEqual(L"셀루메드", static_cast<LPCWSTR>(arrCompanies[3].strLedgerName));
        std::vector<SageCustomerRuleDto> arrCustomers = BuildCustomers();
        arrCustomers.push_back(MakeCustomer(L"고대구로병원", L"김시온", FALSE));
        SageCustomerSettings::SortCustomers(arrCustomers);
        Assert::AreEqual(L"김시온", static_cast<LPCWSTR>(arrCustomers[0].strProfessor));
        Assert::AreEqual(L"이수연", static_cast<LPCWSTR>(arrCustomers[3].strProfessor));
    }

    TEST_METHOD(CountMissingFormalName_TreatsBlankAsMissing) {
        Assert::AreEqual(2, SageCustomerSettings::CountMissingFormalName(BuildCompanies()));
    }

    TEST_METHOD(FilterCompanies_MatchesAnyOfThreeNames) {
        std::vector<int> arrRows;
        SageCustomerSettings::FilterCompanies(BuildCompanies(), L"구로", arrRows);
        Assert::AreEqual(static_cast<size_t>(1), arrRows.size());
        Assert::AreEqual(0, arrRows[0]);
        SageCustomerSettings::FilterCompanies(BuildCompanies(), L"고려대학교", arrRows);
        Assert::AreEqual(static_cast<size_t>(2), arrRows.size());
        Assert::AreEqual(1, arrRows[1]);
        SageCustomerSettings::FilterCompanies(BuildCompanies(), L"", arrRows);
        Assert::AreEqual(static_cast<size_t>(4), arrRows.size());
    }

    TEST_METHOD(FilterCustomers_R_TS_3_SplitFilterAndKeyword) {
        std::vector<int> arrRows;
        SageCustomerSettings::FilterCustomers(BuildCustomers(), L"고대구로", SAGE_CUSTOMER_SPLIT_FILTER_ALL, arrRows);
        Assert::AreEqual(static_cast<size_t>(2), arrRows.size());
        SageCustomerSettings::FilterCustomers(BuildCustomers(), L"", SAGE_CUSTOMER_SPLIT_FILTER_ON, arrRows);
        Assert::AreEqual(static_cast<size_t>(1), arrRows.size());
        Assert::AreEqual(0, arrRows[0]);
        SageCustomerSettings::FilterCustomers(BuildCustomers(), L"이수연", SAGE_CUSTOMER_SPLIT_FILTER_OFF, arrRows);
        Assert::AreEqual(static_cast<size_t>(1), arrRows.size());
        Assert::AreEqual(2, arrRows[0]);
        int nOn = 0;
        int nOff = 0;
        SageCustomerSettings::CountSplitRules(BuildCustomers(), L"고대구로", nOn, nOff);
        Assert::AreEqual(1, nOn);
        Assert::AreEqual(1, nOff);
    }

    TEST_METHOD(ValidateNewCompany_R_TS_2_NeedsUniqueNameAndFormalName) {
        SageCompanyNameField nField = SAGE_COMPANY_FIELD_NONE;
        CString strError;
        Assert::IsTrue(SageCustomerSettings::ValidateNewCompany(MakeCompany(L" ", L"x", L""), BuildCompanies(), nField, strError) == FALSE);
        Assert::IsTrue(nField == SAGE_COMPANY_FIELD_LEDGER_NAME);
        Assert::IsTrue(SageCustomerSettings::ValidateNewCompany(MakeCompany(L"고려대 ", L"x", L""), BuildCompanies(), nField, strError) == FALSE);
        Assert::IsTrue(nField == SAGE_COMPANY_FIELD_LEDGER_NAME);
        Assert::IsTrue(SageCustomerSettings::ValidateNewCompany(MakeCompany(L"분당서울대병원", L"", L""), BuildCompanies(), nField, strError) == FALSE);
        Assert::IsTrue(nField == SAGE_COMPANY_FIELD_FORMAL_NAME);
        Assert::IsTrue(SageCustomerSettings::ValidateNewCompany(MakeCompany(L"분당서울대병원", L"분당서울대학교병원", L""), BuildCompanies(), nField, strError) == TRUE);
    }
};

}
