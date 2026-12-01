#include "pch.h"
#include "app/core/order/SageOrderPriceSuggest.h"

namespace {

BOOL ContainsAllTerms(const CString& strSearchName, const std::vector<CString>& arrTerms) {
    for (const CString& strTerm : arrTerms) {
        if (strSearchName.Find(strTerm) < 0)
            return FALSE;
    }
    return TRUE;
}

}

void SageOrderPriceSuggest::SplitTerms(const CString& strInput, std::vector<CString>& arrTerms) {
    arrTerms.clear();
    CString strLower = strInput;
    strLower.MakeLower();
    int nStart = 0;
    CString strToken = strLower.Tokenize(SAGE_ORDER_SUGGEST_SEPARATORS, nStart);
    while (nStart >= 0) {
        if (!strToken.IsEmpty())
            arrTerms.push_back(strToken);
        strToken = strLower.Tokenize(SAGE_ORDER_SUGGEST_SEPARATORS, nStart);
    }
}

void SageOrderPriceSuggest::BuildSearchNames(const std::vector<SageOrderPriceItemDto>& arrItems, std::vector<CString>& arrSearchNames) {
    arrSearchNames.clear();
    arrSearchNames.reserve(arrItems.size());
    for (const SageOrderPriceItemDto& item : arrItems) {
        CString strLower = item.strItemName;
        strLower.MakeLower();
        arrSearchNames.push_back(strLower);
    }
}

void SageOrderPriceSuggest::FindMatches(const std::vector<CString>& arrSearchNames, const std::vector<CString>& arrTerms,
                                        std::vector<int>& arrMatches) {
    arrMatches.clear();
    if (arrTerms.empty())
        return;
    for (size_t i = 0; i < arrSearchNames.size(); ++i) {
        if (ContainsAllTerms(arrSearchNames[i], arrTerms))
            arrMatches.push_back(static_cast<int>(i));
    }
}

void SageOrderPriceSuggest::BuildBoldMask(const CString& strName, const std::vector<CString>& arrTerms, std::vector<BOOL>& arrBold) {
    arrBold.assign(strName.GetLength(), FALSE);
    CString strLower = strName;
    strLower.MakeLower();
    for (const CString& strTerm : arrTerms) {
        int nFound = strLower.Find(strTerm);
        while (nFound >= 0) {
            for (int i = 0; i < strTerm.GetLength(); ++i)
                arrBold[nFound + i] = TRUE;
            nFound = strLower.Find(strTerm, nFound + strTerm.GetLength());
        }
    }
}
