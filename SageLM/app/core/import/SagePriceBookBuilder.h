#pragma once

#include "app/core/import/SageImportTypes.h"

class SagePriceBookBuilder
{
public:
    SagePriceBookBuilder();

public:
    void AddItem(const CString& strItemName, const SageFieldValue& salePrice, const SageFieldValue& costPrice);
    int GetUniqueItemCount() const;
    const std::vector<SagePriceRecord>& GetPriceItems() const;

private:
    void KeepHigher(BOOL& bHasPrice, __int64& nPrice, const SageFieldValue& candidate) const;

private:
    std::map<CString, size_t> m_mapItemIndex;
    std::vector<SagePriceRecord> m_arrPriceItems;
    BOOL m_bSeenExcludedItem;
};
