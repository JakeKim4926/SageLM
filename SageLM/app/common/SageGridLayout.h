#pragma once

#include <vector>

constexpr int SAGE_GRID_NO_COLUMN = -1;
constexpr int SAGE_GRID_NO_GROUP = -1;
constexpr int SAGE_GRID_NO_ROW = -1;

struct SageGridRowRange
{
    SageGridRowRange() {
        nFirst = SAGE_GRID_NO_ROW;
        nLast = SAGE_GRID_NO_ROW;
    }

    int nFirst;
    int nLast;
};

class SageGridLayout
{
public:
    SageGridLayout();

public:
    void SetColumns(const std::vector<int>& arrWidths, const std::vector<int>& arrGroups, int nFrozenCount);
    void SetGroupVisible(int nGroup, BOOL bVisible);

    int  GetColumnCount() const;
    int  GetFrozenCount() const;
    int  GetColumnGroup(int nColumn) const;
    int  GetColumnWidth(int nColumn) const;
    BOOL IsGroupVisible(int nGroup) const;
    BOOL IsColumnVisible(int nColumn) const;
    BOOL IsFrozenColumn(int nColumn) const;

    int  GetFrozenWidth() const;
    int  GetScrollContentWidth() const;
    int  ClampScrollOffset(int nScrollOffset, int nScrollViewWidth) const;
    BOOL FindColumnLeft(int nColumn, int nScrollOffset, int& nLeft) const;
    int  HitTestColumn(int nX, int nScrollOffset) const;

    static int ClampTopRow(int nTopRow, int nRowCount, int nVisibleRowCount);
    static int CalcVisibleRowCount(int nBodyHeight, int nRowHeight);
    static SageGridRowRange CalcVisibleRows(int nTopRow, int nVisibleRowCount, int nRowCount);
    static int HitTestRow(int nY, int nTopRow, int nRowHeight, int nRowCount);

private:
    int FindScrollColumnPosition(int nColumn) const;

private:
    std::vector<int> m_arrWidths;
    std::vector<int> m_arrGroups;
    std::vector<BOOL> m_arrGroupVisible;
    int m_nFrozenCount;
};
