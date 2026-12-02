#include "pch.h"
#include "app/common/SageGridIdSelection.h"

void SageGridIdSelection::CollectIds(const std::vector<__int64>& arrRowIds, const std::vector<int>& arrRows,
                                     std::vector<__int64>& outIds) {
    outIds.clear();
    for (int nRow : arrRows) {
        if (nRow >= 0 && nRow < static_cast<int>(arrRowIds.size()))
            outIds.push_back(arrRowIds[nRow]);
    }
}

void SageGridIdSelection::FindRows(const std::vector<__int64>& arrRowIds, const std::set<__int64>& setIds,
                                   std::vector<int>& outRows) {
    outRows.clear();
    if (setIds.empty())
        return;
    for (size_t nRow = 0; nRow < arrRowIds.size(); ++nRow) {
        if (setIds.count(arrRowIds[nRow]) != 0)
            outRows.push_back(static_cast<int>(nRow));
    }
}
