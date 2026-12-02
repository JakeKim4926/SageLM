#include "pch.h"
#include "app/core/prepayment/SagePrepaymentEditor.h"
#include "app/core/prepayment/SagePrepaymentDefine.h"
#include "app/core/prepayment/SagePrepaymentLedger.h"
#include "app/core/ledger/SageLedgerRowEditor.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "app/core/import/SageCellConverter.h"
#include "app/core/order/SageOrderPriceSuggest.h"
#include "app/core/statement/SageStatementAmount.h"
#include "app/common/SageIsoDate.h"
#include <algorithm>

namespace {

CString Trimmed(const CString& strText) {
    return SageCellConverter::TrimImportText(strText);
}

CString FormatMoneyInput(const SagePrepaymentNumberDto& number) {
    return number.bHasValue ? SageLedgerFormatter::FormatMoney(number.nValue) : number.strRaw;
}

CString FormatCountInput(const SagePrepaymentNumberDto& number) {
    return number.bHasValue ? SageLedgerFormatter::FormatInteger(number.nValue) : number.strRaw;
}

BOOL ParseRequiredMoney(const CString& strInput, SageMoney& nValue) {
    SageFieldValue value;
    if (!SageLedgerRowEditor::ParseInput(SAGE_LEDGER_VIEW_COL_UNIT_PRICE, strInput, value) || !value.bHasValue)
        return FALSE;
    nValue = value.nNumber;
    return TRUE;
}

BOOL ParseRequiredCount(const CString& strInput, LONGLONG& nValue) {
    SageFieldValue value;
    if (!SageLedgerRowEditor::ParseInput(SAGE_LEDGER_VIEW_COL_QUANTITY, strInput, value) || !value.bHasValue)
        return FALSE;
    nValue = value.nNumber;
    return TRUE;
}

BOOL ParseIsoDate(const CString& strDate, int& nYear, int& nMonth, int& nDay) {
    if (!SageIsoDate::IsValid(strDate))
        return FALSE;
    return (swscanf_s(strDate, SAGE_PREPAYMENT_ISO_DATE_PARSE_FORMAT, &nYear, &nMonth, &nDay) == SAGE_PREPAYMENT_DATE_FIELD_COUNT)
        ? TRUE : FALSE;
}

BOOL Fail(SagePrepaymentInputField nIssueField, LPCWSTR pszIssue, SagePrepaymentInputField& nField, CString& strError) {
    nField = nIssueField;
    strError = pszIssue;
    return FALSE;
}

BOOL ApplyDepositDate(const CString& strInput, SagePrepaymentDepositSaveDto& deposit, SagePrepaymentInputField& nField,
                      CString& strError) {
    int nYear = 0;
    int nMonth = 0;
    int nDay = 0;
    if (!ParseIsoDate(Trimmed(strInput), nYear, nMonth, nDay))
        return Fail(SAGE_PREPAYMENT_INPUT_DEPOSIT_DATE, SAGE_UI_PREPAYMENT_ISSUE_DEPOSIT_DATE, nField, strError);
    if (nYear < SAGE_PREPAYMENT_YEAR_FIRST || nYear > SAGE_PREPAYMENT_YEAR_LAST)
        return Fail(SAGE_PREPAYMENT_INPUT_DEPOSIT_DATE, SAGE_UI_PREPAYMENT_ISSUE_DEPOSIT_YEAR, nField, strError);
    deposit.nYear = nYear - SAGE_PREPAYMENT_TWO_DIGIT_YEAR_BASE;
    deposit.nMonth = nMonth;
    deposit.nDay = nDay;
    return TRUE;
}

BOOL ApplySettleDate(const CString& strInput, const CString& strStoredDate, SagePrepaymentSettleSaveDto& settle,
                     SagePrepaymentInputField& nField, CString& strError) {
    CString strDate = Trimmed(strInput);
    if (!strStoredDate.IsEmpty() && strDate == SagePrepaymentLedger::FormatSettleDate(strStoredDate)) {
        settle.strSettleDate = strStoredDate;
        return TRUE;
    }
    int nYear = 0;
    int nMonth = 0;
    int nDay = 0;
    if (!ParseIsoDate(strDate, nYear, nMonth, nDay))
        return Fail(SAGE_PREPAYMENT_INPUT_SETTLE_DATE, SAGE_UI_PREPAYMENT_ISSUE_SETTLE_DATE, nField, strError);
    settle.strSettleDate.Format(SAGE_PREPAYMENT_SETTLE_DATE_STORE_FORMAT, nYear, nMonth, nDay);
    return TRUE;
}

}

