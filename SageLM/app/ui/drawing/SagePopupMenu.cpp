#include "pch.h"
#include "app/ui/drawing/SagePopupMenu.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"
#include <windowsx.h>

BEGIN_MESSAGE_MAP(CSagePopupMenu, CWnd)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

CSagePopupMenu::CSagePopupMenu()
    : m_nHover(SAGE_POPUP_MENU_NO_ITEM) {
}

UINT CSagePopupMenu::Track(CWnd* pOwner, const CPoint& ptAnchorTopRight, const std::vector<SagePopupMenuItem>& arrItems) {
    m_arrItems = arrItems;
    m_nHover = SAGE_POPUP_MENU_NO_ITEM;
    int nHeight = CalcHeight();
    CRect rectWindow(ptAnchorTopRight.x - SAGE_POPUP_MENU_WIDTH, ptAnchorTopRight.y, ptAnchorTopRight.x, ptAnchorTopRight.y + nHeight);
    MONITORINFO info = { sizeof(MONITORINFO) };
    if (::GetMonitorInfo(::MonitorFromPoint(ptAnchorTopRight, MONITOR_DEFAULTTONEAREST), &info)) {
        if (rectWindow.bottom > info.rcWork.bottom)
            rectWindow.OffsetRect(0, info.rcWork.bottom - rectWindow.bottom);
        if (rectWindow.left < info.rcWork.left)
            rectWindow.OffsetRect(info.rcWork.left - rectWindow.left, 0);
    }
    LPCTSTR pszClass = AfxRegisterWndClass(CS_DROPSHADOW, ::LoadCursor(NULL, IDC_ARROW));
    if (!CreateEx(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, pszClass, NULL, WS_POPUP, rectWindow,
                  pOwner, 0))
        return 0;
    ShowWindow(SW_SHOWNOACTIVATE);
    UpdateWindow();
    UINT nCommand = RunLoop();
    DestroyWindow();
    return nCommand;
}

UINT CSagePopupMenu::RunLoop() {
    SetCapture();
    UINT nCommand = 0;
    BOOL bDone = FALSE;
    MSG msg;
    while (!bDone && ::IsWindow(GetSafeHwnd())) {
        if (!::GetMessage(&msg, NULL, 0, 0)) {
            ::PostQuitMessage(static_cast<int>(msg.wParam));
            break;
        }
        if (::GetCapture() != GetSafeHwnd())
            break;
        if (msg.message == WM_MOUSEMOVE && msg.hwnd == GetSafeHwnd()) {
            SetHover(HitTest(CPoint(GET_X_LPARAM(msg.lParam), GET_Y_LPARAM(msg.lParam))));
            continue;
        }
        if (msg.message == WM_LBUTTONDOWN || msg.message == WM_RBUTTONDOWN) {
            int nItem = (msg.hwnd == GetSafeHwnd()) ? HitTest(CPoint(GET_X_LPARAM(msg.lParam), GET_Y_LPARAM(msg.lParam)))
                                                    : SAGE_POPUP_MENU_NO_ITEM;
            if (nItem != SAGE_POPUP_MENU_NO_ITEM)
                nCommand = m_arrItems[nItem].nCommand;
            CRect rectClient;
            GetClientRect(&rectClient);
            CPoint ptClient(GET_X_LPARAM(msg.lParam), GET_Y_LPARAM(msg.lParam));
            if (nItem != SAGE_POPUP_MENU_NO_ITEM || msg.hwnd != GetSafeHwnd() || !rectClient.PtInRect(ptClient))
                bDone = TRUE;
            continue;
        }
        if (msg.message == WM_KEYDOWN) {
            if (msg.wParam == VK_ESCAPE) {
                bDone = TRUE;
            } else if (msg.wParam == VK_UP) {
                MoveHover(-1);
            } else if (msg.wParam == VK_DOWN) {
                MoveHover(1);
            } else if (msg.wParam == VK_RETURN && m_nHover != SAGE_POPUP_MENU_NO_ITEM) {
                nCommand = m_arrItems[m_nHover].nCommand;
                bDone = TRUE;
            }
            continue;
        }
        if (msg.message == WM_CANCELMODE || msg.message == WM_ACTIVATEAPP) {
            bDone = TRUE;
            continue;
        }
        ::TranslateMessage(&msg);
        ::DispatchMessage(&msg);
    }
    if (::GetCapture() == GetSafeHwnd())
        ::ReleaseCapture();
    return nCommand;
}

