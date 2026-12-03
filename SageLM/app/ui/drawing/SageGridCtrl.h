#pragma once

#include "pch.h"
#include "app/common/SageGridLayout.h"
#include "app/common/SageGridSelection.h"
#include "app/ui/drawing/SageScrollBar.h"

enum SageGridCellStyle
{
    SAGE_GRID_CELL_TEXT,
    SAGE_GRID_CELL_EMPTY_MARK,
    SAGE_GRID_CELL_CHECK_MARK,
    SAGE_GRID_CELL_BADGE,
    SAGE_GRID_CELL_TOGGLE,
    SAGE_GRID_CELL_NOTE,
    SAGE_GRID_CELL_CHECK_BOX,
    SAGE_GRID_CELL_MENU_BUTTON,
    SAGE_GRID_CELL_TAG_TEXT,
    SAGE_GRID_CELL_RADIO
};

struct SageGridCell
{
    SageGridCell() {
        nStyle = SAGE_GRID_CELL_TEXT;
        nBadge = 0;
        bChecked = FALSE;
    }

    CString strText;
    CString strTag;
    SageGridCellStyle nStyle;
    int nBadge;
    BOOL bChecked;
};

struct SageGridColumnSpec
{
    SageGridColumnSpec() {
        pszLetter = L"";
        pszLabel = L"";
        nWidth = 0;
        nAlign = DT_LEFT;
        nGroup = SAGE_GRID_NO_GROUP;
        bSelectionCheck = FALSE;
        bHeaderCheck = FALSE;
    }

    LPCWSTR pszLetter;
    LPCWSTR pszLabel;
    int nWidth;
    UINT nAlign;
    int nGroup;
    BOOL bSelectionCheck;
    BOOL bHeaderCheck;
};

struct SageGridBadgeStyle
{
    SageGridBadgeStyle() {
        clrBackground = CLR_NONE;
        clrBorder = CLR_NONE;
        clrText = CLR_NONE;
    }

    COLORREF clrBackground;
    COLORREF clrBorder;
    COLORREF clrText;
};

class ISageGridDataSource
{
public:
    virtual ~ISageGridDataSource() {}

    virtual BOOL FindCell(int nRow, int nColumn, SageGridCell& cell) const = 0;
};

class CSageGridCtrl : public CWnd
{
public:
    CSageGridCtrl();

public:
    BOOL Create(CWnd* pParent, UINT nId);
    void SetDataSource(const ISageGridDataSource* pDataSource);
    void SetColumns(const std::vector<SageGridColumnSpec>& arrColumns,
                    const std::vector<CString>& arrGroupLabels, int nFrozenCount);
    void SetBadgeStyle(int nBadge, const SageGridBadgeStyle& style);
    void SetGroupVisible(int nGroup, BOOL bVisible);
    void SetRowCount(int nRowCount);
    void SetSortState(int nColumn, BOOL bAscending);
    void SetGroupRowVisible(BOOL bVisible);
    void SetScrollBarsVisible(BOOL bVisible);
    void SetToggleOnClick(BOOL bToggle);
    void SetOutlineVisible(BOOL bVisible);
    void SetSelectionVisible(BOOL bVisible);
    void SetHeaderChecked(BOOL bChecked);
    void SetGroupRowCheckLabel(const CString& strLabel);
    int  CalcHeightForRows(int nRowCount) const;
    void InvalidateRows(int nFirstRow, int nLastRow);
    void ClearSelection();
    void SelectAll();
    void SelectOnlyRow(int nRow);
    void SelectRows(const std::vector<int>& arrRows);
    BOOL FindCellRect(int nRow, int nColumn, CRect& rectCell) const;
    void ScrollRowIntoView(int nRow);

    int GetRowCount() const;
    const SageGridSelection& GetSelection() const;
    SageGridRowRange GetVisibleRows() const;

protected:
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp);
    afx_msg void OnNcPaint();
    afx_msg void OnPaint();
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
    afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
    afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);
    afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
    afx_msg UINT OnGetDlgCode();
    DECLARE_MESSAGE_MAP()

private:
    int  GetGroupRowHeight() const;
    int  GetHeaderBottom() const;
    CRect GetBodyRect() const;
    int  GetScrollViewLeft() const;
    int  GetVisibleRowCount() const;
    void LayoutScrollBars();
    void UpdateScrollBars();
    void ScrollToTopRow(int nTopRow);
    void ScrollHorizontally(int nOffset);
    void EnsureRowVisible(int nRow);
    void MoveFocusRow(int nRow, BOOL bExtend);
    void NotifyParent(UINT nMessage, WPARAM wParam, LPARAM lParam);
    void NotifyVisibleRowsIfChanged();
    int  FindSelectionCheckColumn() const;

    void DrawGroupRow(CDC& dc);
    void DrawGroupLabel(CDC& dc, int nGroup, int nLeft, int nRight);
    BOOL FindGroupRowCheckRect(CRect& rectCheck) const;
    void DrawGroupRowCheck(CDC& dc);
    void DrawHeaderRow(CDC& dc);
    void DrawHeaderCell(CDC& dc, int nColumn, const CRect& rectCell);
    void DrawSortArrow(CDC& dc, int nX, int nCenterY, BOOL bAscending);
    void DrawBody(CDC& dc);
    void DrawRow(CDC& dc, int nRow, const CRect& rectRow);
    void DrawCell(CDC& dc, int nRow, int nColumn, const CRect& rectCell);
    void DrawBadge(CDC& dc, const SageGridCell& cell, const CRect& rectCell, UINT nAlign);
    void DrawCheckMark(CDC& dc, const CRect& rectCell);
    void DrawToggle(CDC& dc, const SageGridCell& cell, const CRect& rectCell);
    void DrawMenuButton(CDC& dc, const SageGridCell& cell, const CRect& rectCell);
    void DrawTagText(CDC& dc, const SageGridCell& cell, const CRect& rectText);
    void DrawRadio(CDC& dc, const SageGridCell& cell, const CRect& rectCell);
    void DrawFrozenBorder(CDC& dc, const CRect& rectBody);
    BOOL FindColumnRect(int nColumn, int nTop, int nBottom, CRect& rectColumn) const;

private:
    const ISageGridDataSource* m_pDataSource;
    std::vector<SageGridColumnSpec> m_arrColumns;
    std::vector<CString> m_arrGroupLabels;
    std::vector<SageGridBadgeStyle> m_arrBadgeStyles;
    SageGridLayout m_layout;
    SageGridSelection m_selection;
    CSageScrollBar m_wndVScroll;
    CSageScrollBar m_wndHScroll;
    int m_nRowCount;
    int m_nTopRow;
    int m_nScrollOffset;
    int m_nFocusRow;
    int m_nSortColumn;
    BOOL m_bSortAscending;
    BOOL m_bGroupRowVisible;
    BOOL m_bScrollBarsVisible;
    BOOL m_bToggleOnClick;
    BOOL m_bOutlineVisible;
    BOOL m_bSelectionVisible;
    BOOL m_bHeaderChecked;
    CString m_strGroupRowCheckLabel;
    SageGridRowRange m_lastNotifiedRows;
};
