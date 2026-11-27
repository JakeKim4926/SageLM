#pragma once

#include "app/core/statement/SageStatementDto.h"

class SageStatementSupplySearch
{
public:
    SageStatementSupplySearch();

    BOOL Build(const std::vector<SageStatementItemDto>& arrItems, SageMoney nMaxSupply, CString& strError);
    LONGLONG GetMaxStep() const;
    SageMoney GetStepSupply() const;
    BOOL IsReachable(LONGLONG nStep) const;
    void TakeQuantities(LONGLONG nStep, std::vector<int>& outQuantities) const;

private:
    struct SagePiece
    {
        int m_nLine;
        int m_nQuantity;
        LONGLONG m_nSteps;
    };

    void AddPieces(int nLine, const SageStatementItemDto& item);
    void ReachWithPiece(int nPiece);

    std::vector<SagePiece> m_arrPieces;
    std::vector<ULONGLONG> m_arrReachBits;
    std::vector<int> m_arrReachedByPiece;
    SageMoney m_nStepSupply;
    LONGLONG m_nStepCount;
    int m_nLineCount;
};
