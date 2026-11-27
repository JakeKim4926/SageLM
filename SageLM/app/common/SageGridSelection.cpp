#include "pch.h"
#include "app/common/SageGridSelection.h"
#include "app/common/SageGridLayout.h"

SageGridSelection::SageGridSelection()
    : m_nSelectedCount(0)
    , m_nAnchorRow(SAGE_GRID_NO_ROW) {
}

void SageGridSelection::Reset(int nRowCount) {
    if (nRowCount < 0)
        nRowCount = 0;
    m_arrSelected.assign(nRowCount, 0);
    m_nSelectedCount = 0;
    m_nAnchorRow = SAGE_GRID_NO_ROW;
}

BOOL SageGridSelection::IsValidRow(int nRow) const {
    return (nRow >= 0 && nRow < GetRowCount()) ? TRUE : FALSE;
}

void SageGridSelection::SetSelected(int nRow, BOOL bSelected) {
    unsigned char nNew = bSelected ? 1 : 0;
    if (m_arrSelected[nRow] == nNew)
        return;
    m_arrSelected[nRow] = nNew;
    m_nSelectedCount += bSelected ? 1 : -1;
}

void SageGridSelection::SelectOnly(int nRow) {
    if (!IsValidRow(nRow))
        return;
    Clear();
    SetSelected(nRow, TRUE);
    m_nAnchorRow = nRow;
}

void SageGridSelection::Toggle(int nRow) {
    if (!IsValidRow(nRow))
        return;
    SetSelected(nRow, IsSelected(nRow) ? FALSE : TRUE);
    m_nAnchorRow = nRow;
}

void SageGridSelection::SelectRange(int nAnchorRow, int nRow) {
    if (!IsValidRow(nRow))
        return;
    if (!IsValidRow(nAnchorRow))
        nAnchorRow = nRow;

    std::fill(m_arrSelected.begin(), m_arrSelected.end(), static_cast<unsigned char>(0));
    m_nSelectedCount = 0;

    int nFirst = (nAnchorRow < nRow) ? nAnchorRow : nRow;
    int nLast = (nAnchorRow < nRow) ? nRow : nAnchorRow;
    for (int i = nFirst; i <= nLast; ++i)
        m_arrSelected[i] = 1;
    m_nSelectedCount = nLast - nFirst + 1;
    m_nAnchorRow = nAnchorRow;
}

void SageGridSelection::SelectAll() {
    std::fill(m_arrSelected.begin(), m_arrSelected.end(), static_cast<unsigned char>(1));
    m_nSelectedCount = GetRowCount();
}

void SageGridSelection::Clear() {
    std::fill(m_arrSelected.begin(), m_arrSelected.end(), static_cast<unsigned char>(0));
    m_nSelectedCount = 0;
}

BOOL SageGridSelection::IsSelected(int nRow) const {
    if (!IsValidRow(nRow))
        return FALSE;
    return (m_arrSelected[nRow] != 0) ? TRUE : FALSE;
}

int SageGridSelection::GetRowCount() const {
    return static_cast<int>(m_arrSelected.size());
}

int SageGridSelection::GetSelectedCount() const {
    return m_nSelectedCount;
}

int SageGridSelection::GetAnchorRow() const {
    return m_nAnchorRow;
}

int SageGridSelection::GetFirstSelectedRow() const {
    if (m_nSelectedCount == 0)
        return SAGE_GRID_NO_ROW;
    for (int i = 0; i < GetRowCount(); ++i) {
        if (m_arrSelected[i] != 0)
            return i;
    }
    return SAGE_GRID_NO_ROW;
}

void SageGridSelection::GetSelectedRows(std::vector<int>& arrRows) const {
    arrRows.clear();
    arrRows.reserve(m_nSelectedCount);
    for (int i = 0; i < GetRowCount(); ++i) {
        if (m_arrSelected[i] != 0)
            arrRows.push_back(i);
    }
}
