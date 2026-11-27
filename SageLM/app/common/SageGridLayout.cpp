#include "pch.h"
#include "app/common/SageGridLayout.h"

SageGridLayout::SageGridLayout()
    : m_nFrozenCount(0) {
}

void SageGridLayout::SetColumns(const std::vector<int>& arrWidths, const std::vector<int>& arrGroups, int nFrozenCount) {
    m_arrWidths = arrWidths;
    m_arrGroups = arrGroups;
    m_arrGroups.resize(m_arrWidths.size(), SAGE_GRID_NO_GROUP);

    int nGroupCount = 0;
    for (size_t i = 0; i < m_arrGroups.size(); ++i) {
        if (m_arrGroups[i] + 1 > nGroupCount)
            nGroupCount = m_arrGroups[i] + 1;
    }
    m_arrGroupVisible.assign(nGroupCount, TRUE);

    m_nFrozenCount = nFrozenCount;
    if (m_nFrozenCount < 0)
        m_nFrozenCount = 0;
    if (m_nFrozenCount > GetColumnCount())
        m_nFrozenCount = GetColumnCount();
}

void SageGridLayout::SetGroupVisible(int nGroup, BOOL bVisible) {
    if (nGroup < 0 || nGroup >= static_cast<int>(m_arrGroupVisible.size()))
        return;
    m_arrGroupVisible[nGroup] = bVisible;
}

int SageGridLayout::GetColumnCount() const {
    return static_cast<int>(m_arrWidths.size());
}

int SageGridLayout::GetFrozenCount() const {
    return m_nFrozenCount;
}

int SageGridLayout::GetColumnGroup(int nColumn) const {
    if (nColumn < 0 || nColumn >= GetColumnCount())
        return SAGE_GRID_NO_GROUP;
    return m_arrGroups[nColumn];
}

int SageGridLayout::GetColumnWidth(int nColumn) const {
    if (nColumn < 0 || nColumn >= GetColumnCount())
        return 0;
    return m_arrWidths[nColumn];
}

BOOL SageGridLayout::IsGroupVisible(int nGroup) const {
    if (nGroup < 0 || nGroup >= static_cast<int>(m_arrGroupVisible.size()))
        return TRUE;
    return m_arrGroupVisible[nGroup];
}

BOOL SageGridLayout::IsColumnVisible(int nColumn) const {
    if (nColumn < 0 || nColumn >= GetColumnCount())
        return FALSE;
    if (IsFrozenColumn(nColumn))
        return TRUE;
    return IsGroupVisible(m_arrGroups[nColumn]);
}

BOOL SageGridLayout::IsFrozenColumn(int nColumn) const {
    return (nColumn >= 0 && nColumn < m_nFrozenCount) ? TRUE : FALSE;
}

int SageGridLayout::GetFrozenWidth() const {
    int nWidth = 0;
    for (int i = 0; i < m_nFrozenCount; ++i)
        nWidth += m_arrWidths[i];
    return nWidth;
}

int SageGridLayout::GetScrollContentWidth() const {
    int nWidth = 0;
    for (int i = m_nFrozenCount; i < GetColumnCount(); ++i) {
        if (IsColumnVisible(i))
            nWidth += m_arrWidths[i];
    }
    return nWidth;
}

int SageGridLayout::ClampScrollOffset(int nScrollOffset, int nScrollViewWidth) const {
    int nMaxOffset = GetScrollContentWidth() - nScrollViewWidth;
    if (nMaxOffset < 0)
        nMaxOffset = 0;
    if (nScrollOffset > nMaxOffset)
        nScrollOffset = nMaxOffset;
    if (nScrollOffset < 0)
        nScrollOffset = 0;
    return nScrollOffset;
}

int SageGridLayout::FindScrollColumnPosition(int nColumn) const {
    int nPosition = 0;
    for (int i = m_nFrozenCount; i < nColumn; ++i) {
        if (IsColumnVisible(i))
            nPosition += m_arrWidths[i];
    }
    return nPosition;
}

BOOL SageGridLayout::FindColumnLeft(int nColumn, int nScrollOffset, int& nLeft) const {
    nLeft = 0;
    if (!IsColumnVisible(nColumn))
        return FALSE;

    if (IsFrozenColumn(nColumn)) {
        for (int i = 0; i < nColumn; ++i)
            nLeft += m_arrWidths[i];
        return TRUE;
    }

    nLeft = GetFrozenWidth() + FindScrollColumnPosition(nColumn) - nScrollOffset;
    return TRUE;
}

int SageGridLayout::HitTestColumn(int nX, int nScrollOffset) const {
    if (nX < 0)
        return SAGE_GRID_NO_COLUMN;

    int nFrozenWidth = GetFrozenWidth();
    if (nX < nFrozenWidth) {
        int nRight = 0;
        for (int i = 0; i < m_nFrozenCount; ++i) {
            nRight += m_arrWidths[i];
            if (nX < nRight)
                return i;
        }
        return SAGE_GRID_NO_COLUMN;
    }

    int nContentX = nX - nFrozenWidth + nScrollOffset;
    int nRight = 0;
    for (int i = m_nFrozenCount; i < GetColumnCount(); ++i) {
        if (!IsColumnVisible(i))
            continue;
        nRight += m_arrWidths[i];
        if (nContentX < nRight)
            return i;
    }
    return SAGE_GRID_NO_COLUMN;
}

int SageGridLayout::ClampTopRow(int nTopRow, int nRowCount, int nVisibleRowCount) {
    int nMaxTop = nRowCount - nVisibleRowCount;
    if (nMaxTop < 0)
        nMaxTop = 0;
    if (nTopRow > nMaxTop)
        nTopRow = nMaxTop;
    if (nTopRow < 0)
        nTopRow = 0;
    return nTopRow;
}

int SageGridLayout::CalcVisibleRowCount(int nBodyHeight, int nRowHeight) {
    if (nBodyHeight <= 0 || nRowHeight <= 0)
        return 0;
    return (nBodyHeight + nRowHeight - 1) / nRowHeight;
}

SageGridRowRange SageGridLayout::CalcVisibleRows(int nTopRow, int nVisibleRowCount, int nRowCount) {
    SageGridRowRange range;
    if (nRowCount <= 0 || nVisibleRowCount <= 0 || nTopRow < 0 || nTopRow >= nRowCount)
        return range;

    range.nFirst = nTopRow;
    range.nLast = nTopRow + nVisibleRowCount - 1;
    if (range.nLast >= nRowCount)
        range.nLast = nRowCount - 1;
    return range;
}

int SageGridLayout::HitTestRow(int nY, int nTopRow, int nRowHeight, int nRowCount) {
    if (nY < 0 || nRowHeight <= 0)
        return SAGE_GRID_NO_ROW;
    int nRow = nTopRow + nY / nRowHeight;
    if (nRow < 0 || nRow >= nRowCount)
        return SAGE_GRID_NO_ROW;
    return nRow;
}
