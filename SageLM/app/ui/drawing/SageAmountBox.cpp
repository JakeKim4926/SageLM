#include "pch.h"
#include "app/ui/drawing/SageAmountBox.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"

BEGIN_MESSAGE_MAP(CSageAmountBox, CStatic)
END_MESSAGE_MAP()

void CSageAmountBox::SetContent(const SageAmountBoxContent& content) {
    m_content = content;
    if (::IsWindow(GetSafeHwnd()))
        Invalidate();
}

int CSageAmountBox::DrawLabeledValue(CDC& dc, const CString& strLabel, const CString& strValue, int nX,
                                     const CRect& rectRow, UINT nAlign) {
    dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CAPTION));
    int nLabelWidth = dc.GetTextExtent(strLabel).cx + SAGE_AMOUNT_BOX_LABEL_GAP;
    dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CAPTION_BOLD));
    int nValueWidth = dc.GetTextExtent(strValue).cx;
    int nLeft = (nAlign == DT_RIGHT) ? nX - nLabelWidth - nValueWidth : nX;
    dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CAPTION));
    dc.SetTextColor(SAGE_COLOR_SECONDARY_TEXT);
    CRect rectLabel(nLeft, rectRow.top, nLeft + nLabelWidth, rectRow.bottom);
    dc.DrawText(strLabel, rectLabel, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    dc.SelectObject(SageUiResources::GetFont(SAGE_FONT_CAPTION_BOLD));
    dc.SetTextColor(SAGE_COLOR_TEXT);
    CRect rectValue(nLeft + nLabelWidth, rectRow.top, nLeft + nLabelWidth + nValueWidth, rectRow.bottom);
    dc.DrawText(strValue, rectValue, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    return nLabelWidth + nValueWidth;
}

void CSageAmountBox::DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct) {
    CDC* pDC = CDC::FromHandle(lpDrawItemStruct->hDC);
    CRect rectClient(lpDrawItemStruct->rcItem);
    pDC->FillSolidRect(rectClient, SAGE_COLOR_ACCENT_SURFACE);
    CRect rectInner(rectClient);
    rectInner.DeflateRect(SAGE_AMOUNT_BOX_PAD_X, SAGE_AMOUNT_BOX_PAD_Y);

    int nSaved = pDC->SaveDC();
    pDC->SetBkMode(TRANSPARENT);
    CRect rectFirstRow(rectInner.left, rectInner.top, rectInner.right, rectInner.top + SAGE_AMOUNT_BOX_DETAIL_HEIGHT);
    DrawLabeledValue(*pDC, m_content.strFirstLabel, m_content.strFirstValue, rectFirstRow.left, rectFirstRow, DT_LEFT);
    DrawLabeledValue(*pDC, m_content.strSecondLabel, m_content.strSecondValue, rectFirstRow.right, rectFirstRow, DT_RIGHT);

    CRect rectTotalRow(rectInner.left, rectFirstRow.bottom + SAGE_AMOUNT_BOX_ROW_GAP, rectInner.right, rectInner.bottom);
    pDC->SelectObject(SageUiResources::GetFont(SAGE_FONT_LIST_BOLD));
    pDC->SetTextColor(SAGE_COLOR_TEXT_MUTED);
    pDC->DrawText(m_content.strTotalLabel, rectTotalRow, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    CString strUnit = L" " + m_content.strUnit;
    pDC->SelectObject(SageUiResources::GetFont(SAGE_FONT_CAPTION));
    int nUnitWidth = pDC->GetTextExtent(strUnit).cx;
    pDC->SetTextColor(SAGE_COLOR_SECONDARY_TEXT);
    CRect rectUnit(rectTotalRow.right - nUnitWidth, rectTotalRow.top, rectTotalRow.right, rectTotalRow.bottom);
    pDC->DrawText(strUnit, rectUnit, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    pDC->SelectObject(SageUiResources::GetFont(SAGE_FONT_SUMMARY));
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    CRect rectTotal(rectTotalRow.left, rectTotalRow.top, rectUnit.left, rectTotalRow.bottom);
    pDC->DrawText(m_content.strTotalValue, rectTotal, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    pDC->RestoreDC(nSaved);
}
