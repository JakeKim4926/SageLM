#pragma once

#include "app/core/order/SageOrderDto.h"
#include "app/core/ledger/SageLedgerTypes.h"

namespace SageOrderEntry {
    BOOL IsBlankLine(const SageOrderLineDto& line);
    void RenumberLines(const CString& strPrefix, std::vector<SageOrderLineDto>& arrLines);
    void Validate(const SageOrderHeaderDto& header, const std::vector<SageOrderLineDto>& arrLines,
                  std::vector<SageOrderIssueDto>& outIssues);
    void AddExistingOrderNoIssues(const std::vector<SageOrderLineDto>& arrLines, const std::vector<CString>& arrExistingNos,
                                  std::vector<SageOrderIssueDto>& ioIssues);
    CString BuildIssueSummary(const std::vector<SageOrderIssueDto>& arrIssues);
    SageLedgerRecord BuildRecord(const SageOrderHeaderDto& header, const SageOrderLineDto& line);
    void BuildRecords(const SageOrderHeaderDto& header, const std::vector<SageOrderLineDto>& arrLines,
                      std::vector<SageLedgerRecord>& outRecords);
    SageOrderTotalsDto CalcTotals(const std::vector<SageOrderLineDto>& arrLines);
}
