#pragma once

#include "app/core/statement/SageStatementBoardDto.h"
#include "app/core/statement/SageStatementPublishDto.h"

class SageStatementBoard
{
public:
    SageStatementBoard();

    void Start(const std::vector<SageStatementItemDto>& arrTargets, BOOL bSplitRuleEnabled, const CString& strDefaultDate);
    void Clear();
    void SetIncluded(int nTargetIndex, BOOL bIncluded);
    void SetSheetDate(int nSheetIndex, const CString& strDate);
    void SetAllIncluded(BOOL bIncluded);
    void AddSheet();
    BOOL RemoveEmptySheet(int nSheetIndex);
    BOOL MoveLine(int nFromSheet, int nLineIndex, int nToSheet);
    BOOL SplitLine(int nFromSheet, int nLineIndex, int nQuantity, int nToSheet);
    BOOL PreviewSplit(int nFromSheet, int nLineIndex, int nQuantity, int nToSheet, SageStatementBoardCheckDto& outCheck) const;

    BOOL NeedsSplitQuestion() const;
    BOOL IsSplitRuleEnabled() const;
    BOOL IsDirty() const;
    BOOL IsIncluded(int nTargetIndex) const;
    BOOL AreAllIncluded() const;
    int GetTargetQuantity(__int64 nOrderItemId) const;
    int GetIncludedCount() const;
    int GetLeftOutOverLimitCount() const;
    const std::vector<SageStatementItemDto>& GetTargets() const;
    const std::vector<SageStatementBoardSheetDto>& GetSheets() const;
    void BuildCheck(SageStatementBoardCheckDto& outCheck) const;
    void BuildDocuments(std::vector<SageStatementDocumentDto>& arrDocuments) const;

    static SageMoney CalcLineTotal(const SageStatementItemDto& item);

private:
    void BuildSheets();
    void RemoveTargetLines(__int64 nOrderItemId);
    BOOL IsValidLine(int nSheetIndex, int nLineIndex) const;
    void AddLineToSheet(int nSheetIndex, const SageStatementItemDto& line);
    void CheckSheetStates(SageStatementBoardCheckDto& outCheck) const;
    void CheckRules(SageStatementBoardCheckDto& outCheck) const;
    BOOL IsOverUnitPriceLimit(const SageStatementItemDto& item) const;

private:
    std::vector<SageStatementItemDto> m_arrTargets;
    std::vector<BOOL> m_arrIncluded;
    std::vector<SageStatementBoardSheetDto> m_arrSheets;
    CString m_strDefaultDate;
    BOOL m_bSplitRuleEnabled;
    BOOL m_bDirty;
};
