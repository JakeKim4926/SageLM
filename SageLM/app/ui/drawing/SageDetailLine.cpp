#include "pch.h"
#include "app/ui/drawing/SageDetailLine.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"

void CSageDetailLine::SetContent(const CString& strKey, const std::vector<SageDetailLineItem>& arrItems) {
    m_strKey = strKey;
    m_arrItems = arrItems;
    if (::IsWindow(GetSafeHwnd()))
        Invalidate(FALSE);
}

void CSageDetailLine::ClearContent() {
    m_strKey.Empty();
    m_arrItems.clear();
    if (::IsWindow(GetSafeHwnd()))
        Invalidate(FALSE);
}

void CSageDetailLine::SetPlaceholder(const CString& strPlaceholder) {
    m_strPlaceholder = strPlaceholder;
    if (::IsWindow(GetSafeHwnd()))
        Invalidate(FALSE);
}

int CSageDetailLine::MeasureText(CDC* pDC, const CString& strText, int nFontRole) const {
    CFont* pOldFont = pDC->SelectObject(SageUiResources::GetFont(static_cast<SageFontRole>(nFontRole)));
    int nWidth = pDC->GetTextExtent(strText).cx;
    pDC->SelectObject(pOldFont);
    return nWidth;
}

int CSageDetailLine::DrawSegment(CDC* pDC, int nLeft, int nRight, const CRect& rectClient, const CString& strText,
                                 int nFontRole, COLORREF clrText) {
    if (nLeft >= nRight)
        return nLeft;
    CFont* pOldFont = pDC->SelectObject(SageUiResources::GetFont(static_cast<SageFontRole>(nFontRole)));
    pDC->SetTextColor(clrText);
    CRect rectText(nLeft, rectClient.top, nRight, rectClient.bottom);
    pDC->DrawText(strText, rectText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    int nWidth = pDC->GetTextExtent(strText).cx;
    pDC->SelectObject(pOldFont);
    int nEnd = nLeft + nWidth;
    return (nEnd > nRight) ? nRight : nEnd;
}

void CSageDetailLine::DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct) {
    CDC* pDC = CDC::FromHandle(lpDrawItemStruct->hDC);
    CRect rectClient(lpDrawItemStruct->rcItem);
    pDC->FillSolidRect(rectClient, SAGE_COLOR_PANEL);
    pDC->FillSolidRect(rectClient.left, rectClient.top, rectClient.Width(), SAGE_LIST_GRID_THICKNESS, SAGE_COLOR_LIST_GRID);
    int nOldBkMode = pDC->SetBkMode(TRANSPARENT);
    CRect rectText(rectClient);
    rectText.top += SAGE_LIST_GRID_THICKNESS;
    int nRight = rectClient.right - SAGE_DETAIL_LINE_PAD_X;
    if (m_strKey.IsEmpty()) {
        DrawSegment(pDC, rectClient.left + SAGE_DETAIL_LINE_PAD_X, nRight, rectText, m_strPlaceholder,
            SAGE_FONT_CAPTION, SAGE_COLOR_TEXT_PLACEHOLDER);
        pDC->SetBkMode(nOldBkMode);
        return;
    }
    int nFixedWidth = 0;
    for (size_t i = 0; i < m_arrItems.size(); ++i) {
        nFixedWidth += MeasureText(pDC, m_arrItems[i].strLabel, SAGE_FONT_CAPTION) + SAGE_DETAIL_LINE_GAP * 2;
        if (!m_arrItems[i].bStretch)
            nFixedWidth += MeasureText(pDC, m_arrItems[i].strValue.IsEmpty() ? CString(SAGE_UI_AMOUNT_EMPTY_MARK) : m_arrItems[i].strValue, SAGE_FONT_LIST);
    }

    int nX = rectClient.left + SAGE_DETAIL_LINE_PAD_X;
    int nKeyWidth = MeasureText(pDC, m_strKey, SAGE_FONT_CAPTION_BOLD);
    int nStretchWidth = nRight - nX - nKeyWidth - nFixedWidth;
    nX = DrawSegment(pDC, nX, nRight, rectText, m_strKey, SAGE_FONT_CAPTION_BOLD, SAGE_COLOR_TEXT_MUTED);

    for (size_t i = 0; i < m_arrItems.size(); ++i) {
        const SageDetailLineItem& item = m_arrItems[i];
        nX = DrawSegment(pDC, nX + SAGE_DETAIL_LINE_GAP, nRight, rectText, item.strLabel, SAGE_FONT_CAPTION, SAGE_COLOR_TEXT_MUTED);
        BOOL bEmpty = item.strValue.IsEmpty();
        CString strValue = bEmpty ? CString(SAGE_UI_AMOUNT_EMPTY_MARK) : item.strValue;
        int nValueRight = nRight;
        if (item.bStretch && nStretchWidth > 0)
            nValueRight = nX + SAGE_DETAIL_LINE_GAP + nStretchWidth;
        nX = DrawSegment(pDC, nX + SAGE_DETAIL_LINE_GAP, nValueRight, rectText, strValue, SAGE_FONT_LIST,
            bEmpty ? SAGE_COLOR_TEXT_PLACEHOLDER : SAGE_COLOR_TEXT);
        if (item.bStretch && nStretchWidth > 0)
            nX = nValueRight;
    }
    pDC->SetBkMode(nOldBkMode);
}
