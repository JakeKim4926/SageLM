#pragma once

#include "app/core/import/SageImportTypes.h"

namespace SageCellConverter {

CString TrimImportText(const CString& strText);
BOOL IsBlankCell(const SageImportCell& cell);
BOOL ParseDecimalToCents(const CString& strText, __int64& nCents, BOOL& bExact);
BOOL ConvertExcelSerialToIsoDate(__int64 nSerial, CString& strIsoDate);
void ConvertCell(const SageImportCell& cell, SageFieldType nType, SageFieldValue& outValue);

}
