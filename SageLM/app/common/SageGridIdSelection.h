#pragma once

#include <vector>
#include <set>

namespace SageGridIdSelection {
    void CollectIds(const std::vector<__int64>& arrRowIds, const std::vector<int>& arrRows, std::vector<__int64>& outIds);
    void FindRows(const std::vector<__int64>& arrRowIds, const std::set<__int64>& setIds, std::vector<int>& outRows);
}
