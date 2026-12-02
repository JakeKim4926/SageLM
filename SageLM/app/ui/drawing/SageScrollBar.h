#pragma once

#include "pch.h"

enum SageScrollBarOrientation
{
    SAGE_SCROLLBAR_VERTICAL,
    SAGE_SCROLLBAR_HORIZONTAL
};

class CSageScrollBar : public CWnd
{
public:
    CSageScrollBar();

public:
    BOOL Create(CWnd* pParent, SageScrollBarOrientation nOrientation);
    void SetScrollRange(int nMin, int nMax, int nPage, int nPos);
    int  GetTrackPos() const;

protected:
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnPaint();
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg LRESULT OnMouseLeave(WPARAM wParam, LPARAM lParam);
    afx_msg void OnTimer(UINT_PTR nIDEvent);
    afx_msg void OnCaptureChanged(CWnd* pWnd);
    DECLARE_MESSAGE_MAP()

private:
    BOOL IsVertical() const;
    BOOL CanScroll() const;
    int  GetTrackLength() const;
    int  GetThumbLength() const;
    int  GetThumbOffset(int nPos) const;
    int  GetPointOffset(const CPoint& point) const;
    CRect GetThumbRect() const;
    int  ClampPos(int nPos) const;
    void NotifyParent(UINT nCode);
    void StartPageRepeat(UINT nCode);
    void StopPageRepeat();
    BOOL IsPointBeforeThumb(const CPoint& point) const;
    BOOL IsPointAfterThumb(const CPoint& point) const;
    COLORREF GetThumbColor() const;

private:
    SageScrollBarOrientation m_nOrientation;
    int m_nMin;
    int m_nMax;
    int m_nPage;
    int m_nPos;
    int m_nTrackPos;
    BOOL m_bHover;
    BOOL m_bDragging;
    BOOL m_bTrackingLeave;
    int m_nDragGrabOffset;
    UINT m_nRepeatCode;
};
