#include "pch.h"
#include "app/ui/panels/SagePriceDetailPanel.h"
#include "app/core/ledger/SageLedgerFormatter.h"
#include "app/ui/drawing/SageUiResources.h"
#include "SageDefine.h"

namespace {

const LPCWSTR g_arrFieldLabels[SAGE_PRICE_FIELD_COUNT] = {
    SAGE_UI_PRICE_FIELD_NAME, SAGE_UI_PRICE_FIELD_SALE, SAGE_UI_PRICE_FIELD_COST,
    SAGE_UI_PRICE_FIELD_STOCK, SAGE_UI_PRICE_FIELD_LEAD_TIME, SAGE_UI_PRICE_FIELD_EXPECTED_DATE
};

int GetStockPillIndex(SagePriceStock nStock) {
    if (nStock == SAGE_PRICE_STOCK_YES)
        return SAGE_PRICE_DETAIL_PILL_YES;
    if (nStock == SAGE_PRICE_STOCK_NO)
        return SAGE_PRICE_DETAIL_PILL_NO;
    return SAGE_PRICE_DETAIL_PILL_UNKNOWN;
}

}

BEGIN_MESSAGE_MAP(SagePriceDetailPanel, CWnd)
    ON_WM_CREATE()
    ON_WM_ERASEBKGND()
    ON_WM_CTLCOLOR()
END_MESSAGE_MAP()

SagePriceDetailPanel::SagePriceDetailPanel() {
}

BOOL SagePriceDetailPanel::Create(CWnd* pParent, UINT nId) {
    CRect rectEmpty(0, 0, 0, 0);
    return CWnd::CreateEx(0, AfxRegisterWndClass(0), NULL, WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, rectEmpty, pParent, nId);
}

int SagePriceDetailPanel::OnCreate(LPCREATESTRUCT lpCreateStruct) {
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;
    CreateFieldControls();
    ShowNothing();
    return 0;
}

