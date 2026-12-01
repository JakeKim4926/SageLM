#include "pch.h"
#include "app/core/order/SageOrderNumber.h"
#include "app/common/SageIsoDate.h"

CString SageOrderNumber::BuildDateCode(const CString& strIsoDate) {
    if (!SageIsoDate::IsValid(strIsoDate))
        return CString();
    return strIsoDate.Mid(SAGE_ORDER_ISO_YEAR_TAIL_START, SAGE_ORDER_ISO_YEAR_TAIL_LENGTH)
        + strIsoDate.Mid(SAGE_ORDER_ISO_MONTH_START, SAGE_ORDER_ISO_PART_LENGTH)
        + strIsoDate.Mid(SAGE_ORDER_ISO_DAY_START, SAGE_ORDER_ISO_PART_LENGTH);
}

CString SageOrderNumber::BuildNumberHead(const CString& strDateCode) {
    return CString(SAGE_ORDER_NUMBER_HEAD) + strDateCode;
}

BOOL SageOrderNumber::FindSerial(const CString& strOrderNo, const CString& strDateCode, CString& strSerial) {
    CString strHead = BuildNumberHead(strDateCode);
    if (strDateCode.GetLength() != SAGE_ORDER_DATE_CODE_LENGTH || strOrderNo.Left(strHead.GetLength()) != strHead)
        return FALSE;
    CString strRest = strOrderNo.Mid(strHead.GetLength());
    int nSeparator = strRest.Find(SAGE_ORDER_ITEM_SEPARATOR);
    strSerial = (nSeparator < 0) ? strRest : strRest.Left(nSeparator);
    return strSerial.IsEmpty() ? FALSE : TRUE;
}

CString SageOrderNumber::NextSerial(const std::set<CString>& setUsedSerials) {
    CString strLetters = SAGE_ORDER_SERIAL_LETTERS;
    for (int i = 0; i < strLetters.GetLength(); ++i) {
        CString strSerial(strLetters[i]);
        if (setUsedSerials.count(strSerial) == 0)
            return strSerial;
    }
    for (int nNumber = SAGE_ORDER_FIRST_SERIAL_NUMBER; ; ++nNumber) {
        CString strSerial;
        strSerial.Format(SAGE_ORDER_SERIAL_NUMBER_FORMAT, nNumber);
        if (setUsedSerials.count(strSerial) == 0)
            return strSerial;
    }
}

CString SageOrderNumber::BuildPrefix(const CString& strDateCode, const CString& strSerial) {
    return BuildNumberHead(strDateCode) + strSerial;
}

CString SageOrderNumber::BuildItemNumber(const CString& strPrefix, int nItemIndex) {
    CString strNumber;
    strNumber.Format(SAGE_ORDER_ITEM_NUMBER_FORMAT, static_cast<LPCWSTR>(strPrefix), nItemIndex + 1);
    return strNumber;
}