int CSagePopupMenu::GetItemHeight(const SagePopupMenuItem& item) const {
    if (item.nKind == SAGE_POPUP_MENU_HEADER)
        return SAGE_POPUP_MENU_HEADER_HEIGHT;
    if (item.nKind == SAGE_POPUP_MENU_SEPARATOR)
        return SAGE_POPUP_MENU_SEPARATOR_MARGIN * 2 + SAGE_BORDER_THICKNESS;
    return SAGE_POPUP_MENU_ITEM_HEIGHT;
}

int CSagePopupMenu::CalcHeight() const {
    int nHeight = SAGE_POPUP_MENU_PAD_Y * 2 + SAGE_BORDER_THICKNESS * 2;
    for (const SagePopupMenuItem& item : m_arrItems)
        nHeight += GetItemHeight(item);
    return nHeight;
}

int CSagePopupMenu::HitTest(const CPoint& ptClient) const {
    int nTop = SAGE_BORDER_THICKNESS + SAGE_POPUP_MENU_PAD_Y;
    for (int i = 0; i < static_cast<int>(m_arrItems.size()); ++i) {
        int nHeight = GetItemHeight(m_arrItems[i]);
        if (ptClient.y >= nTop && ptClient.y < nTop + nHeight)
            return (m_arrItems[i].nKind == SAGE_POPUP_MENU_ITEM) ? i : SAGE_POPUP_MENU_NO_ITEM;
        nTop += nHeight;
    }
    return SAGE_POPUP_MENU_NO_ITEM;
}

void CSagePopupMenu::SetHover(int nItem) {
    if (nItem == m_nHover)
        return;
    m_nHover = nItem;
    Invalidate(FALSE);
}

void CSagePopupMenu::MoveHover(int nStep) {
    int nCount = static_cast<int>(m_arrItems.size());
    int nItem = m_nHover;
    for (int i = 0; i < nCount; ++i) {
        nItem = (nItem == SAGE_POPUP_MENU_NO_ITEM) ? ((nStep > 0) ? 0 : nCount - 1) : (nItem + nStep + nCount) % nCount;
        if (m_arrItems[nItem].nKind == SAGE_POPUP_MENU_ITEM) {
            SetHover(nItem);
            return;
        }
    }
}

BOOL CSagePopupMenu::OnEraseBkgnd(CDC* pDC) {
    UNREFERENCED_PARAMETER(pDC);
    return TRUE;
}

void CSagePopupMenu::OnPaint() {
    CPaintDC dc(this);
    CRect rectClient;
    GetClientRect(&rectClient);
    dc.FillSolidRect(rectClient, SAGE_COLOR_PANEL);
    CBrush brushBorder(SAGE_COLOR_BUTTON_BORDER);
    dc.FrameRect(rectClient, &brushBorder);
    int nSaved = dc.SaveDC();
    dc.SetBkMode(TRANSPARENT);
    int nTop = SAGE_BORDER_THICKNESS + SAGE_POPUP_MENU_PAD_Y;
    for (int i = 0; i < static_cast<int>(m_arrItems.size()); ++i) {
        int nHeight = GetItemHeight(m_arrItems[i]);
        DrawMenuItem(dc, i, CRect(SAGE_BORDER_THICKNESS, nTop, rectClient.right - SAGE_BORDER_THICKNESS, nTop + nHeight));
        nTop += nHeight;
    }
    dc.RestoreDC(nSaved);
}