SagePrepaymentDepositInputDto SagePrepaymentEditor::BuildDepositInput(const CString& strCompany, const CString& strProfessor,
                                                                      const SagePrepaymentDepositDto& deposit) {
    SagePrepaymentDepositInputDto input;
    input.strCompany = strCompany;
    input.strProfessor = strProfessor;
    input.strDate = SagePrepaymentLedger::FormatDepositDate(deposit);
    input.strSupply = FormatMoneyInput(deposit.supply);
    input.strTotal = FormatMoneyInput(deposit.total);
    input.strMemo = deposit.strMemo;
    return input;
}

SagePrepaymentSettleInputDto SagePrepaymentEditor::BuildSettleInput(const SagePrepaymentSettleDto& settle) {
    SagePrepaymentSettleInputDto input;
    input.strOrderNo = settle.strOrderNo;
    input.strItemName = settle.strItemName;
    input.strQuantity = FormatCountInput(settle.quantity);
    input.strUnit = settle.strUnit;
    input.strUnitPrice = FormatMoneyInput(settle.unitPrice);
    input.strSettleDate = SagePrepaymentLedger::FormatSettleDate(settle.strSettleDate);
    input.strMemo = settle.strMemo;
    return input;
}

BOOL SagePrepaymentEditor::CalcDepositTotal(const CString& strSupply, SageMoney& nTotal) {
    SageMoney nSupply = 0;
    if (!ParseRequiredMoney(strSupply, nSupply))
        return FALSE;
    nTotal = CalcStatementTotal(nSupply);
    return TRUE;
}

BOOL SagePrepaymentEditor::CalcSettleAmounts(const CString& strQuantity, const CString& strUnitPrice, SageMoney& nSupply,
                                             SageMoney& nVat, SageMoney& nTotal) {
    LONGLONG nQuantity = 0;
    SageMoney nUnitPrice = 0;
    if (!ParseRequiredCount(strQuantity, nQuantity) || !ParseRequiredMoney(strUnitPrice, nUnitPrice))
        return FALSE;
    nSupply = nUnitPrice * nQuantity;
    nVat = CalcStatementTax(nSupply);
    nTotal = CalcStatementTotal(nSupply);
    return TRUE;
}

BOOL SagePrepaymentEditor::ApplyDepositInput(const SagePrepaymentDepositInputDto& input, SagePrepaymentDepositSaveDto& deposit,
                                             SagePrepaymentInputField& nField, CString& strError) {
    nField = SAGE_PREPAYMENT_INPUT_NONE;
    deposit.strCompany = Trimmed(input.strCompany);
    deposit.strProfessor = Trimmed(input.strProfessor);
    if (deposit.strCompany.IsEmpty())
        return Fail(SAGE_PREPAYMENT_INPUT_COMPANY, SAGE_UI_PREPAYMENT_ISSUE_COMPANY_EMPTY, nField, strError);
    if (deposit.strProfessor.IsEmpty())
        return Fail(SAGE_PREPAYMENT_INPUT_PROFESSOR, SAGE_UI_PREPAYMENT_ISSUE_PROFESSOR_EMPTY, nField, strError);
    if (!ApplyDepositDate(input.strDate, deposit, nField, strError))
        return FALSE;
    if (!ParseRequiredMoney(input.strSupply, deposit.nSupply))
        return Fail(SAGE_PREPAYMENT_INPUT_SUPPLY, SAGE_UI_PREPAYMENT_ISSUE_SUPPLY, nField, strError);
    if (Trimmed(input.strTotal).IsEmpty())
        deposit.nTotal = CalcStatementTotal(deposit.nSupply);
    else if (!ParseRequiredMoney(input.strTotal, deposit.nTotal))
        return Fail(SAGE_PREPAYMENT_INPUT_TOTAL, SAGE_UI_PREPAYMENT_ISSUE_TOTAL, nField, strError);
    deposit.strMemo = Trimmed(input.strMemo);
    return TRUE;
}

