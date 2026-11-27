#include "pch.h"
#include "app/core/import/SagePriceBookBuilder.h"
#include "app/core/import/SageImportDefine.h"
#include "app/core/import/SageCellConverter.h"

SagePriceBookBuilder::SagePriceBookBuilder()
    : m_bSeenExcludedItem(FALSE) {
}

void SagePriceBookBuilder::AddItem(
    const CString& strItemName,
    const SageFieldValue& salePrice,
    const SageFieldValue& costPrice) {
    CString strKey = SageCellConverter::TrimImportText(strItemName);
    if (strKey.IsEmpty())
        return;
    if (strKey == SAGE_PRICE_EXCLUDED_ITEM_NAME) {
        m_bSeenExcludedItem = TRUE;
        return;
    }

    std::map<CString, size_t>::iterator itFound = m_mapItemIndex.find(strKey);
    if (itFound == m_mapItemIndex.end()) {
        SagePriceRecord record;
        record.strItemName = strKey;
        m_arrPriceItems.push_back(record);
        itFound = m_mapItemIndex.insert(std::make_pair(strKey, m_arrPriceItems.size() - 1)).first;
    }

    SagePriceRecord& record = m_arrPriceItems[itFound->second];
    KeepHigher(record.bHasSalePrice, record.nSalePrice, salePrice);
    KeepHigher(record.bHasCostPrice, record.nCostPrice, costPrice);
}

int SagePriceBookBuilder::GetUniqueItemCount() const {
    return static_cast<int>(m_arrPriceItems.size()) + (m_bSeenExcludedItem ? 1 : 0);
}

const std::vector<SagePriceRecord>& SagePriceBookBuilder::GetPriceItems() const {
    return m_arrPriceItems;
}

void SagePriceBookBuilder::KeepHigher(BOOL& bHasPrice, __int64& nPrice, const SageFieldValue& candidate) const {
    if (!candidate.bHasValue)
        return;
    if (bHasPrice && nPrice >= candidate.nNumber)
        return;
    bHasPrice = TRUE;
    nPrice = candidate.nNumber;
}
