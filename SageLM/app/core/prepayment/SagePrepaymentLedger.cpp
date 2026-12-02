#include "pch.h"
#include "app/core/prepayment/SagePrepaymentLedger.h"
#include "app/core/prepayment/SagePrepaymentDefine.h"
#include "app/core/order/SageOrderPriceSuggest.h"
#include <algorithm>

namespace {

bool IsLowerBalance(const SagePrepaymentBalanceDto& left, const SagePrepaymentBalanceDto& right) {
    int nCompare = left.strCompany.Compare(right.strCompany);
    if (nCompare != 0)
        return nCompare < 0;
    return left.strProfessor.Compare(right.strProfessor) < 0;
}

BOOL ContainsAllTerms(const std::vector<CString>& arrTerms, const SagePrepaymentBalanceDto& balance) {
    CString strJoined = balance.strCompany + SAGE_CUSTOMER_SEARCH_JOINER + balance.strProfessor;
    strJoined.MakeLower();
    for (const CString& strTerm : arrTerms) {
        if (strJoined.Find(strTerm) < 0)
            return FALSE;
    }
    return TRUE;
}

BOOL MatchesFilter(const SagePrepaymentBalanceDto& balance, SagePrepaymentFilter nFilter) {
    SageMoney nBalance = SagePrepaymentLedger::CalcBalance(balance);
    if (nFilter == SAGE_PREPAYMENT_FILTER_POSITIVE)
        return (nBalance > 0) ? TRUE : FALSE;
    if (nFilter == SAGE_PREPAYMENT_FILTER_NEGATIVE)
        return (nBalance < 0) ? TRUE : FALSE;
    return TRUE;
}

CString FormatDatePart(const SagePrepaymentNumberDto& part) {
    if (!part.bHasValue)
        return part.strRaw;
    CString strText;
    strText.Format(SAGE_PREPAYMENT_DATE_PART_FORMAT, part.nValue);
    return strText;
}

}

SageMoney SagePrepaymentLedger::CalcBalance(const SagePrepaymentBalanceDto& balance) {
    return balance.nDepositTotal - balance.nSettleTotal;
}

void SagePrepaymentLedger::SortBalances(std::vector<SagePrepaymentBalanceDto>& arrBalances) {
    std::stable_sort(arrBalances.begin(), arrBalances.end(), IsLowerBalance);
}

void SagePrepaymentLedger::FilterBalances(const std::vector<SagePrepaymentBalanceDto>& arrBalances, const CString& strKeyword,
                                          SagePrepaymentFilter nFilter, std::vector<int>& arrRows) {
    arrRows.clear();
    std::vector<CString> arrTerms;
    SageOrderPriceSuggest::SplitTerms(strKeyword, arrTerms);
    for (size_t i = 0; i < arrBalances.size(); ++i) {
        if (MatchesFilter(arrBalances[i], nFilter) && ContainsAllTerms(arrTerms, arrBalances[i]))
            arrRows.push_back(static_cast<int>(i));
    }
}

void SagePrepaymentLedger::CountFilters(const std::vector<SagePrepaymentBalanceDto>& arrBalances, const CString& strKeyword,
                                        int (&arrCounts)[SAGE_PREPAYMENT_FILTER_COUNT]) {
    for (int nFilter = 0; nFilter < SAGE_PREPAYMENT_FILTER_COUNT; ++nFilter) {
        std::vector<int> arrRows;
        FilterBalances(arrBalances, strKeyword, static_cast<SagePrepaymentFilter>(nFilter), arrRows);
        arrCounts[nFilter] = static_cast<int>(arrRows.size());
    }
}

SageMoney SagePrepaymentLedger::SumBalances(const std::vector<SagePrepaymentBalanceDto>& arrBalances,
                                            const std::vector<int>& arrRows) {
    SageMoney nSum = 0;
    for (int nRow : arrRows)
        nSum += CalcBalance(arrBalances[nRow]);
    return nSum;
}

CString SagePrepaymentLedger::FormatSettleDate(const CString& strStored) {
    int nYear = 0;
    int nMonth = 0;
    int nDay = 0;
    if (swscanf_s(strStored, SAGE_PREPAYMENT_SETTLE_DATE_PARSE_FORMAT, &nYear, &nMonth, &nDay) != SAGE_PREPAYMENT_DATE_FIELD_COUNT)
        return strStored;
    CString strCanonical;
    strCanonical.Format(SAGE_PREPAYMENT_SETTLE_DATE_STORE_FORMAT, nYear, nMonth, nDay);
    if (strCanonical != strStored)
        return strStored;
    CString strIso;
    strIso.Format(SAGE_PREPAYMENT_ISO_DATE_FORMAT, nYear, nMonth, nDay);
    return strIso;
}

CString SagePrepaymentLedger::FormatDepositDate(const SagePrepaymentDepositDto& deposit) {
    if (deposit.year.bHasValue && deposit.month.bHasValue && deposit.day.bHasValue) {
        LONGLONG nYear = deposit.year.nValue;
        if (nYear >= 0 && nYear < SAGE_PREPAYMENT_TWO_DIGIT_YEAR_LIMIT)
            nYear += SAGE_PREPAYMENT_TWO_DIGIT_YEAR_BASE;
        CString strIso;
        strIso.Format(SAGE_PREPAYMENT_ISO_DATE_FORMAT, static_cast<int>(nYear), static_cast<int>(deposit.month.nValue),
                      static_cast<int>(deposit.day.nValue));
        return strIso;
    }
    CString strText;
    for (const SagePrepaymentNumberDto* pPart : { &deposit.year, &deposit.month, &deposit.day }) {
        CString strPart = FormatDatePart(*pPart);
        if (strPart.IsEmpty())
            continue;
        if (!strText.IsEmpty())
            strText += SAGE_PREPAYMENT_DATE_PART_SEPARATOR;
        strText += strPart;
    }
    return strText;
}
