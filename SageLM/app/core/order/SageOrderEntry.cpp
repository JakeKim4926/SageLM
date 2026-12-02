#include "pch.h"
#include "app/core/order/SageOrderEntry.h"
#include "app/core/order/SageOrderNumber.h"
#include "app/core/ledger/SageLedgerRowEditor.h"
#include "app/core/import/SageCellConverter.h"
#include "app/common/SageIsoDate.h"
#include <set>

namespace {

CString Trimmed(const CString& strText) {
    return SageCellConverter::TrimImportText(strText);
}

void AddIssue(std::vector<SageOrderIssueDto>& arrIssues, int nLine, SageOrderLineField nField, const CString& strText) {
    SageOrderIssueDto issue;
    issue.nLine = nLine;
    issue.nField = nField;
    issue.strText = strText;
    arrIssues.push_back(issue);
}

void AddLineIssue(std::vector<SageOrderIssueDto>& arrIssues, int nLine, SageOrderLineField nField, LPCWSTR pszFormat) {
    CString strText;
    strText.Format(pszFormat, nLine + 1);
    AddIssue(arrIssues, nLine, nField, strText);
}

void CheckNumber(std::vector<SageOrderIssueDto>& arrIssues, int nLine, SageOrderLineField nField, int nColumn,
                 const CString& strInput, LPCWSTR pszLabel) {
    SageFieldValue value;
    if (SageLedgerRowEditor::ParseInput(nColumn, strInput, value))
        return;
    CString strText;
    strText.Format(SAGE_UI_ORDER_ISSUE_NUMBER_FORMAT, nLine + 1, pszLabel);
    AddIssue(arrIssues, nLine, nField, strText);
}

void SetText(SageFieldValue& field, const CString& strText) {
    field = SageFieldValue();
    CString strValue = Trimmed(strText);
    if (strValue.IsEmpty())
        return;
    field.bHasValue = TRUE;
    field.strText = strValue;
}

void SetParsed(SageLedgerRecord& record, int nColumn, const CString& strInput) {
    SageFieldValue value;
    if (SageLedgerRowEditor::ParseInput(nColumn, strInput, value))
        record.arrFields[nColumn] = value;
}

}

BOOL SageOrderEntry::IsBlankLine(const SageOrderLineDto& line) {
    return (Trimmed(line.strItemName).IsEmpty() && Trimmed(line.strQuantity).IsEmpty()
        && Trimmed(line.strUnit).IsEmpty() && Trimmed(line.strUnitPrice).IsEmpty()
        && Trimmed(line.strUnitCost).IsEmpty()) ? TRUE : FALSE;
}

void SageOrderEntry::RenumberLines(const CString& strPrefix, std::vector<SageOrderLineDto>& arrLines) {
    for (size_t i = 0; i < arrLines.size(); ++i) {
        if (!arrLines[i].bOrderNoEdited)
            arrLines[i].strOrderNo = SageOrderNumber::BuildItemNumber(strPrefix, static_cast<int>(i));
    }
}

void SageOrderEntry::Validate(const SageOrderHeaderDto& header, const std::vector<SageOrderLineDto>& arrLines,
                              std::vector<SageOrderIssueDto>& outIssues) {
    outIssues.clear();
    if (Trimmed(header.strCompany).IsEmpty())
        AddIssue(outIssues, SAGE_ORDER_HEADER_LINE, SAGE_ORDER_FIELD_COMPANY, SAGE_UI_ORDER_ISSUE_COMPANY);
    if (!SageIsoDate::IsValid(Trimmed(header.strOrderDate)))
        AddIssue(outIssues, SAGE_ORDER_HEADER_LINE, SAGE_ORDER_FIELD_DATE, SAGE_UI_ORDER_ISSUE_DATE);

    std::set<CString> setOrderNos;
    int nFilledLines = 0;
    for (size_t i = 0; i < arrLines.size(); ++i) {
        const SageOrderLineDto& line = arrLines[i];
        if (IsBlankLine(line))
            continue;
        ++nFilledLines;
        int nLine = static_cast<int>(i);
        if (Trimmed(line.strItemName).IsEmpty())
            AddLineIssue(outIssues, nLine, SAGE_ORDER_FIELD_ITEM_NAME, SAGE_UI_ORDER_ISSUE_ITEM_NAME_FORMAT);
        if (Trimmed(line.strQuantity).IsEmpty())
            AddLineIssue(outIssues, nLine, SAGE_ORDER_FIELD_QUANTITY, SAGE_UI_ORDER_ISSUE_QUANTITY_EMPTY_FORMAT);
        else
            CheckNumber(outIssues, nLine, SAGE_ORDER_FIELD_QUANTITY, SAGE_LEDGER_VIEW_COL_QUANTITY, line.strQuantity,
                        SAGE_UI_ORDER_LABEL_QUANTITY);
        CheckNumber(outIssues, nLine, SAGE_ORDER_FIELD_UNIT_PRICE, SAGE_LEDGER_VIEW_COL_UNIT_PRICE, line.strUnitPrice,
                    SAGE_UI_ORDER_LABEL_UNIT_PRICE);
        CheckNumber(outIssues, nLine, SAGE_ORDER_FIELD_UNIT_COST, SAGE_LEDGER_VIEW_COL_UNIT_COST, line.strUnitCost,
                    SAGE_UI_ORDER_LABEL_UNIT_COST);
        CString strOrderNo = Trimmed(line.strOrderNo);
        if (strOrderNo.IsEmpty())
            AddLineIssue(outIssues, nLine, SAGE_ORDER_FIELD_ORDER_NO, SAGE_UI_ORDER_ISSUE_ORDER_NO_EMPTY_FORMAT);
        else if (!setOrderNos.insert(strOrderNo).second)
            AddLineIssue(outIssues, nLine, SAGE_ORDER_FIELD_ORDER_NO, SAGE_UI_ORDER_ISSUE_ORDER_NO_REPEATED_FORMAT);
    }
    if (nFilledLines == 0)
        AddIssue(outIssues, SAGE_ORDER_HEADER_LINE, SAGE_ORDER_FIELD_ITEM_NAME, SAGE_UI_ORDER_ISSUE_NO_LINES);
}

