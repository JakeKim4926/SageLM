#include "pch.h"
#include "app/core/price/SagePriceItemEditor.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "app/core/ledger/SageLedgerRowEditor.h"
#include "app/core/import/SageCellConverter.h"
#include "app/common/SageIsoDate.h"

namespace {

CString Trimmed(const CString& strText) {
    return SageCellConverter::TrimImportText(strText);
}

void AddIssue(SagePriceInputField nField, const CString& strText, std::vector<SagePriceIssueDto>& arrIssues) {
    SagePriceIssueDto issue;
    issue.nField = nField;
    issue.strText = strText;
    arrIssues.push_back(issue);
}

void ParseMoneyField(const CString& strInput, SagePriceInputField nField, LPCWSTR pszLabel, BOOL& bHasValue,
                     SageMoney& nValue, std::vector<SagePriceIssueDto>& arrIssues) {
    SageFieldValue value;
    bHasValue = FALSE;
    nValue = 0;
    if (!SageLedgerRowEditor::ParseInput(SAGE_LEDGER_VIEW_COL_UNIT_PRICE, strInput, value)) {
        CString strText;
        strText.Format(SAGE_UI_PRICE_ISSUE_NUMBER_FORMAT, pszLabel);
        AddIssue(nField, strText, arrIssues);
        return;
    }
    bHasValue = value.bHasValue;
    nValue = value.nNumber;
}

}

SagePriceInputDto SagePriceItemEditor::BuildInput(const SagePriceItemDto& item) {
    SagePriceInputDto input;
    input.strItemName = item.strItemName;
    input.strSalePrice = item.bHasSalePrice ? SageLedgerFormatter::FormatMoney(item.nSalePrice) : CString();
    input.strCostPrice = item.bHasCostPrice ? SageLedgerFormatter::FormatMoney(item.nCostPrice) : CString();
    input.nStock = item.nStock;
    input.strLeadTime = item.strLeadTime;
    input.strExpectedDate = item.strExpectedDate;
    return input;
}

BOOL SagePriceItemEditor::IsSameInput(const SagePriceInputDto& left, const SagePriceInputDto& right) {
    return (left.strItemName == right.strItemName && left.strSalePrice == right.strSalePrice
        && left.strCostPrice == right.strCostPrice && left.nStock == right.nStock
        && left.strLeadTime == right.strLeadTime && left.strExpectedDate == right.strExpectedDate) ? TRUE : FALSE;
}

__int64 SagePriceItemEditor::FindDuplicateId(const std::vector<SagePriceItemDto>& arrItems, const CString& strItemName,
                                             __int64 nSelfId) {
    CString strName = Trimmed(strItemName);
    for (const SagePriceItemDto& item : arrItems) {
        if (item.nId != nSelfId && Trimmed(item.strItemName) == strName)
            return item.nId;
    }
    return 0;
}

BOOL SagePriceItemEditor::Validate(const SagePriceInputDto& input, __int64 nSelfId, const std::vector<SagePriceItemDto>& arrItems,
                                   SagePriceItemDto& outItem, std::vector<SagePriceIssueDto>& arrIssues) {
    arrIssues.clear();
    outItem = SagePriceItemDto();
    outItem.nId = nSelfId;
    outItem.strItemName = Trimmed(input.strItemName);
    if (outItem.strItemName.IsEmpty()) {
        AddIssue(SAGE_PRICE_INPUT_NAME, SAGE_UI_PRICE_ISSUE_NAME_EMPTY, arrIssues);
    }
    else {
        __int64 nDuplicateId = FindDuplicateId(arrItems, outItem.strItemName, nSelfId);
        if (nDuplicateId != 0) {
            AddIssue(SAGE_PRICE_INPUT_NAME, SAGE_UI_PRICE_ISSUE_DUPLICATE, arrIssues);
            arrIssues.back().nDuplicateId = nDuplicateId;
        }
    }
    ParseMoneyField(input.strSalePrice, SAGE_PRICE_INPUT_SALE, SAGE_UI_PRICE_FIELD_SALE, outItem.bHasSalePrice,
                    outItem.nSalePrice, arrIssues);
    ParseMoneyField(input.strCostPrice, SAGE_PRICE_INPUT_COST, SAGE_UI_PRICE_FIELD_COST, outItem.bHasCostPrice,
                    outItem.nCostPrice, arrIssues);
    outItem.nStock = input.nStock;
    outItem.strLeadTime = Trimmed(input.strLeadTime);
    outItem.strExpectedDate = Trimmed(input.strExpectedDate);
    if (!outItem.strExpectedDate.IsEmpty() && !SageIsoDate::IsValid(outItem.strExpectedDate))
        AddIssue(SAGE_PRICE_INPUT_EXPECTED_DATE, SAGE_UI_PRICE_ISSUE_DATE, arrIssues);
    return arrIssues.empty() ? TRUE : FALSE;
}
