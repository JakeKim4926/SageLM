#include "pch.h"
#include "app/core/statement/SageStatementDocument.h"
#include "app/core/statement/SageStatementAmount.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include <algorithm>

namespace {

bool IsLowerItem(const SageStatementItemDto& left, const SageStatementItemDto& right) {
    int nCompare = left.m_strOrderNo.Compare(right.m_strOrderNo);
    if (nCompare != 0)
        return nCompare < 0;
    return left.m_nOrderItemId < right.m_nOrderItemId;
}

BOOL ParseIsoDate(const CString& strIsoDate, int& nYear, int& nMonth, int& nDay) {
    return (swscanf_s(strIsoDate, SAGE_STATEMENT_ISO_DATE_PARSE_FORMAT, &nYear, &nMonth, &nDay) == SAGE_STATEMENT_DATE_FIELD_COUNT)
        ? TRUE : FALSE;
}

}

CString SageStatementDocument::BuildFileName(const SageStatementCustomerDto& customer, const CString& strIsoDate,
                                             int nFileNumber) {
    int nYear = 0;
    int nMonth = 0;
    int nDay = 0;
    ParseIsoDate(strIsoDate, nYear, nMonth, nDay);
    CString strName;
    if (nFileNumber < SAGE_STATEMENT_FIRST_DUPLICATE_NUMBER)
        strName.Format(SAGE_STATEMENT_FILE_NAME_FORMAT, customer.m_strFileShortName.GetString(), customer.m_strProfessor.GetString(),
                       nMonth, nDay, customer.m_strCompany.GetString());
    else
        strName.Format(SAGE_STATEMENT_FILE_NAME_DUPLICATE_FORMAT, customer.m_strFileShortName.GetString(),
                       customer.m_strProfessor.GetString(), nMonth, nDay, customer.m_strCompany.GetString(), nFileNumber);
    return strName;
}

void SageStatementDocument::BuildTargets(const std::vector<SageStatementSourceDto>& arrSources, SageStatementTargetsDto& outTargets) {
    outTargets = SageStatementTargetsDto();
    for (const SageStatementSourceDto& source : arrSources) {
        if (!source.m_bHasQuantity || !source.m_bHasUnitPrice) {
            ++outTargets.m_nMissingValueCount;
            continue;
        }
        int nRemaining = source.m_nQuantity - source.m_nIssuedQuantity;
        if (nRemaining <= 0)
            continue;
        SageStatementItemDto item;
        item.m_nOrderItemId = source.m_nOrderItemId;
        item.m_strOrderNo = source.m_strOrderNo;
        item.m_strItemName = source.m_strItemName;
        item.m_strUnit = source.m_strUnit;
        item.m_nQuantity = nRemaining;
        item.m_nUnitPrice = source.m_nUnitPrice;
        outTargets.m_arrItems.push_back(item);
    }
    std::stable_sort(outTargets.m_arrItems.begin(), outTargets.m_arrItems.end(), IsLowerItem);
}

CString SageStatementDocument::BuildDateText(const CString& strIsoDate) {
    int nYear = 0;
    int nMonth = 0;
    int nDay = 0;
    if (!ParseIsoDate(strIsoDate, nYear, nMonth, nDay))
        return strIsoDate;
    CString strText;
    strText.Format(SAGE_STATEMENT_DATE_TEXT_FORMAT, nYear, nMonth, nDay);
    return strText;
}

CString SageStatementDocument::BuildRecipientText(const CString& strFormalName) {
    CString strText;
    strText.Format(SAGE_STATEMENT_RECIPIENT_FORMAT, strFormalName.GetString());
    return strText;
}

CString SageStatementDocument::BuildAmountText(SageMoney nTotal) {
    CString strText;
    strText.Format(SAGE_STATEMENT_AMOUNT_FORMAT, SageLedgerFormatter::FormatMoney(nTotal).GetString());
    return strText;
}

SageStatementFileContentDto SageStatementDocument::BuildFileContent(const SageStatementCustomerDto& customer,
                                                                    const SageStatementDocumentDto& document) {
    SageStatementFileContentDto content;
    content.m_nSupply = CalcItemsSupply(document.m_arrLines);
    content.m_nTax = CalcStatementTax(content.m_nSupply);
    content.m_nTotal = CalcStatementTotal(content.m_nSupply);
    content.m_strDateText = BuildDateText(document.m_strDate);
    content.m_strRecipientText = BuildRecipientText(customer.m_strFormalName);
    content.m_strAmountText = BuildAmountText(content.m_nTotal);
    for (const SageStatementItemDto& item : document.m_arrLines) {
        SageStatementFileLineDto line;
        line.m_strItemName = item.m_strItemName;
        line.m_nQuantity = item.m_nQuantity;
        line.m_strUnit = item.m_strUnit;
        line.m_nUnitPrice = item.m_nUnitPrice;
        line.m_nSupply = CalcLineSupply(item);
        content.m_arrLines.push_back(line);
    }
    return content;
}

BOOL SageStatementDocument::HasCustomerNames(const SageStatementCustomerDto& customer) {
    CString strFormal = customer.m_strFormalName;
    CString strShort = customer.m_strFileShortName;
    strFormal.Trim();
    strShort.Trim();
    return (!strFormal.IsEmpty() && !strShort.IsEmpty()) ? TRUE : FALSE;
}
