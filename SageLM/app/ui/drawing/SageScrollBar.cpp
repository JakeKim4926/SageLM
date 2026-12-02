#include "pch.h"
#include "app/ui/drawing/SageScrollBar.h"
#include "SageDefine.h"

BEGIN_MESSAGE_MAP(CSageScrollBar, CWnd)
    ON_WM_ERASEBKGND()
    ON_WM_PAINT()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_MOUSEMOVE()
    ON_MESSAGE(WM_MOUSELEAVE, &CSageScrollBar::OnMouseLeave)
    ON_WM_TIMER()
    ON_WM_CAPTURECHANGED()
END_MESSAGE_MAP()

CSageScrollBar::CSageScrollBar()
    : m_nOrientation(SAGE_SCROLLBAR_VERTICAL)
    , m_nMin(0)
    , m_nMax(0)
    , m_nPage(0)
    , m_nPos(0)
    , m_nTrackPos(0)
    , m_bHover(FALSE)
    , m_bDragging(FALSE)
    , m_bTrackingLeave(FALSE)
    , m_nDragGrabOffset(0)
    , m_nRepeatCode(0) {
}

BOOL CSageScrollBar::Create(CWnd* pParent, SageScrollBarOrientation nOrientation) {
    m_nOrientation = nOrientation;
    CRect rectEmpty(0, 0, 0, 0);
    return CWnd::CreateEx(0, AfxRegisterWndClass(0, ::LoadCursor(NULL, IDC_ARROW)), NULL,
                          WS_CHILD | WS_VISIBLE, rectEmpty, pParent, 0);
}

void CSageScrollBar::SetScrollRange(int nMin, int nMax, int nPage, int nPos) {
    m_nMin = nMin;
    m_nMax = (nMax < nMin) ? nMin : nMax;
    m_nPage = (nPage < 0) ? 0 : nPage;
    m_nPos = ClampPos(nPos);
    if (!m_bDragging)
        m_nTrackPos = m_nPos;
    if (::IsWindow(GetSafeHwnd()))
        Invalidate(FALSE);
}

int CSageScrollBar::GetTrackPos() const {
    return m_nTrackPos;
}

BOOL CSageScrollBar::IsVertical() const {
    return (m_nOrientation == SAGE_SCROLLBAR_VERTICAL) ? TRUE : FALSE;
}

BOOL CSageScrollBar::CanScroll() const {
    return (m_nPage > 0 && m_nMax - m_nMin + 1 > m_nPage) ? TRUE : FALSE;
}

int CSageScrollBar::ClampPos(int nPos) const {
    int nMaxPos = m_nMax - m_nPage + 1;
    if (nMaxPos < m_nMin)
        nMaxPos = m_nMin;
    if (nPos > nMaxPos)
        nPos = nMaxPos;
    if (nPos < m_nMin)
        nPos = m_nMin;
    return nPos;
}

int CSageScrollBar::GetTrackLength() const {
    CRect rectClient;
    GetClientRect(&rectClient);
    int nLength = (IsVertical() ? rectClient.Height() : rectClient.Width()) - SAGE_SCROLLBAR_INSET * 2;
    return (nLength > 0) ? nLength : 0;
}

int CSageScrollBar::GetThumbLength() const {
    int nTrack = GetTrackLength();
    __int64 nRange = static_cast<__int64>(m_nMax) - m_nMin + 1;
    __int64 nLength = (nRange > 0) ? static_cast<__int64>(nTrack) * m_nPage / nRange : nTrack;
    if (nLength < SAGE_SCROLLBAR_MIN_THUMB_LENGTH)
        nLength = SAGE_SCROLLBAR_MIN_THUMB_LENGTH;
    if (nLength > nTrack)
        nLength = nTrack;
    return static_cast<int>(nLength);
}

int CSageScrollBar::GetThumbOffset(int nPos) const {
    int nSpan = GetTrackLength() - GetThumbLength();
    __int64 nRange = static_cast<__int64>(m_nMax) - m_nMin + 1 - m_nPage;
    if (nSpan <= 0 || nRange <= 0)
        return 0;
    return static_cast<int>(static_cast<__int64>(nSpan) * (nPos - m_nMin) / nRange);
}

CRect CSageScrollBar::GetThumbRect() const {
    CRect rectClient;
    GetClientRect(&rectClient);
    int nStart = SAGE_SCROLLBAR_INSET + GetThumbOffset(m_bDragging ? m_nTrackPos : m_nPos);
    int nEnd = nStart + GetThumbLength();
    if (IsVertical())
        return CRect(SAGE_SCROLLBAR_INSET, nStart, rectClient.right - SAGE_SCROLLBAR_INSET, nEnd);
    return CRect(nStart, SAGE_SCROLLBAR_INSET, nEnd, rectClient.bottom - SAGE_SCROLLBAR_INSET);
}

int CSageScrollBar::GetPointOffset(const CPoint& point) const {
    return IsVertical() ? point.y : point.x;
}

COLORREF CSageScrollBar::GetThumbColor() const {
    if (m_bDragging)
        return SAGE_COLOR_SCROLLBAR_THUMB_DRAG;
    if (m_bHover)
        return SAGE_COLOR_SCROLLBAR_THUMB_HOVER;
    return SAGE_COLOR_SCROLLBAR_THUMB;
}

BOOL CSageScrollBar::OnEraseBkgnd(CDC* pDC) {
    UNREFERENCED_PARAMETER(pDC);
    return TRUE;
}

