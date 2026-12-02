#include "pch.h"
#include "app/ui/drawing/SageRuleCheckBar.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"

BEGIN_MESSAGE_MAP(CSageRuleCheckBar, CStatic)
END_MESSAGE_MAP()

void CSageRuleCheckBar::SetItems(const std::vector<SageRuleCheckItem>& arrItems) {
    m_arrItems = arrItems;
    if (::IsWindow(GetSafeHwnd()))
        Invalidate();
}

void CSageRuleCheckBar::DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct) {
    CDC* pDC = CDC::FromHandle(lpDrawItemStruct->hDC);
    CRect rectClient(lpDrawItemStruct->rcItem);
    pDC->FillSolidRect(rectClient, SAGE_COLOR_PANEL);
    if (m_arrItems.empty())
        return;

    int nTotalWeight = 0;
    for (const SageRuleCheckItem& item : m_arrItems)
        nTotalWeight += item.nWeight;
    int nGaps = static_cast<int>(m_arrItems.size()) - 1;
    int nAvailable = rectClient.Width() - nGaps * SAGE_RULE_BAR_CELL_GAP;
    int nLeft = rectClient.left;
    int nUsedWeight = 0;
    for (size_t i = 0; i < m_arrItems.size(); ++i) {
        nUsedWeight += m_arrItems[i].nWeight;
        int nRight = rectClient.left + nAvailable * nUsedWeight / nTotalWeight + static_cast<int>(i) * SAGE_RULE_BAR_CELL_GAP;
        DrawCheckCell(*pDC, m_arrItems[i], CRect(nLeft, rectClient.top, nRight, rectClient.bottom));
        nLeft = nRight + SAGE_RULE_BAR_CELL_GAP;
    }
}

void CSageRuleCheckBar::DrawCheckCell(CDC& dc, const SageRuleCheckItem& item, const CRect& rectCell) {
    COLORREF clrBorder = (item.nState == SAGE_RULE_CHECK_FAIL) ? SAGE_COLOR_DANGER_BORDER : SAGE_COLOR_LIST_GRID;
    dc.FillSolidRect(rectCell, SAGE_COLOR_PANEL);
    CBrush brushBorder(clrBorder);
    dc.FrameRect(rectCell, &brushBorder);

    int nCenterY = rectCell.top + rectCell.Height() / 2;
    CRect rectIcon(rectCell.left + SAGE_RULE_BAR_PAD_LEFT, nCenterY - SAGE_RULE_BAR_ICON_SIZE / 2,
                   rectCell.left + SAGE_RULE_BAR_PAD_LEFT + SAGE_RULE_BAR_ICON_SIZE, nCenterY + SAGE_RULE_BAR_ICON_SIZE / 2);
    DrawStateIcon(dc, item.nState, rectIcon);

    COLORREF clrBadgeBack = SAGE_COLOR_LIST_HEADER;
    COLORREF clrBadgeBorder = SAGE_COLOR_LIST_HEADER_BORDER;
    COLORREF clrBadgeText = SAGE_COLOR_TEXT_MUTED;
    if (item.nState == SAGE_RULE_CHECK_PASS) {
        clrBadgeBack = SAGE_COLOR_BADGE_BG_SUCCESS;
        clrBadgeBorder = SAGE_COLOR_STATUS_CARD_BORDER_SUCCESS;
        clrBadgeText = SAGE_COLOR_STATUS_CARD_TEXT_SUCCESS;
    } else if (item.nState == SAGE_RULE_CHECK_FAIL) {
        clrBadgeBack = SAGE_COLOR_STATUS_BG_ERROR;
        clrBadgeBorder = SAGE_COLOR_DANGER_BORDER;
        clrBadgeText = SAGE_COLOR_INLINE_ERROR_TEXT;
    }

    int nSaved = dc.SaveDC();
    dc.SetBkMode(TRANSPARENT);
    dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CAPTION_BOLD));
    int nBadgeWidth = dc.GetTextExtent(item.strStatus).cx + SAGE_BADGE_PAD_X * 2;
    CRect rectBadge(rectCell.right - SAGE_RULE_BAR_PAD_RIGHT - nBadgeWidth, nCenterY - SAGE_BADGE_HEIGHT / 2,
                    rectCell.right - SAGE_RULE_BAR_PAD_RIGHT, nCenterY + SAGE_BADGE_HEIGHT / 2);
    CBrush brushBadge(clrBadgeBack);
    CPen penBadge(PS_SOLID, SAGE_BORDER_THICKNESS, clrBadgeBorder);
    dc.SelectObject(&brushBadge);
    dc.SelectObject(&penBadge);
    dc.RoundRect(rectBadge, CPoint(SAGE_BADGE_RADIUS * 2, SAGE_BADGE_RADIUS * 2));
    dc.SetTextColor(clrBadgeText);
    dc.DrawText(item.strStatus, rectBadge, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    CRect rectLabel(rectIcon.right + SAGE_RULE_BAR_ICON_GAP, rectCell.top, rectBadge.left - SAGE_RULE_BAR_ICON_GAP, rectCell.bottom);
    dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_LIST));
    dc.SetTextColor((item.nState == SAGE_RULE_CHECK_OFF) ? SAGE_COLOR_TEXT_PLACEHOLDER : SAGE_COLOR_TEXT);
    dc.DrawText(item.strLabel, rectLabel, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    dc.RestoreDC(nSaved);
}

void CSageRuleCheckBar::DrawStateIcon(CDC& dc, SageRuleCheckState nState, const CRect& rectIcon) {
    COLORREF clrIcon = SAGE_COLOR_ERROR;
    if (nState == SAGE_RULE_CHECK_INFO)
        clrIcon = SAGE_COLOR_SECONDARY_TEXT;
    else if (nState == SAGE_RULE_CHECK_OFF)
        clrIcon = SAGE_COLOR_TEXT_PLACEHOLDER;
    int nSaved = dc.SaveDC();
    CPen pen(PS_SOLID, SAGE_RULE_BAR_ICON_STROKE, clrIcon);
    dc.SelectObject(&pen);
    dc.SelectStockObject(NULL_BRUSH);
    CRect rectCircle(rectIcon);
    rectCircle.DeflateRect(SAGE_RULE_BAR_ICON_INSET, SAGE_RULE_BAR_ICON_INSET);
    dc.Ellipse(rectCircle);
    int nCenterX = rectIcon.left + rectIcon.Width() / 2;
    if (nState == SAGE_RULE_CHECK_INFO) {
        dc.MoveTo(nCenterX, rectIcon.top + SAGE_RULE_BAR_INFO_LINE_TOP);
        dc.LineTo(nCenterX, rectIcon.top + SAGE_RULE_BAR_INFO_LINE_BOTTOM);
        dc.MoveTo(nCenterX, rectIcon.top + SAGE_RULE_BAR_INFO_DOT_Y);
        dc.LineTo(nCenterX, rectIcon.top + SAGE_RULE_BAR_INFO_DOT_Y + SAGE_BORDER_THICKNESS);
    } else {
        dc.MoveTo(rectIcon.left + SAGE_RULE_BAR_SLASH_LOW, rectIcon.top + SAGE_RULE_BAR_SLASH_HIGH);
        dc.LineTo(rectIcon.left + SAGE_RULE_BAR_SLASH_HIGH, rectIcon.top + SAGE_RULE_BAR_SLASH_LOW);
    }
    dc.RestoreDC(nSaved);
}