void SagePriceDetailPanel::CreateFieldControls() {
    CRect r(0, 0, 0, 0);
    CFont* pFont = SageUiResources::GetFont(SAGE_FONT_CONTENT);
    m_wndTitle.Create(SAGE_UI_PRICE_DETAIL_TITLE, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndTitle.SetFontRole(SAGE_FONT_HEADER);
    m_wndCaption.Create(L"", WS_CHILD | WS_VISIBLE | SS_RIGHT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
    m_wndCaption.SetFontRole(SAGE_FONT_CAPTION);
    m_wndCaption.SetTextColorRole(SAGE_TEXT_SECONDARY);
    for (int i = 0; i < SAGE_PRICE_FIELD_COUNT; ++i) {
        m_wndLabels[i].Create(g_arrFieldLabels[i], WS_CHILD | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
        m_wndLabels[i].SetFontRole(SAGE_FONT_CONTENT);
        m_wndLabels[i].SetTextColorRole(SAGE_TEXT_MUTED);
    }
    for (CSageLabel* pUnit : { &m_wndSaleUnit, &m_wndCostUnit }) {
        pUnit->Create(SAGE_UI_PRICE_UNIT_WON, WS_CHILD | SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX, r, this);
        pUnit->SetFontRole(SAGE_FONT_CONTENT);
        pUnit->SetTextColorRole(SAGE_TEXT_SECONDARY);
    }
    for (CSageLabel* pLabel : { &m_wndTitle, &m_wndCaption, &m_wndSaleUnit, &m_wndCostUnit })
        pLabel->SetBackgroundRole(SAGE_BG_PANEL);
    for (int i = 0; i < SAGE_PRICE_FIELD_COUNT; ++i)
        m_wndLabels[i].SetBackgroundRole(SAGE_BG_PANEL);

    m_wndName.Create(WS_CHILD | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY, r, this, ID_SAGE_PRICE_DETAIL_NAME);
    m_wndSale.Create(WS_CHILD | ES_AUTOHSCROLL | ES_RIGHT | ES_READONLY, r, this, ID_SAGE_PRICE_DETAIL_SALE);
    m_wndCost.Create(WS_CHILD | ES_AUTOHSCROLL | ES_RIGHT | ES_READONLY, r, this, ID_SAGE_PRICE_DETAIL_COST);
    m_wndLeadTime.Create(WS_CHILD | ES_AUTOHSCROLL | ES_READONLY, r, this, ID_SAGE_PRICE_DETAIL_LEAD_TIME);
    m_wndExpectedDate.Create(WS_CHILD | ES_AUTOHSCROLL | ES_READONLY, r, this, ID_SAGE_PRICE_DETAIL_EXPECTED_DATE);
    for (CSageEdit* pEdit : { &m_wndName, &m_wndSale, &m_wndCost, &m_wndLeadTime, &m_wndExpectedDate }) {
        pEdit->SetFont(pFont);
        pEdit->ApplyTextInset();
    }
    m_wndStockPills.Create(L"", WS_CHILD | SS_OWNERDRAW | SS_NOTIFY, r, this, ID_SAGE_PRICE_DETAIL_STOCK);
    m_wndStockPills.SetFont(pFont);
    std::vector<CString> arrStock;
    arrStock.push_back(SAGE_UI_PRICE_STOCK_YES);
    arrStock.push_back(SAGE_UI_PRICE_STOCK_NO);
    arrStock.push_back(SAGE_UI_PRICE_STOCK_UNKNOWN);
    m_wndStockPills.SetLabels(arrStock);
    m_wndStockPills.EnableWindow(FALSE);

    m_wndEmpty.Create(L"", WS_CHILD | SS_OWNERDRAW, r, this, ID_SAGE_PRICE_DETAIL_EMPTY);
    m_wndEmpty.SetContent(SAGE_UI_PRICE_DETAIL_EMPTY_TITLE, SAGE_UI_PRICE_DETAIL_EMPTY_DESC);
}

int SagePriceDetailPanel::MeasureText(const CString& strText, SageFontRole nFont) {
    CClientDC dc(this);
    CFont* pOldFont = dc.SelectObject(SageUiResources::GetFont(nFont));
    int nWidth = dc.GetTextExtent(strText).cx;
    dc.SelectObject(pOldFont);
    return nWidth;
}

void SagePriceDetailPanel::Layout(const CRect& rectPanel) {
    MoveWindow(rectPanel);
    CRect rectClient;
    GetClientRect(&rectClient);
    CRect rectInner(rectClient);
    rectInner.DeflateRect(SAGE_BORDER_THICKNESS, SAGE_BORDER_THICKNESS);
    int nHeaderBottom = rectInner.top + SAGE_CARD_HEADER_HEIGHT - SAGE_BORDER_THICKNESS;
    m_rectHeaderLine.SetRect(rectInner.left, nHeaderBottom, rectInner.right, nHeaderBottom + SAGE_BORDER_THICKNESS);
    int nLeft = rectInner.left + SAGE_PRICE_DETAIL_PAD;
    int nRight = rectInner.right - SAGE_PRICE_DETAIL_PAD;
    int nTitleWidth = MeasureText(SAGE_UI_PRICE_DETAIL_TITLE, SAGE_FONT_HEADER);
    m_wndTitle.MoveWindow(nLeft, rectInner.top, nTitleWidth, nHeaderBottom - rectInner.top);
    m_wndCaption.MoveWindow(nLeft + nTitleWidth, rectInner.top, nRight - nLeft - nTitleWidth, nHeaderBottom - rectInner.top);
    CRect rectBody(rectInner.left, m_rectHeaderLine.bottom, rectInner.right, rectInner.bottom);
    m_wndEmpty.MoveWindow(rectBody);
    rectBody.DeflateRect(SAGE_PRICE_DETAIL_PAD, SAGE_PRICE_DETAIL_PAD);
    LayoutFields(rectBody);
    Invalidate();
}

void SagePriceDetailPanel::LayoutFields(const CRect& rectBody) {
    int nFieldLeft = rectBody.left + SAGE_PRICE_DETAIL_LABEL_WIDTH + SAGE_PRICE_DETAIL_LABEL_GAP;
    int nUnitWidth = MeasureText(SAGE_UI_PRICE_UNIT_WON, SAGE_FONT_CONTENT);
    int nTop = rectBody.top;
    m_wndLabels[SAGE_PRICE_FIELD_NAME].MoveWindow(rectBody.left, nTop, SAGE_PRICE_DETAIL_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    m_wndName.MoveWindow(nFieldLeft, nTop, rectBody.right - nFieldLeft, SAGE_PRICE_DETAIL_NAME_HEIGHT);
    m_wndName.ApplyTextInset();
    nTop += SAGE_PRICE_DETAIL_NAME_HEIGHT + SAGE_PRICE_DETAIL_ROW_GAP;
    CSageEdit* arrMoney[] = { &m_wndSale, &m_wndCost };
    CSageLabel* arrUnits[] = { &m_wndSaleUnit, &m_wndCostUnit };
    int arrMoneyFields[] = { SAGE_PRICE_FIELD_SALE, SAGE_PRICE_FIELD_COST };
    for (size_t i = 0; i < sizeof(arrMoney) / sizeof(arrMoney[0]); ++i) {
        m_wndLabels[arrMoneyFields[i]].MoveWindow(rectBody.left, nTop, SAGE_PRICE_DETAIL_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
        int nEditRight = rectBody.right - nUnitWidth - SAGE_PRICE_DETAIL_UNIT_GAP;
        arrMoney[i]->MoveWindow(nFieldLeft, nTop, nEditRight - nFieldLeft, SAGE_EDIT_HEIGHT);
        arrMoney[i]->ApplyTextInset();
        arrUnits[i]->MoveWindow(rectBody.right - nUnitWidth, nTop, nUnitWidth, SAGE_EDIT_HEIGHT);
        nTop += SAGE_EDIT_HEIGHT + SAGE_PRICE_DETAIL_ROW_GAP;
    }
    m_wndLabels[SAGE_PRICE_FIELD_STOCK].MoveWindow(rectBody.left, nTop, SAGE_PRICE_DETAIL_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    m_wndStockPills.MoveWindow(nFieldLeft, nTop + (SAGE_EDIT_HEIGHT - SAGE_LEDGER_PILL_HEIGHT) / 2,
                               rectBody.right - nFieldLeft, SAGE_LEDGER_PILL_HEIGHT);
    nTop += SAGE_EDIT_HEIGHT + SAGE_PRICE_DETAIL_ROW_GAP;
    m_wndLabels[SAGE_PRICE_FIELD_LEAD_TIME].MoveWindow(rectBody.left, nTop, SAGE_PRICE_DETAIL_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    m_wndLeadTime.MoveWindow(nFieldLeft, nTop, rectBody.right - nFieldLeft, SAGE_EDIT_HEIGHT);
    m_wndLeadTime.ApplyTextInset();
    nTop += SAGE_EDIT_HEIGHT + SAGE_PRICE_DETAIL_ROW_GAP;
    m_wndLabels[SAGE_PRICE_FIELD_EXPECTED_DATE].MoveWindow(rectBody.left, nTop, SAGE_PRICE_DETAIL_LABEL_WIDTH, SAGE_EDIT_HEIGHT);
    m_wndExpectedDate.MoveWindow(nFieldLeft, nTop, rectBody.right - nFieldLeft, SAGE_EDIT_HEIGHT);
    m_wndExpectedDate.ApplyTextInset();
}

void SagePriceDetailPanel::ShowFields(BOOL bShow) {
    int nShow = bShow ? SW_SHOW : SW_HIDE;
    for (int i = 0; i < SAGE_PRICE_FIELD_COUNT; ++i)
        m_wndLabels[i].ShowWindow(nShow);
    CWnd* arrFields[] = { &m_wndName, &m_wndSale, &m_wndCost, &m_wndSaleUnit, &m_wndCostUnit,
                          &m_wndStockPills, &m_wndLeadTime, &m_wndExpectedDate };
    for (CWnd* pField : arrFields)
        pField->ShowWindow(nShow);
    m_wndEmpty.ShowWindow(bShow ? SW_HIDE : SW_SHOW);
}

void SagePriceDetailPanel::ShowItem(const SagePriceItemDto& item, int nRowNumber) {
    CString strCaption;
    strCaption.Format(SAGE_UI_PRICE_DETAIL_ROW_FORMAT, nRowNumber);
    m_wndCaption.SetWindowText(strCaption);
    m_wndName.SetWindowText(item.strItemName);
    m_wndSale.SetWindowText(item.bHasSalePrice ? SageLedgerFormatter::FormatMoney(item.nSalePrice) : CString());
    m_wndCost.SetWindowText(item.bHasCostPrice ? SageLedgerFormatter::FormatMoney(item.nCostPrice) : CString());
    m_wndStockPills.SetSelectedIndex(GetStockPillIndex(item.nStock));
    m_wndLeadTime.SetWindowText(item.strLeadTime);
    m_wndExpectedDate.SetWindowText(item.strExpectedDate);
    ShowFields(TRUE);
    Invalidate();
}

void SagePriceDetailPanel::ShowNothing() {
    m_wndCaption.SetWindowText(L"");
    ShowFields(FALSE);
    m_wndEmpty.Invalidate();
}

BOOL SagePriceDetailPanel::OnEraseBkgnd(CDC* pDC) {
    CRect rectClient;
    GetClientRect(&rectClient);
    pDC->FillSolidRect(rectClient, SAGE_COLOR_PANEL);
    CBrush brushBorder(SAGE_COLOR_BORDER);
    pDC->FrameRect(rectClient, &brushBorder);
    pDC->FillSolidRect(m_rectHeaderLine, SAGE_COLOR_LIST_GRID);
    return TRUE;
}

HBRUSH SagePriceDetailPanel::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    HBRUSH hBrush = CWnd::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd->IsKindOf(RUNTIME_CLASS(CSageLabel)) || pWnd->IsKindOf(RUNTIME_CLASS(CSageEdit)))
        return hBrush;
    pDC->SetTextColor(SAGE_COLOR_TEXT);
    pDC->SetBkColor(SAGE_COLOR_PANEL);
    return SageUiResources::GetBrush(SAGE_BG_PANEL);
}
