#include "pch.h"
#include "app/core/delivery/SageDeliveryPriceCheck.h"
#include "app/core/import/SageCellConverter.h"
#include <set>

namespace {

BOOL TakePriceCheckName(const SageDeliveryItemDto& item, std::set<CString>& setSeen, CString& outName) {
    outName = SageCellConverter::TrimImportText(item.m_strItemName);
    if (outName.IsEmpty() || !item.m_bHasUnitPrice || setSeen.count(outName) != 0)
        return FALSE;
    setSeen.insert(outName);
    return TRUE;
}

}

void SageDeliveryPriceCheck::CollectItemNames(const std::vector<SageDeliveryItemDto>& arrItems,
                                              std::vector<CString>& outNames) {
    outNames.clear();
    std::set<CString> setSeen;
    for (const SageDeliveryItemDto& item : arrItems) {
        CString strName;
        if (TakePriceCheckName(item, setSeen, strName))
            outNames.push_back(strName);
    }
}

void SageDeliveryPriceCheck::Compare(const std::vector<SageDeliveryItemDto>& arrItems,
                                     const std::map<CString, SageStoredPriceDto>& mapStoredPrices,
                                     std::vector<SageDeliveryPriceCheckDto>& outChecks) {
    outChecks.clear();
    std::set<CString> setSeen;
    for (const SageDeliveryItemDto& item : arrItems) {
        CString strName;
        if (!TakePriceCheckName(item, setSeen, strName))
            continue;

        SageDeliveryPriceCheckDto check;
        check.m_strItemName = strName;
        check.m_strCompany = item.m_strCompany;
        check.m_strProfessor = item.m_strProfessor;
        check.m_nNewPrice = item.m_nUnitPrice;

        std::map<CString, SageStoredPriceDto>::const_iterator it = mapStoredPrices.find(strName);
        if (it == mapStoredPrices.end()) {
            check.m_nChange = SAGE_DELIVERY_PRICE_NEW;
            outChecks.push_back(check);
            continue;
        }
        if (it->second.m_bHasSalePrice && it->second.m_nSalePrice == item.m_nUnitPrice)
            continue;
        check.m_nChange = SAGE_DELIVERY_PRICE_DIFFERENT;
        check.m_bHasStoredPrice = it->second.m_bHasSalePrice;
        check.m_nStoredPrice = it->second.m_nSalePrice;
        outChecks.push_back(check);
    }
}
