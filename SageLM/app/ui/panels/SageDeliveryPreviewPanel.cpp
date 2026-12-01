#include "pch.h"
#include "app/ui/panels/SageDeliveryPreviewPanel.h"
#include "app/ui/panels/SageDeliveryBlockPanel.h"
#include "SageDefine.h"

BEGIN_MESSAGE_MAP(SageDeliveryPreviewPanel, CWnd)
    ON_WM_ERASEBKGND()
    ON_WM_VSCROLL()
    ON_WM_MOUSEWHEEL()
    ON_WM_DESTROY()
END_MESSAGE_MAP()

SageDeliveryPreviewPanel::SageDeliveryPreviewPanel()
    : m_nScrollPos(0) {
}

SageDeliveryPreviewPanel::~SageDeliveryPreviewPanel() {
    DestroyBlocks();
}

BOOL SageDeliveryPreviewPanel::Create(CWnd* pParent, UINT nId) {
    CRect rectEmpty(0, 0, 0, 0);
    if (!CWnd::CreateEx(0, AfxRegisterWndClass(0), NULL, WS_CHILD | WS_CLIPCHILDREN, rectEmpty, pParent, nId))
        return FALSE;
    return m_wndScroll.Create(this, SAGE_SCROLLBAR_VERTICAL);
}

void SageDeliveryPreviewPanel::OnDestroy() {
    DestroyBlocks();
    CWnd::OnDestroy();
}

void SageDeliveryPreviewPanel::DestroyBlocks() {
    for (SageDeliveryBlockPanel* pBlockPanel : m_arrBlockPanels) {
        if (::IsWindow(pBlockPanel->GetSafeHwnd()))
            pBlockPanel->DestroyWindow();
        delete pBlockPanel;
    }
    m_arrBlockPanels.clear();
}

void SageDeliveryPreviewPanel::Clear() {
    DestroyBlocks();
    m_nScrollPos = 0;
    if (::IsWindow(GetSafeHwnd()))
        LayoutBlocks();
}

void SageDeliveryPreviewPanel::ShowFile(SageDeliveryFileDto* pFile, const CString& strDefaultDate) {
    DestroyBlocks();
    m_nScrollPos = 0;
    for (size_t i = 0; i < pFile->m_arrBlocks.size(); ++i) {
        SageDeliveryBlockPanel* pBlockPanel = new SageDeliveryBlockPanel(pFile->m_strCompany, &pFile->m_arrBlocks[i], strDefaultDate);
        if (!pBlockPanel->Create(this, ID_SAGE_DELIVERY_BLOCK_FIRST + static_cast<UINT>(i))) {
            delete pBlockPanel;
            continue;
        }
        m_arrBlockPanels.push_back(pBlockPanel);
    }
    LayoutBlocks();
}

void SageDeliveryPreviewPanel::Layout(const CRect& rectPanel) {
    MoveWindow(rectPanel);
    LayoutBlocks();
}

int SageDeliveryPreviewPanel::GetBlockWidth() const {
    CRect rectClient;
    GetClientRect(&rectClient);
    int nWidth = rectClient.Width() - SAGE_SCROLLBAR_THICKNESS - SAGE_SCROLLBAR_INSET * 2;
    return (nWidth > 0) ? nWidth : 0;
}

int SageDeliveryPreviewPanel::CalcContentHeight() const {
    int nHeight = 0;
    for (size_t i = 0; i < m_arrBlockPanels.size(); ++i) {
        if (i > 0)
            nHeight += SAGE_DELIVERY_BLOCK_GAP;
        nHeight += m_arrBlockPanels[i]->CalcHeight();
    }
    return nHeight;
}

void SageDeliveryPreviewPanel::LayoutBlocks() {
    CRect rectClient;
    GetClientRect(&rectClient);
    int nContentHeight = CalcContentHeight();
    int nMaxPos = nContentHeight - rectClient.Height();
    if (m_nScrollPos > nMaxPos)
        m_nScrollPos = (nMaxPos > 0) ? nMaxPos : 0;

    if (::IsWindow(m_wndScroll.GetSafeHwnd())) {
        m_wndScroll.MoveWindow(rectClient.right - SAGE_SCROLLBAR_THICKNESS, 0, SAGE_SCROLLBAR_THICKNESS, rectClient.Height());
        m_wndScroll.SetScrollRange(0, (nContentHeight > 0) ? nContentHeight - 1 : 0,
                                   (rectClient.Height() > 0) ? rectClient.Height() : 0, m_nScrollPos);
    }

    int nTop = -m_nScrollPos;
    for (SageDeliveryBlockPanel* pBlockPanel : m_arrBlockPanels) {
        int nHeight = pBlockPanel->CalcHeight();
        pBlockPanel->Layout(CRect(0, nTop, GetBlockWidth(), nTop + nHeight));
        nTop += nHeight + SAGE_DELIVERY_BLOCK_GAP;
    }
    Invalidate();
}

void SageDeliveryPreviewPanel::ScrollTo(int nPosition) {
    CRect rectClient;
    GetClientRect(&rectClient);
    int nMaxPos = CalcContentHeight() - rectClient.Height();
    if (nPosition > nMaxPos)
        nPosition = nMaxPos;
    if (nPosition < 0)
        nPosition = 0;
    if (nPosition == m_nScrollPos)
        return;
    m_nScrollPos = nPosition;
    LayoutBlocks();
}

void SageDeliveryPreviewPanel::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar) {
    UNREFERENCED_PARAMETER(nPos);
    if (pScrollBar == NULL || pScrollBar->GetSafeHwnd() != m_wndScroll.GetSafeHwnd())
        return;
    CRect rectClient;
    GetClientRect(&rectClient);
    switch (nSBCode) {
    case SB_LINEUP:        ScrollTo(m_nScrollPos - SAGE_LIST_ROW_HEIGHT); break;
    case SB_LINEDOWN:      ScrollTo(m_nScrollPos + SAGE_LIST_ROW_HEIGHT); break;
    case SB_PAGEUP:        ScrollTo(m_nScrollPos - rectClient.Height()); break;
    case SB_PAGEDOWN:      ScrollTo(m_nScrollPos + rectClient.Height()); break;
    case SB_TOP:           ScrollTo(0); break;
    case SB_BOTTOM:        ScrollTo(CalcContentHeight()); break;
    case SB_THUMBTRACK:
    case SB_THUMBPOSITION: ScrollTo(m_wndScroll.GetTrackPos()); break;
    default:
        break;
    }
}

BOOL SageDeliveryPreviewPanel::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt) {
    UNREFERENCED_PARAMETER(nFlags);
    UNREFERENCED_PARAMETER(pt);
    UINT nLines = SAGE_GRID_DEFAULT_WHEEL_LINES;
    ::SystemParametersInfo(SPI_GETWHEELSCROLLLINES, 0, &nLines, 0);
    ScrollTo(m_nScrollPos - (zDelta / WHEEL_DELTA) * static_cast<int>(nLines) * SAGE_LIST_ROW_HEIGHT);
    return TRUE;
}

BOOL SageDeliveryPreviewPanel::OnEraseBkgnd(CDC* pDC) {
    CRect rectClient;
    GetClientRect(&rectClient);
    pDC->FillSolidRect(rectClient, SAGE_COLOR_PANEL);
    return TRUE;
}
