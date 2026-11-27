#pragma once

#include "app/core/statement/SageStatementDto.h"

class SageStatementRuleChecker
{
public:
    void CheckSheets(
        const std::vector<SageStatementSheetDto>& arrSheets,
        SageStatementCheckResultDto& outResult) const;

private:
    void CheckSheetTotal(int nSheetIndex, SageMoney nTotal, SageStatementCheckResultDto& outResult) const;
    void CheckSheetLines(int nSheetIndex, const SageStatementSheetDto& sheet, SageStatementCheckResultDto& outResult) const;
    void CheckDuplicateTotals(const std::vector<SageMoney>& arrTotals, SageStatementCheckResultDto& outResult) const;
    void AddIssue(
        std::vector<SageStatementIssueDto>& arrIssues,
        SageStatementIssueKind nKind,
        int nSheetIndex,
        int nOtherSheetIndex,
        int nLineIndex) const;
};
