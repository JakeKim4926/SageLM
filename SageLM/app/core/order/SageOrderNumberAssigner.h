#pragma once

#include "app/core/order/ISageOrderStore.h"
#include <map>
#include <set>
#include <vector>

namespace SageOrderNumberAssigner {
    BOOL NeedsNumber(const SageOrderConfirmRowDto& row);
    void CollectDateCodes(const std::vector<SageOrderConfirmRowDto>& arrRows, std::set<CString>& setDateCodes);
    void Assign(const std::vector<SageOrderConfirmRowDto>& arrRows, std::map<CString, std::set<CString> >& mapUsedSerials,
                std::vector<SageOrderNumberAssignmentDto>& arrAssignments, int& nNoDateCount);
    BOOL Confirm(ISageOrderStore& store, const std::vector<__int64>& arrIds, SageOrderConfirmOutcomeDto& outcome, CString& strError);
}
