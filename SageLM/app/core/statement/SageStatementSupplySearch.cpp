#include "pch.h"
#include <algorithm>
#include <bit>
#include <numeric>
#include "app/core/statement/SageStatementSupplySearch.h"

SageStatementSupplySearch::SageStatementSupplySearch() {
    m_nStepSupply = 0;
    m_nStepCount = 0;
    m_nLineCount = 0;
}

BOOL SageStatementSupplySearch::Build(
    const std::vector<SageStatementItemDto>& arrItems,
    SageMoney nMaxSupply,
    CString& strError) {
    m_nLineCount = static_cast<int>(arrItems.size());
    m_nStepSupply = 0;
    for (const SageStatementItemDto& item : arrItems)
        m_nStepSupply = std::gcd(m_nStepSupply, item.m_nUnitPrice);

    m_nStepCount = nMaxSupply / m_nStepSupply + 1;
    if (m_nStepCount > SAGE_STATEMENT_SPLIT_MAX_SEARCH_STATES) {
        strError = SAGE_UI_STATEMENT_SEARCH_TOO_LARGE;
        return FALSE;
    }

    m_arrPieces.clear();
    m_arrReachBits.assign(
        static_cast<size_t>((m_nStepCount + SAGE_STATEMENT_SEARCH_WORD_BITS - 1) / SAGE_STATEMENT_SEARCH_WORD_BITS), 0);
    m_arrReachedByPiece.assign(static_cast<size_t>(m_nStepCount), SAGE_STATEMENT_NO_INDEX);
    m_arrReachBits[0] = 1;

    for (int nLine = 0; nLine < m_nLineCount; ++nLine)
        AddPieces(nLine, arrItems[nLine]);
    return TRUE;
}

LONGLONG SageStatementSupplySearch::GetMaxStep() const {
    return m_nStepCount - 1;
}

SageMoney SageStatementSupplySearch::GetStepSupply() const {
    return m_nStepSupply;
}

BOOL SageStatementSupplySearch::IsReachable(LONGLONG nStep) const {
    ULONGLONG nWord = m_arrReachBits[static_cast<size_t>(nStep / SAGE_STATEMENT_SEARCH_WORD_BITS)];
    return ((nWord >> (nStep % SAGE_STATEMENT_SEARCH_WORD_BITS)) & 1) != 0;
}

void SageStatementSupplySearch::TakeQuantities(LONGLONG nStep, std::vector<int>& outQuantities) const {
    outQuantities.assign(static_cast<size_t>(m_nLineCount), 0);
    while (nStep > 0) {
        const SagePiece& piece = m_arrPieces[m_arrReachedByPiece[static_cast<size_t>(nStep)]];
        outQuantities[piece.m_nLine] += piece.m_nQuantity;
        nStep -= piece.m_nSteps;
    }
}

void SageStatementSupplySearch::AddPieces(int nLine, const SageStatementItemDto& item) {
    LONGLONG nUnitSteps = item.m_nUnitPrice / m_nStepSupply;
    LONGLONG nChunk = 1;
    int nLeft = item.m_nQuantity;
    while (nLeft > 0) {
        int nTake = static_cast<int>((std::min)(nChunk, static_cast<LONGLONG>(nLeft)));
        LONGLONG nSteps = nUnitSteps * nTake;
        if (nSteps >= m_nStepCount)
            return;

        SagePiece piece;
        piece.m_nLine = nLine;
        piece.m_nQuantity = nTake;
        piece.m_nSteps = nSteps;
        m_arrPieces.push_back(piece);
        ReachWithPiece(static_cast<int>(m_arrPieces.size()) - 1);

        nLeft -= nTake;
        nChunk *= 2;
    }
}

void SageStatementSupplySearch::ReachWithPiece(int nPiece) {
    LONGLONG nSteps = m_arrPieces[nPiece].m_nSteps;
    LONGLONG nWordShift = nSteps / SAGE_STATEMENT_SEARCH_WORD_BITS;
    int nBitShift = static_cast<int>(nSteps % SAGE_STATEMENT_SEARCH_WORD_BITS);
    LONGLONG nWordCount = static_cast<LONGLONG>(m_arrReachBits.size());
    int nLastWordBits = static_cast<int>(m_nStepCount % SAGE_STATEMENT_SEARCH_WORD_BITS);
    ULONGLONG nLastWordMask = (nLastWordBits == 0) ? ~0ULL : ((1ULL << nLastWordBits) - 1);

    for (LONGLONG nWord = nWordCount - 1; nWord >= nWordShift; --nWord) {
        LONGLONG nSource = nWord - nWordShift;
        ULONGLONG nShifted = m_arrReachBits[static_cast<size_t>(nSource)] << nBitShift;
        if (nBitShift != 0 && nSource > 0)
            nShifted |= m_arrReachBits[static_cast<size_t>(nSource - 1)] >> (SAGE_STATEMENT_SEARCH_WORD_BITS - nBitShift);

        ULONGLONG nNewlyReached = nShifted & ~m_arrReachBits[static_cast<size_t>(nWord)];
        if (nWord == nWordCount - 1)
            nNewlyReached &= nLastWordMask;
        m_arrReachBits[static_cast<size_t>(nWord)] |= nNewlyReached;

        while (nNewlyReached != 0) {
            int nBit = std::countr_zero(nNewlyReached);
            m_arrReachedByPiece[static_cast<size_t>(nWord * SAGE_STATEMENT_SEARCH_WORD_BITS + nBit)] = nPiece;
            nNewlyReached &= nNewlyReached - 1;
        }
    }
}