void CSageScrollBar::OnPaint() {
    CPaintDC dc(this);
    CRect rectClient;
    GetClientRect(&rectClient);
    dc.FillSolidRect(rectClient, SAGE_COLOR_SCROLLBAR_TRACK);
    if (CanScroll())
        dc.FillSolidRect(GetThumbRect(), GetThumbColor());
}

BOOL CSageScrollBar::IsPointBeforeThumb(const CPoint& point) const {
    CRect rectThumb = GetThumbRect();
    return (GetPointOffset(point) < (IsVertical() ? rectThumb.top : rectThumb.left)) ? TRUE : FALSE;
}

BOOL CSageScrollBar::IsPointAfterThumb(const CPoint& point) const {
    CRect rectThumb = GetThumbRect();
    return (GetPointOffset(point) >= (IsVertical() ? rectThumb.bottom : rectThumb.right)) ? TRUE : FALSE;
}

void CSageScrollBar::OnLButtonDown(UINT nFlags, CPoint point) {
    UNREFERENCED_PARAMETER(nFlags);
    if (!CanScroll())
        return;
    SetCapture();
    if (IsPointBeforeThumb(point)) {
        StartPageRepeat(SB_PAGEUP);
        return;
    }
    if (IsPointAfterThumb(point)) {
        StartPageRepeat(SB_PAGEDOWN);
        return;
    }
    CRect rectThumb = GetThumbRect();
    m_nDragGrabOffset = GetPointOffset(point) - (IsVertical() ? rectThumb.top : rectThumb.left);
    m_nTrackPos = m_nPos;
    m_bDragging = TRUE;
    Invalidate(FALSE);
}

void CSageScrollBar::OnMouseMove(UINT nFlags, CPoint point) {
    UNREFERENCED_PARAMETER(nFlags);
    if (!m_bTrackingLeave) {
        TRACKMOUSEEVENT track = {};
        track.cbSize = sizeof(track);
        track.dwFlags = TME_LEAVE;
        track.hwndTrack = GetSafeHwnd();
        m_bTrackingLeave = ::TrackMouseEvent(&track);
    }
    BOOL bHover = GetThumbRect().PtInRect(point);
    if (bHover != m_bHover) {
        m_bHover = bHover;
        Invalidate(FALSE);
    }
    if (!m_bDragging)
        return;

    int nSpan = GetTrackLength() - GetThumbLength();
    __int64 nRange = static_cast<__int64>(m_nMax) - m_nMin + 1 - m_nPage;
    if (nSpan <= 0 || nRange <= 0)
        return;
    int nOffset = GetPointOffset(point) - SAGE_SCROLLBAR_INSET - m_nDragGrabOffset;
    if (nOffset < 0)
        nOffset = 0;
    if (nOffset > nSpan)
        nOffset = nSpan;
    int nPos = ClampPos(m_nMin + static_cast<int>((static_cast<__int64>(nOffset) * nRange + nSpan / 2) / nSpan));
    if (nPos == m_nTrackPos)
        return;
    m_nTrackPos = nPos;
    Invalidate(FALSE);
    NotifyParent(SB_THUMBTRACK);
}

void CSageScrollBar::OnLButtonUp(UINT nFlags, CPoint point) {
    UNREFERENCED_PARAMETER(nFlags);
    UNREFERENCED_PARAMETER(point);
    if (::GetCapture() == GetSafeHwnd())
        ::ReleaseCapture();
}

void CSageScrollBar::OnCaptureChanged(CWnd* pWnd) {
    StopPageRepeat();
    if (m_bDragging) {
        m_bDragging = FALSE;
        NotifyParent(SB_THUMBPOSITION);
        Invalidate(FALSE);
    }
    CWnd::OnCaptureChanged(pWnd);
}

LRESULT CSageScrollBar::OnMouseLeave(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    UNREFERENCED_PARAMETER(lParam);
    m_bTrackingLeave = FALSE;
    if (m_bHover) {
        m_bHover = FALSE;
        Invalidate(FALSE);
    }
    return 0;
}

void CSageScrollBar::StartPageRepeat(UINT nCode) {
    m_nRepeatCode = nCode;
    NotifyParent(nCode);
    SetTimer(SAGE_SCROLLBAR_REPEAT_TIMER_ID, SAGE_SCROLLBAR_REPEAT_DELAY_MS, NULL);
}

void CSageScrollBar::StopPageRepeat() {
    if (m_nRepeatCode == 0)
        return;
    KillTimer(SAGE_SCROLLBAR_REPEAT_TIMER_ID);
    m_nRepeatCode = 0;
}

void CSageScrollBar::OnTimer(UINT_PTR nIDEvent) {
    if (nIDEvent != SAGE_SCROLLBAR_REPEAT_TIMER_ID || m_nRepeatCode == 0) {
        CWnd::OnTimer(nIDEvent);
        return;
    }
    SetTimer(SAGE_SCROLLBAR_REPEAT_TIMER_ID, SAGE_SCROLLBAR_REPEAT_INTERVAL_MS, NULL);
    CPoint point;
    ::GetCursorPos(&point);
    ScreenToClient(&point);
    BOOL bStillOutside = (m_nRepeatCode == SB_PAGEUP) ? IsPointBeforeThumb(point) : IsPointAfterThumb(point);
    if (bStillOutside)
        NotifyParent(m_nRepeatCode);
}

void CSageScrollBar::NotifyParent(UINT nCode) {
    CWnd* pParent = GetParent();
    if (pParent == NULL || !::IsWindow(pParent->GetSafeHwnd()))
        return;
    pParent->SendMessage(IsVertical() ? WM_VSCROLL : WM_HSCROLL, MAKEWPARAM(nCode, 0),
                         reinterpret_cast<LPARAM>(GetSafeHwnd()));
}
