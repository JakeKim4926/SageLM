#include "pch.h"
#include "app/core/ledger/SageLedgerRowEditor.h"
#include "app/core/ledger/SageLedgerColumns.h"
#include "app/core/ledger/SageLedgerDefine.h"
#include "app/core/import/SageCellConverter.h"
#include "app/core/import/SageImportDefine.h"
#include "app/core/statement/SageStatementAmount.h"
#include "app/common/SageIsoDate.h"

namespace {

struct SageLedgerEditRuleEntry
{
    int nColumn;
    SageLedgerEditRule nRule;
};

const SageLedgerEditRuleEntry g_editRules[] = {
    { SAGE_LEDGER_VIEW_COL_ORDER_DATE,            SAGE_LEDGER_EDIT_DATE_STRICT },
    { SAGE_LEDGER_VIEW_COL_COMPANY,               SAGE_LEDGER_EDIT_TEXT },
    { SAGE_LEDGER_VIEW_COL_PROFESSOR,             SAGE_LEDGER_EDIT_TEXT },
    { SAGE_LEDGER_VIEW_COL_ORDER_NO,              SAGE_LEDGER_EDIT_TEXT },
    { SAGE_LEDGER_VIEW_COL_ITEM_NAME,             SAGE_LEDGER_EDIT_TEXT },
    { SAGE_LEDGER_VIEW_COL_QUANTITY,              SAGE_LEDGER_EDIT_INTEGER_STRICT },
    { SAGE_LEDGER_VIEW_COL_UNIT,                  SAGE_LEDGER_EDIT_TEXT },
    { SAGE_LEDGER_VIEW_COL_UNIT_PRICE,            SAGE_LEDGER_EDIT_MONEY_STRICT },
    { SAGE_LEDGER_VIEW_COL_SUPPLY,                SAGE_LEDGER_EDIT_CALCULATED },
    { SAGE_LEDGER_VIEW_COL_VAT,                   SAGE_LEDGER_EDIT_CALCULATED },
    { SAGE_LEDGER_VIEW_COL_TOTAL,                 SAGE_LEDGER_EDIT_CALCULATED },
    { SAGE_LEDGER_VIEW_COL_PREPAID_YEAR,          SAGE_LEDGER_EDIT_INTEGER_KEEP_RAW },
    { SAGE_LEDGER_VIEW_COL_PREPAID_MONTH,         SAGE_LEDGER_EDIT_INTEGER_KEEP_RAW },
    { SAGE_LEDGER_VIEW_COL_PREPAID_DAY,           SAGE_LEDGER_EDIT_INTEGER_KEEP_RAW },
    { SAGE_LEDGER_VIEW_COL_INVOICE_YEAR,          SAGE_LEDGER_EDIT_INTEGER_KEEP_RAW },
    { SAGE_LEDGER_VIEW_COL_INVOICE_MONTH,         SAGE_LEDGER_EDIT_INTEGER_KEEP_RAW },
    { SAGE_LEDGER_VIEW_COL_INVOICE_DAY,           SAGE_LEDGER_EDIT_INTEGER_KEEP_RAW },
    { SAGE_LEDGER_VIEW_COL_INVOICE_ISSUER,        SAGE_LEDGER_EDIT_TEXT },
    { SAGE_LEDGER_VIEW_COL_PREPAY_SETTLEMENT,     SAGE_LEDGER_EDIT_TEXT },
    { SAGE_LEDGER_VIEW_COL_COLLECTION,            SAGE_LEDGER_EDIT_TEXT },
    { SAGE_LEDGER_VIEW_COL_COLLECTION_DATE,       SAGE_LEDGER_EDIT_TEXT },
    { SAGE_LEDGER_VIEW_COL_PAYMENT_METHOD,        SAGE_LEDGER_EDIT_TEXT },
    { SAGE_LEDGER_VIEW_COL_PURCHASE_QUANTITY,     SAGE_LEDGER_EDIT_INTEGER_STRICT },
    { SAGE_LEDGER_VIEW_COL_UNIT_COST,             SAGE_LEDGER_EDIT_MONEY_STRICT },
    { SAGE_LEDGER_VIEW_COL_COST_AMOUNT,           SAGE_LEDGER_EDIT_CALCULATED },
    { SAGE_LEDGER_VIEW_COL_PROFIT_RATE,           SAGE_LEDGER_EDIT_CALCULATED },
    { SAGE_LEDGER_VIEW_COL_CATEGORY,              SAGE_LEDGER_EDIT_TEXT },
    { SAGE_LEDGER_VIEW_COL_PURCHASE_INVOICE_DATE, SAGE_LEDGER_EDIT_DATE_KEEP_RAW },
    { SAGE_LEDGER_VIEW_COL_SUPPLIER,              SAGE_LEDGER_EDIT_TEXT },
    { SAGE_LEDGER_VIEW_COL_PURCHASE_ORDER_DATE,   SAGE_LEDGER_EDIT_DATE_KEEP_RAW },
    { SAGE_LEDGER_VIEW_COL_RECEIVING_NOTE,        SAGE_LEDGER_EDIT_TEXT },
    { SAGE_LEDGER_VIEW_COL_MEMO,                  SAGE_LEDGER_EDIT_TEXT }
};

constexpr int SAGE_LEDGER_EDIT_RULE_COUNT = sizeof(g_editRules) / sizeof(g_editRules[0]);

CString RemoveThousandSeparators(const CString& strText) {
    CString strDigits = strText;
    strDigits.Remove(SAGE_LEDGER_THOUSAND_SEPARATOR);
    return strDigits;
}

BOOL ParseInteger(const CString& strText, __int64& nValue) {
    __int64 nCents = 0;
    BOOL bExact = FALSE;
    if (!SageCellConverter::ParseDecimalToCents(RemoveThousandSeparators(strText), nCents, bExact))
        return FALSE;
    if (!bExact || nCents % SAGE_MONEY_UNITS_PER_WON != 0)
        return FALSE;
    nValue = nCents / SAGE_MONEY_UNITS_PER_WON;
    return TRUE;
}

BOOL ParseMoney(const CString& strText, __int64& nValue) {
    BOOL bExact = FALSE;
    return (SageCellConverter::ParseDecimalToCents(RemoveThousandSeparators(strText), nValue, bExact) && bExact) ? TRUE : FALSE;
}

void ClearField(SageFieldValue& field) {
    field = SageFieldValue();
}

void SetMoney(SageFieldValue& field, SageMoney nMoney) {
    field = SageFieldValue();
    field.bHasValue = TRUE;
    field.nNumber = nMoney;
}

void FormatInputError(int nColumn, SageLedgerEditRule nRule, const CString& strInput, CString& strError) {
    LPCWSTR pszLabel = SageLedgerColumns::GetColumn(nColumn).pszLabel;
    if (nRule == SAGE_LEDGER_EDIT_DATE_STRICT)
        strError.Format(SAGE_UI_LEDGER_EDIT_DATE_ERROR_FORMAT, pszLabel, static_cast<LPCWSTR>(strInput));
    else
        strError.Format(SAGE_UI_LEDGER_EDIT_NUMBER_ERROR_FORMAT, pszLabel, static_cast<LPCWSTR>(strInput));
}

}

