#pragma once

#include "app/core/export/SageExportDto.h"
#include "SageDefine.h"

namespace SageExportCells {
    SageExportCell MakeText(const CString& strText);
    SageExportCell MakeDate(const CString& strText);
    SageExportCell MakeNumber(double dNumber);
    SageExportCell MakeMoney(SageMoney nMoney);
    SageExportCell MakeOptionalMoney(BOOL bHasValue, SageMoney nMoney);
}
