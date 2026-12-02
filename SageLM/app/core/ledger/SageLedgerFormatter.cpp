#include "pch.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "app/core/ledger/SageLedgerColumns.h"
#include "app/core/ledger/SageLedgerDefine.h"
#include "app/core/import/SageImportDefine.h"

namespace {

CString InsertThousandSeparators(const CString& strDigits) {
    CString strResult = strDigits;
    for (int i = strResult.GetLength() - SAGE_THOUSAND_SEPARATOR_STEP; i > 0; i -= SAGE_THOUSAND_SEPARATOR_STEP)
        strResult.Insert(i, SAGE_THOUSAND_SEPARATOR);
    return strResult;
}

__int64 AbsoluteValue(__int64 nValue) {
    return (nValue < 0) ? -nValue : nValue;
}

}

namespace SageLedgerFormatter {

CString FormatInteger(__int64 nValue) {
    CString strDigits;
    strDigits.Format(SAGE_UI_LEDGER_INTEGER_FORMAT, AbsoluteValue(nValue));
    CString strResult = InsertThousandSeparators(strDigits);
    if (nValue < 0)
        strResult = CString(SAGE_UI_LEDGER_NEGATIVE_SIGN) + strResult;
    return strResult;
}

CString FormatMoney(SageMoney nMoney) {
    __int64 nAbsolute = AbsoluteValue(nMoney);
    CString strResult = FormatInteger(nAbsolute / SAGE_MONEY_UNITS_PER_WON);
    __int64 nFraction = nAbsolute % SAGE_MONEY_UNITS_PER_WON;
    if (nFraction != 0) {
        CString strFraction;
        strFraction.Format(SAGE_UI_LEDGER_FRACTION_FORMAT, nFraction);
        strFraction.TrimRight(SAGE_LEDGER_TRAILING_ZERO);
        strResult += SAGE_UI_LEDGER_DECIMAL_POINT;
        strResult += strFraction;
    }
    if (nMoney < 0)
        strResult = CString(SAGE_UI_LEDGER_NEGATIVE_SIGN) + strResult;
    return strResult;
}

BOOL FindProfitRate(const SageLedgerRecord& record, CString& strRate) {
    const SageFieldValue& supply = record.arrFields[SAGE_LEDGER_VIEW_COL_SUPPLY];
    const SageFieldValue& cost = record.arrFields[SAGE_LEDGER_VIEW_COL_COST_AMOUNT];
    if (!supply.bHasValue || !cost.bHasValue || cost.nNumber == 0)
        return FALSE;

    __int64 nNumerator = (supply.nNumber - cost.nNumber) * SAGE_LEDGER_PERCENT_SCALE;
    __int64 nHalf = AbsoluteValue(cost.nNumber) / 2;
    __int64 nScaled = ((nNumerator < 0) == (cost.nNumber < 0))
        ? (AbsoluteValue(nNumerator) + nHalf) / AbsoluteValue(cost.nNumber)
        : -((AbsoluteValue(nNumerator) + nHalf) / AbsoluteValue(cost.nNumber));

    __int64 nAbsolute = AbsoluteValue(nScaled);
    strRate.Format(SAGE_UI_LEDGER_PERCENT_FORMAT,
        (nScaled < 0) ? SAGE_UI_LEDGER_NEGATIVE_SIGN : L"",
        nAbsolute / SAGE_LEDGER_PERCENT_FRACTION_UNIT,
        nAbsolute % SAGE_LEDGER_PERCENT_FRACTION_UNIT);
    return TRUE;
}

CString FormatField(const SageLedgerRecord& record, int nColumn) {
    const SageLedgerColumnSpec& column = SageLedgerColumns::GetColumn(nColumn);
    if (column.nKind == SAGE_LEDGER_FIELD_PERCENT) {
        CString strRate;
        return FindProfitRate(record, strRate) ? strRate : CString();
    }
    if (nColumn < 0 || nColumn >= static_cast<int>(record.arrFields.size()))
        return CString();

    const SageFieldValue& field = record.arrFields[nColumn];
    if (!field.bHasValue)
        return field.strRaw;

    switch (column.nKind) {
    case SAGE_LEDGER_FIELD_MONEY:
        return FormatMoney(field.nNumber);
    case SAGE_LEDGER_FIELD_INTEGER:
        return FormatInteger(field.nNumber);
    case SAGE_LEDGER_FIELD_PLAIN_INTEGER: {
        CString strValue;
        strValue.Format(SAGE_UI_LEDGER_INTEGER_FORMAT, field.nNumber);
        return strValue;
    }
    default:
        return field.strText;
    }
}

LPCWSTR GetStatusText(int nStatus) {
    return (nStatus == SAGE_ORDER_STATUS_QUOTE) ? SAGE_UI_LEDGER_STATUS_QUOTE : SAGE_UI_LEDGER_STATUS_CONFIRMED;
}

BOOL IsReceived(const SageLedgerRecord& record) {
    return (record.nReceived == SAGE_ORDER_RECEIVED_YES) ? TRUE : FALSE;
}

}