SageLedgerEditRule SageLedgerRowEditor::GetEditRule(int nColumn) {
    for (int i = 0; i < SAGE_LEDGER_EDIT_RULE_COUNT; ++i) {
        if (g_editRules[i].nColumn == nColumn)
            return g_editRules[i].nRule;
    }
    return SAGE_LEDGER_EDIT_NONE;
}

BOOL SageLedgerRowEditor::ParseInput(int nColumn, const CString& strInput, SageFieldValue& outValue) {
    outValue = SageFieldValue();
    CString strText = SageCellConverter::TrimImportText(strInput);
    if (strText.IsEmpty())
        return TRUE;

    switch (GetEditRule(nColumn)) {
    case SAGE_LEDGER_EDIT_TEXT:
        outValue.bHasValue = TRUE;
        outValue.strText = strText;
        return TRUE;
    case SAGE_LEDGER_EDIT_DATE_STRICT:
    case SAGE_LEDGER_EDIT_DATE_KEEP_RAW:
        if (SageIsoDate::IsValid(strText)) {
            outValue.bHasValue = TRUE;
            outValue.strText = strText;
            return TRUE;
        }
        outValue.strRaw = strText;
        return (GetEditRule(nColumn) == SAGE_LEDGER_EDIT_DATE_KEEP_RAW) ? TRUE : FALSE;
    case SAGE_LEDGER_EDIT_INTEGER_STRICT:
    case SAGE_LEDGER_EDIT_INTEGER_KEEP_RAW:
        if (ParseInteger(strText, outValue.nNumber)) {
            outValue.bHasValue = TRUE;
            return TRUE;
        }
        outValue.nNumber = 0;
        outValue.strRaw = strText;
        return (GetEditRule(nColumn) == SAGE_LEDGER_EDIT_INTEGER_KEEP_RAW) ? TRUE : FALSE;
    case SAGE_LEDGER_EDIT_MONEY_STRICT:
        if (ParseMoney(strText, outValue.nNumber)) {
            outValue.bHasValue = TRUE;
            return TRUE;
        }
        outValue.nNumber = 0;
        outValue.strRaw = strText;
        return FALSE;
    default:
        return TRUE;
    }
}