void SageOrderEntry::AddExistingOrderNoIssues(const std::vector<SageOrderLineDto>& arrLines,
                                              const std::vector<CString>& arrExistingNos,
                                              std::vector<SageOrderIssueDto>& ioIssues) {
    std::set<CString> setExisting(arrExistingNos.begin(), arrExistingNos.end());
    for (size_t i = 0; i < arrLines.size(); ++i) {
        if (!IsBlankLine(arrLines[i]) && setExisting.count(Trimmed(arrLines[i].strOrderNo)) != 0)
            AddLineIssue(ioIssues, static_cast<int>(i), SAGE_ORDER_FIELD_ORDER_NO, SAGE_UI_ORDER_ISSUE_ORDER_NO_EXISTS_FORMAT);
    }
}

CString SageOrderEntry::BuildIssueSummary(const std::vector<SageOrderIssueDto>& arrIssues) {
    if (arrIssues.empty())
        return CString();
    CString strPreview;
    for (size_t i = 0; i < arrIssues.size() && i < static_cast<size_t>(SAGE_ORDER_ISSUE_PREVIEW_COUNT); ++i) {
        if (i > 0)
            strPreview += SAGE_UI_ORDER_ISSUE_SEPARATOR;
        strPreview += arrIssues[i].strText;
    }
    CString strSummary;
    strSummary.Format(SAGE_UI_ORDER_ISSUE_SUMMARY_FORMAT, static_cast<int>(arrIssues.size()), static_cast<LPCWSTR>(strPreview));
    return strSummary;
}

SageLedgerRecord SageOrderEntry::BuildRecord(const SageOrderHeaderDto& header, const SageOrderLineDto& line) {
    SageLedgerRecord record;
    record.nStatus = header.nStatus;
    record.nReceived = SAGE_ORDER_RECEIVED_NO;
    SetText(record.arrFields[SAGE_LEDGER_VIEW_COL_ORDER_DATE], header.strOrderDate);
    SetText(record.arrFields[SAGE_LEDGER_VIEW_COL_COMPANY], header.strCompany);
    SetText(record.arrFields[SAGE_LEDGER_VIEW_COL_PROFESSOR], header.strProfessor);
    SetText(record.arrFields[SAGE_LEDGER_VIEW_COL_ORDER_NO], line.strOrderNo);
    SetText(record.arrFields[SAGE_LEDGER_VIEW_COL_ITEM_NAME], line.strItemName);
    SetText(record.arrFields[SAGE_LEDGER_VIEW_COL_UNIT], line.strUnit);
    SetText(record.arrFields[SAGE_LEDGER_VIEW_COL_MEMO], header.strMemo);
    SetParsed(record, SAGE_LEDGER_VIEW_COL_QUANTITY, line.strQuantity);
    SetParsed(record, SAGE_LEDGER_VIEW_COL_UNIT_PRICE, line.strUnitPrice);
    SetParsed(record, SAGE_LEDGER_VIEW_COL_UNIT_COST, line.strUnitCost);
    if (record.arrFields[SAGE_LEDGER_VIEW_COL_UNIT_COST].bHasValue)
        record.arrFields[SAGE_LEDGER_VIEW_COL_PURCHASE_QUANTITY] = record.arrFields[SAGE_LEDGER_VIEW_COL_QUANTITY];
    SageLedgerRowEditor::ApplyCalculatedFields(record);
    return record;
}

void SageOrderEntry::BuildRecords(const SageOrderHeaderDto& header, const std::vector<SageOrderLineDto>& arrLines,
                                  std::vector<SageLedgerRecord>& outRecords) {
    outRecords.clear();
    for (const SageOrderLineDto& line : arrLines) {
        if (!IsBlankLine(line))
            outRecords.push_back(BuildRecord(header, line));
    }
}

SageOrderTotalsDto SageOrderEntry::CalcTotals(const std::vector<SageOrderLineDto>& arrLines) {
    SageOrderTotalsDto totals;
    SageOrderHeaderDto header;
    for (const SageOrderLineDto& line : arrLines) {
        if (IsBlankLine(line))
            continue;
        ++totals.nLineCount;
        SageLedgerRecord record = BuildRecord(header, line);
        totals.nSupply += record.arrFields[SAGE_LEDGER_VIEW_COL_SUPPLY].nNumber;
        totals.nTax += record.arrFields[SAGE_LEDGER_VIEW_COL_VAT].nNumber;
        totals.nTotal += record.arrFields[SAGE_LEDGER_VIEW_COL_TOTAL].nNumber;
    }
    return totals;
}
