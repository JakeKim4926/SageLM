#pragma once

#include "app/core/order/SageOrderDefine.h"
#include <set>

namespace SageOrderNumber {
    CString BuildDateCode(const CString& strIsoDate);
    CString BuildNumberHead(const CString& strDateCode);
    BOOL FindSerial(const CString& strOrderNo, const CString& strDateCode, CString& strSerial);
    CString NextSerial(const std::set<CString>& setUsedSerials);
    CString BuildPrefix(const CString& strDateCode, const CString& strSerial);
    CString BuildItemNumber(const CString& strPrefix, int nItemIndex);
}