BOOL SageLedgerRowEditor::ApplyInputs(const std::vector<CString>& arrInputs, SageLedgerRecord& record, int& nErrorColumn,
                                      CString& strError) {
    nErrorColumn = SAGE_LEDGER_NO_COLUMN;
    for (int nColumn = 0; nColumn < SAGE_LEDGER_VIEW_COL_COUNT && nColumn < static_cast<int>(arrInputs.size()); ++nColumn) {
        SageLedgerEditRule nRule = GetEditRule(nColumn);
        if (nRule == SAGE_LEDGER_EDIT_NONE || nRule == SAGE_LEDGER_EDIT_CALCULATED)
            continue;
        SageFieldValue value;
        if (!ParseInput(nColumn, arrInputs[nColumn], value)) {
            nErrorColumn = nColumn;
            FormatInputError(nColumn, nRule, SageCellConverter::TrimImportText(arrInputs[nColumn]), strError);
            return FALSE;
        }
        record.arrFields[nColumn] = value;
    }
    ApplyCalculatedFields(record);
    return TRUE;
}

void SageLedgerRowEditor::ApplyCalculatedFields(SageLedgerRecord& record) {
    const SageFieldValue& quantity = record.arrFields[SAGE_LEDGER_VIEW_COL_QUANTITY];
    const SageFieldValue& unitPrice = record.arrFields[SAGE_LEDGER_VIEW_COL_UNIT_PRICE];
    if (quantity.bHasValue && unitPrice.bHasValue) {
        SageMoney nSupply = unitPrice.nNumber * quantity.nNumber;
        SetMoney(record.arrFields[SAGE_LEDGER_VIEW_COL_SUPPLY], nSupply);
        SetMoney(record.arrFields[SAGE_LEDGER_VIEW_COL_VAT], CalcStatementTax(nSupply));
        SetMoney(record.arrFields[SAGE_LEDGER_VIEW_COL_TOTAL], CalcStatementTotal(nSupply));
    }
    else {
        ClearField(record.arrFields[SAGE_LEDGER_VIEW_COL_SUPPLY]);
        ClearField(record.arrFields[SAGE_LEDGER_VIEW_COL_VAT]);
        ClearField(record.arrFields[SAGE_LEDGER_VIEW_COL_TOTAL]);
    }

    const SageFieldValue& purchaseQuantity = record.arrFields[SAGE_LEDGER_VIEW_COL_PURCHASE_QUANTITY];
    const SageFieldValue& unitCost = record.arrFields[SAGE_LEDGER_VIEW_COL_UNIT_COST];
    if (purchaseQuantity.bHasValue && unitCost.bHasValue)
        SetMoney(record.arrFields[SAGE_LEDGER_VIEW_COL_COST_AMOUNT], unitCost.nNumber * purchaseQuantity.nNumber);
    else
        ClearField(record.arrFields[SAGE_LEDGER_VIEW_COL_COST_AMOUNT]);
}

SageLedgerRecord SageLedgerRowEditor::CreateNewRecord(const CString& strToday) {
    SageLedgerRecord record;
    record.nStatus = SAGE_ORDER_STATUS_CONFIRMED;
    record.nReceived = SAGE_ORDER_RECEIVED_NO;
    record.arrFields[SAGE_LEDGER_VIEW_COL_ORDER_DATE].bHasValue = TRUE;
    record.arrFields[SAGE_LEDGER_VIEW_COL_ORDER_DATE].strText = strToday;
    return record;
}