void CSagePopupMenu::DrawMenuItem(CDC& dc, int nItem, const CRect& rectItem) {
    const SagePopupMenuItem& item = m_arrItems[nItem];
    if (item.nKind == SAGE_POPUP_MENU_SEPARATOR) {
        dc.FillSolidRect(rectItem.left, rectItem.top + SAGE_POPUP_MENU_SEPARATOR_MARGIN, rectItem.Width(), SAGE_BORDER_THICKNESS,
                         SAGE_COLOR_LIST_GRID);
        return;
    }
    CRect rectInner(rectItem);
    rectInner.DeflateRect(SAGE_POPUP_MENU_PAD_X, 0);
    if (item.nKind == SAGE_POPUP_MENU_HEADER) {
        dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CAPTION));
        dc.SetTextColor(SAGE_COLOR_SECONDARY_TEXT);
        dc.DrawText(item.strText, rectInner, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        return;
    }
    if (nItem == m_nHover)
        dc.FillSolidRect(rectItem, SAGE_COLOR_LIST_HEADER);
    int nCenterY = rectItem.top + rectItem.Height() / 2;
    if (item.nIcon != SAGE_POPUP_ICON_NONE) {
        DrawIcon(dc, item.nIcon, CRect(rectInner.left, nCenterY - SAGE_POPUP_MENU_ICON_SIZE / 2,
                                      rectInner.left + SAGE_POPUP_MENU_ICON_SIZE, nCenterY + SAGE_POPUP_MENU_ICON_SIZE / 2));
        rectInner.left += SAGE_POPUP_MENU_ICON_SIZE + SAGE_POPUP_MENU_ICON_GAP;
    }
    if (!item.strValue.IsEmpty()) {
        dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CAPTION));
        dc.SetTextColor(SAGE_COLOR_SECONDARY_TEXT);
        int nValueWidth = dc.GetTextExtent(item.strValue).cx;
        CRect rectValue(rectInner.right - nValueWidth, rectInner.top, rectInner.right, rectInner.bottom);
        dc.DrawText(item.strValue, rectValue, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        rectInner.right = rectValue.left - SAGE_POPUP_MENU_ICON_GAP;
    }
    dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CONTENT));
    dc.SetTextColor(SAGE_COLOR_TEXT);
    dc.DrawText(item.strText, rectInner, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
}

void CSagePopupMenu::DrawIcon(CDC& dc, SagePopupMenuIcon nIcon, const CRect& rectIcon) {
    CPen pen(PS_SOLID, SAGE_ICON_STROKE, SAGE_COLOR_TEXT_MUTED);
    CPen* pOldPen = dc.SelectObject(&pen);
    CPoint ptCenter = rectIcon.CenterPoint();
    int nHalf = SAGE_POPUP_MENU_ICON_HALF;
    if (nIcon == SAGE_POPUP_ICON_ARROW) {
        dc.MoveTo(ptCenter.x - nHalf, ptCenter.y);
        dc.LineTo(ptCenter.x + nHalf, ptCenter.y);
        dc.MoveTo(ptCenter.x + nHalf - SAGE_POPUP_MENU_ARROW_HEAD, ptCenter.y - SAGE_POPUP_MENU_ARROW_HEAD);
        dc.LineTo(ptCenter.x + nHalf, ptCenter.y);
        dc.LineTo(ptCenter.x + nHalf - SAGE_POPUP_MENU_ARROW_HEAD, ptCenter.y + SAGE_POPUP_MENU_ARROW_HEAD);
    } else if (nIcon == SAGE_POPUP_ICON_ADD) {
        dc.MoveTo(ptCenter.x, ptCenter.y - nHalf);
        dc.LineTo(ptCenter.x, ptCenter.y + nHalf);
        dc.MoveTo(ptCenter.x - nHalf, ptCenter.y);
        dc.LineTo(ptCenter.x + nHalf, ptCenter.y);
    } else if (nIcon == SAGE_POPUP_ICON_SPLIT) {
        int nFork = ptCenter.y - SAGE_POPUP_MENU_ARROW_HEAD / 2;
        dc.MoveTo(ptCenter.x, ptCenter.y - nHalf);
        dc.LineTo(ptCenter.x, nFork);
        dc.LineTo(ptCenter.x - SAGE_POPUP_MENU_ARROW_HEAD, nFork + SAGE_POPUP_MENU_ARROW_HEAD);
        dc.LineTo(ptCenter.x - SAGE_POPUP_MENU_ARROW_HEAD, ptCenter.y + nHalf);
        dc.MoveTo(ptCenter.x, nFork);
        dc.LineTo(ptCenter.x + SAGE_POPUP_MENU_ARROW_HEAD, nFork + SAGE_POPUP_MENU_ARROW_HEAD);
        dc.LineTo(ptCenter.x + SAGE_POPUP_MENU_ARROW_HEAD, ptCenter.y + nHalf);
    }
    dc.SelectObject(pOldPen);
}