BOOL SagePrepaymentEditor::ApplySettleInput(const SagePrepaymentSettleInputDto& input, const CString& strStoredDate,
                                            SagePrepaymentSettleSaveDto& settle, SagePrepaymentInputField& nField, CString& strError) {
    nField = SAGE_PREPAYMENT_INPUT_NONE;
    settle.strOrderNo = Trimmed(input.strOrderNo);
    settle.strItemName = Trimmed(input.strItemName);
    if (settle.strItemName.IsEmpty())
        return Fail(SAGE_PREPAYMENT_INPUT_ITEM_NAME, SAGE_UI_PREPAYMENT_ISSUE_ITEM_NAME_EMPTY, nField, strError);
    if (!ParseRequiredCount(input.strQuantity, settle.nQuantity))
        return Fail(SAGE_PREPAYMENT_INPUT_QUANTITY, SAGE_UI_PREPAYMENT_ISSUE_QUANTITY, nField, strError);
    if (!ParseRequiredMoney(input.strUnitPrice, settle.nUnitPrice))
        return Fail(SAGE_PREPAYMENT_INPUT_UNIT_PRICE, SAGE_UI_PREPAYMENT_ISSUE_UNIT_PRICE, nField, strError);
    if (!ApplySettleDate(input.strSettleDate, strStoredDate, settle, nField, strError))
        return FALSE;
    settle.strUnit = Trimmed(input.strUnit);
    settle.nSupply = settle.nUnitPrice * settle.nQuantity;
    settle.nVat = CalcStatementTax(settle.nSupply);
    settle.nTotal = CalcStatementTotal(settle.nSupply);
    settle.strMemo = Trimmed(input.strMemo);
    return TRUE;
}

void SagePrepaymentEditor::BuildOrderSearchKeys(const std::vector<SagePrepaymentOrderCandidateDto>& arrCandidates,
                                                std::vector<CString>& arrKeys) {
    arrKeys.clear();
    arrKeys.reserve(arrCandidates.size());
    for (const SagePrepaymentOrderCandidateDto& candidate : arrCandidates) {
        CString strKey = candidate.strOrderNo;
        strKey.MakeLower();
        arrKeys.push_back(strKey);
    }
}

void SagePrepaymentEditor::FindOrderMatches(const std::vector<CString>& arrKeys, const CString& strInput, std::vector<CString>& arrTerms,
                                            std::vector<int>& arrMatches) {
    SageOrderPriceSuggest::SplitTerms(strInput, arrTerms);
    SageOrderPriceSuggest::FindMatches(arrKeys, arrTerms, arrMatches);
}

CString SagePrepaymentEditor::FormatOrderCandidate(const SagePrepaymentOrderCandidateDto& candidate) {
    CString strText;
    strText.Format(SAGE_PREPAYMENT_CANDIDATE_FORMAT, candidate.strOrderNo.GetString(), candidate.strItemName.GetString());
    return strText;
}

void SagePrepaymentEditor::ApplyOrderCandidate(const SagePrepaymentOrderCandidateDto& candidate, SagePrepaymentSettleInputDto& input) {
    input.strOrderNo = candidate.strOrderNo;
    input.strItemName = Trimmed(candidate.strItemName);
    input.strQuantity = FormatCountInput(candidate.quantity);
    input.strUnit = candidate.strUnit;
    input.strUnitPrice = FormatMoneyInput(candidate.unitPrice);
}

void SagePrepaymentEditor::CollectUnits(const std::vector<SagePrepaymentOrderCandidateDto>& arrCandidates, std::vector<CString>& arrUnits) {
    arrUnits.clear();
    for (const SagePrepaymentOrderCandidateDto& candidate : arrCandidates) {
        CString strUnit = Trimmed(candidate.strUnit);
        if (!strUnit.IsEmpty())
            arrUnits.push_back(strUnit);
    }
    std::sort(arrUnits.begin(), arrUnits.end(), [](const CString& left, const CString& right) { return left.Compare(right) < 0; });
    arrUnits.erase(std::unique(arrUnits.begin(), arrUnits.end()), arrUnits.end());
}
