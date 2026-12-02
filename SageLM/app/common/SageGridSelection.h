#pragma once

#include <vector>

class SageGridSelection
{
public:
    SageGridSelection();

public:
    void Reset(int nRowCount);
    void SelectOnly(int nRow);
    void Toggle(int nRow);
    void SelectRange(int nAnchorRow, int nRow);
    void SelectAll();
    void Clear();

    BOOL IsSelected(int nRow) const;
    int  GetRowCount() const;
    int  GetSelectedCount() const;
    int  GetAnchorRow() const;
    int  GetFirstSelectedRow() const;
    void GetSelectedRows(std::vector<int>& arrRows) const;

private:
    BOOL IsValidRow(int nRow) const;
    void SetSelected(int nRow, BOOL bSelected);

private:
    std::vector<unsigned char> m_arrSelected;
    int m_nSelectedCount;
    int m_nAnchorRow;
};
