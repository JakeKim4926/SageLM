#include "pch.h"
#include "app/core/order/SageOrderNumberAssigner.h"
#include "app/core/order/SageOrderNumber.h"
#include <algorithm>

namespace {

BOOL IsLowerId(const SageOrderConfirmRowDto& left, const SageOrderConfirmRowDto& right) {
    return (left.nId < right.nId) ? TRUE : FALSE;
}

CString BuildGroupKey(const CString& strDateCode, const SageOrderConfirmRowDto& row) {
    return strDateCode + SAGE_ORDER_GROUP_KEY_SEPARATOR + row.strCompany + SAGE_ORDER_GROUP_KEY_SEPARATOR + row.strProfessor;
}

struct SageOrderNumberGroup
{
    CString strDateCode;
    std::vector<__int64> arrIds;
};

BOOL LoadUsedSerials(ISageOrderStore& store, const std::set<CString>& setDateCodes,
                     std::map<CString, std::set<CString> >& mapUsedSerials, CString& strError) {
    for (const CString& strDateCode : setDateCodes) {
        std::vector<CString> arrOrderNos;
        if (!store.LoadOrderNumbers(SageOrderNumber::BuildNumberHead(strDateCode), arrOrderNos, strError))
            return FALSE;
        std::set<CString>& setUsed = mapUsedSerials[strDateCode];
        for (const CString& strOrderNo : arrOrderNos) {
            CString strSerial;
            if (SageOrderNumber::FindSerial(strOrderNo, strDateCode, strSerial))
                setUsed.insert(strSerial);
        }
    }
    return TRUE;
}

}

BOOL SageOrderNumberAssigner::NeedsNumber(const SageOrderConfirmRowDto& row) {
    CString strOrderNo = row.strOrderNo;
    strOrderNo.Trim();
    return (row.nStatus == SAGE_ORDER_STATUS_QUOTE && strOrderNo.IsEmpty()) ? TRUE : FALSE;
}

void SageOrderNumberAssigner::CollectDateCodes(const std::vector<SageOrderConfirmRowDto>& arrRows, std::set<CString>& setDateCodes) {
    setDateCodes.clear();
    for (const SageOrderConfirmRowDto& row : arrRows) {
        CString strDateCode = SageOrderNumber::BuildDateCode(row.strOrderDate);
        if (NeedsNumber(row) && !strDateCode.IsEmpty())
            setDateCodes.insert(strDateCode);
    }
}

void SageOrderNumberAssigner::Assign(const std::vector<SageOrderConfirmRowDto>& arrRows,
                                     std::map<CString, std::set<CString> >& mapUsedSerials,
                                     std::vector<SageOrderNumberAssignmentDto>& arrAssignments, int& nNoDateCount) {
    arrAssignments.clear();
    nNoDateCount = 0;
    std::vector<SageOrderConfirmRowDto> arrSorted;
    for (const SageOrderConfirmRowDto& row : arrRows) {
        if (NeedsNumber(row))
            arrSorted.push_back(row);
    }
    std::sort(arrSorted.begin(), arrSorted.end(), IsLowerId);
    std::vector<CString> arrGroupKeys;
    std::map<CString, SageOrderNumberGroup> mapGroups;
    for (const SageOrderConfirmRowDto& row : arrSorted) {
        CString strDateCode = SageOrderNumber::BuildDateCode(row.strOrderDate);
        if (strDateCode.IsEmpty()) {
            ++nNoDateCount;
            continue;
        }
        CString strKey = BuildGroupKey(strDateCode, row);
        if (mapGroups.find(strKey) == mapGroups.end()) {
            arrGroupKeys.push_back(strKey);
            mapGroups[strKey].strDateCode = strDateCode;
        }
        mapGroups[strKey].arrIds.push_back(row.nId);
    }
    for (const CString& strKey : arrGroupKeys) {
        const SageOrderNumberGroup& group = mapGroups[strKey];
        std::set<CString>& setUsed = mapUsedSerials[group.strDateCode];
        CString strSerial = SageOrderNumber::NextSerial(setUsed);
        setUsed.insert(strSerial);
        CString strPrefix = SageOrderNumber::BuildPrefix(group.strDateCode, strSerial);
        for (size_t i = 0; i < group.arrIds.size(); ++i) {
            SageOrderNumberAssignmentDto assignment;
            assignment.nId = group.arrIds[i];
            assignment.strOrderNo = SageOrderNumber::BuildItemNumber(strPrefix, static_cast<int>(i));
            arrAssignments.push_back(assignment);
        }
    }
}

BOOL SageOrderNumberAssigner::Confirm(ISageOrderStore& store, const std::vector<__int64>& arrIds,
                                      SageOrderConfirmOutcomeDto& outcome, CString& strError) {
    outcome = SageOrderConfirmOutcomeDto();
    if (arrIds.empty())
        return TRUE;
    std::vector<SageOrderConfirmRowDto> arrRows;
    if (!store.LoadConfirmRows(arrIds, arrRows, strError))
        return FALSE;
    std::set<CString> setDateCodes;
    CollectDateCodes(arrRows, setDateCodes);
    std::map<CString, std::set<CString> > mapUsedSerials;
    if (!LoadUsedSerials(store, setDateCodes, mapUsedSerials, strError))
        return FALSE;
    std::vector<SageOrderNumberAssignmentDto> arrAssignments;
    Assign(arrRows, mapUsedSerials, arrAssignments, outcome.nNoDateCount);
    if (!store.ConfirmOrders(arrIds, arrAssignments, strError))
        return FALSE;
    outcome.nNumberedCount = static_cast<int>(arrAssignments.size());
    return TRUE;
}
