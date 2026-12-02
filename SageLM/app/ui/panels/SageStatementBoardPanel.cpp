#include "pch.h"
#include "app/ui/panels/SageStatementBoardPanel.h"
#include "app/ui/panels/SageStatementSheetCardPanel.h"
#include "app/ui/statement/SageStatementViewDefine.h"

BEGIN_MESSAGE_MAP(SageStatementBoardPanel, CWnd)
    ON_WM_ERASEBKGND()
    ON_WM_VSCROLL()
    ON_WM_MOUSEWHEEL()
    ON_WM_DESTROY()
END_MESSAGE_MAP()

SageStatementBoardPanel::SageStatementBoardPanel()
    : m_hNotifyWnd(NULL)
    , m_nScrollPos(0)
    , m_bEditable(TRUE) {
}

SageStatementBoardPanel::~SageStatementBoardPanel() {
    DestroyCards();
}

BOOL SageStatementBoardPanel::Create(CWnd* pParent, UINT nId, HWND hNotifyWnd) {
    m_hNotifyWnd = hNotifyWnd;
    CRect rectEmpty(0, 0, 0, 0);
    if (!CWnd::CreateEx(0, AfxRegisterWndClass(0), NULL, WS_CHILD | WS_CLIPCHILDREN, rectEmpty, pParent, nId))
        return FALSE;
    return m_wndScroll.Create(this, SAGE_SCROLLBAR_VERTICAL);
}

void SageStatementBoardPanel::OnDestroy() {
    DestroyCards();
    CWnd::OnDestroy();
}

void SageStatementBoardPanel::DestroyCards() {
    for (SageStatementSheetCardPanel* pCard : m_arrCards) {
        if (::IsWindow(pCard->GetSafeHwnd()))
            pCard->DestroyWindow();
        delete pCard;
    }
    m_arrCards.clear();
}

void SageStatementBoardPanel::Clear() {
    DestroyCards();
    m_nScrollPos = 0;
    if (::IsWindow(GetSafeHwnd()))
        LayoutCards();
}

void SageStatementBoardPanel::ShowBoard(const SageStatementBoard& board, const SageStatementBoardCheckDto& check) {
    const std::vector<SageStatementBoardSheetDto>& arrSheets = board.GetSheets();
    if (m_arrCards.size() != arrSheets.size()) {
        DestroyCards();
        for (size_t i = 0; i < arrSheets.size(); ++i) {
            SageStatementSheetCardPanel* pCard = new SageStatementSheetCardPanel(static_cast<int>(i), m_hNotifyWnd);
            if (!pCard->Create(this, ID_SAGE_STATEMENT_CARD_FIRST + static_cast<UINT>(i))) {
                delete pCard;
                continue;
            }
            m_arrCards.push_back(pCard);
        }
    }
    for (size_t i = 0; i < m_arrCards.size() && i < arrSheets.size() && i < check.m_arrSheets.size(); ++i) {
        std::vector<int> arrTargetQuantities;
        for (const SageStatementItemDto& line : arrSheets[i].m_arrLines)
            arrTargetQuantities.push_back(board.GetTargetQuantity(line.m_nOrderItemId));
        m_arrCards[i]->ShowSheet(arrSheets[i], check.m_arrSheets[i], arrTargetQuantities);
        m_arrCards[i]->SetEditable(m_bEditable);
    }
    LayoutCards();
}

void SageStatementBoardPanel::SetEditable(BOOL bEditable) {
    m_bEditable = bEditable;
    for (SageStatementSheetCardPanel* pCard : m_arrCards)
        pCard->SetEditable(bEditable);
}

void SageStatementBoardPanel::Layout(const CRect& rectPanel) {
    MoveWindow(rectPanel);
    LayoutCards();
}

int SageStatementBoardPanel::GetCardWidth() const {
    CRect rectClient;
    GetClientRect(&rectClient);
    int nContentWidth = rectClient.Width() - SAGE_SCROLLBAR_THICKNESS - SAGE_CARD_PADDING * 2;
    int nWidth = (nContentWidth - SAGE_STATEMENT_CARD_GAP * (SAGE_STATEMENT_CARD_COLUMNS - 1)) / SAGE_STATEMENT_CARD_COLUMNS;
    return (nWidth > 0) ? nWidth : 0;
}

int SageStatementBoardPanel::CalcContentHeight() const {
    int nHeight = 0;
    for (size_t i = 0; i < m_arrCards.size(); i += SAGE_STATEMENT_CARD_COLUMNS) {
        int nRowHeight = 0;
        for (size_t j = i; j < i + SAGE_STATEMENT_CARD_COLUMNS && j < m_arrCards.size(); ++j) {
            int nCardHeight = m_arrCards[j]->CalcHeight();
            if (nCardHeight > nRowHeight)
                nRowHeight = nCardHeight;
        }
        nHeight += nRowHeight + SAGE_STATEMENT_CARD_GAP;
    }
    return nHeight;
}

void SageStatementBoardPanel::LayoutCards() {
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

    int nCardWidth = GetCardWidth();
    int nTop = -m_nScrollPos;
    for (size_t i = 0; i < m_arrCards.size(); i += SAGE_STATEMENT_CARD_COLUMNS) {
        int nRowHeight = 0;
        for (size_t j = i; j < i + SAGE_STATEMENT_CARD_COLUMNS && j < m_arrCards.size(); ++j) {
            int nColumn = static_cast<int>(j - i);
            int nLeft = SAGE_CARD_PADDING + nColumn * (nCardWidth + SAGE_STATEMENT_CARD_GAP);
            int nCardHeight = m_arrCards[j]->CalcHeight();
            m_arrCards[j]->Layout(CRect(nLeft, nTop, nLeft + nCardWidth, nTop + nCardHeight));
            if (nCardHeight > nRowHeight)
                nRowHeight = nCardHeight;
        }
        nTop += nRowHeight + SAGE_STATEMENT_CARD_GAP;
    }
    Invalidate();
}

void SageStatementBoardPanel::ScrollTo(int nPosition) {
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
    LayoutCards();
}

void SageStatementBoardPanel::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar) {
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

BOOL SageStatementBoardPanel::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt) {
    UNREFERENCED_PARAMETER(nFlags);
    UNREFERENCED_PARAMETER(pt);
    UINT nLines = SAGE_GRID_DEFAULT_WHEEL_LINES;
    ::SystemParametersInfo(SPI_GETWHEELSCROLLLINES, 0, &nLines, 0);
    ScrollTo(m_nScrollPos - (zDelta / WHEEL_DELTA) * static_cast<int>(nLines) * SAGE_LIST_ROW_HEIGHT);
    return TRUE;
}

BOOL SageStatementBoardPanel::OnEraseBkgnd(CDC* pDC) {
    CRect rectClient;
    GetClientRect(&rectClient);
    pDC->FillSolidRect(rectClient, SAGE_COLOR_PANEL);
    return TRUE;
}
