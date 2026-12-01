#pragma once

#include "pch.h"
#include <vector>
#include "app/ui/drawing/SageScrollBar.h"

struct SageSuggestRow
{
    CString strText;
    std::vector<BOOL> arrBold;
    CString strFirstValue;
    CString strSecondValue;
};

class ISageSuggestDataSource
{
public:
    virtual ~ISageSuggestDataSource() {}
    virtual BOOL FindSuggestRow(int nIndex, SageSuggestRow& row) const = 0;
};

class CSageSuggestList : public CWnd
{
public:
    CSageSuggestList();

public:
    BOOL Create(CWnd* pParent, UINT nId);
    void SetDataSource(ISageSuggestDataSource* pDataSource);
    void SetHeader(const CString& strCaption, const CString& strFirstLabel, const CString& strSecondLabel);
    void SetRowCount(int nRowCount);
    int  GetRowCount() const;
    int  GetSelectedIndex() const;
    void MoveSelection(int nDelta);
    static int CalcHeight(int nRowCount);

protected:
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnPaint();
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
    afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
    DECLARE_MESSAGE_MAP()

private:
    CRect GetRowsRect() const;
    int  GetVisibleRowCount() const;
    BOOL IsScrollable() const;
    void ScrollToTopRow(int nTopRow);
    void EnsureSelectionVisible();
    void UpdateScrollBar();
    void DrawHeader(CDC& dc, const CRect& rectHeader);
    void DrawRow(CDC& dc, int nIndex, const CRect& rectRow);
    void DrawMarkedText(CDC& dc, const SageSuggestRow& row, const CRect& rectText, CFont* pBaseFont, CFont* pBoldFont);
    void DrawValue(CDC& dc, const CString& strValue, const CRect& rectValue, COLORREF colorText);

private:
    ISageSuggestDataSource* m_pDataSource;
    CString m_strCaption;
    CString m_strFirstLabel;
    CString m_strSecondLabel;
    int m_nRowCount;
    int m_nSelected;
    int m_nTopRow;
    CSageScrollBar m_wndVScroll;
};
