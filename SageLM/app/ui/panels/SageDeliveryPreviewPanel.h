#pragma once

#include "pch.h"
#include "app/core/delivery/SageDeliveryDto.h"
#include "app/ui/drawing/SageScrollBar.h"

class SageDeliveryBlockPanel;

class SageDeliveryPreviewPanel : public CWnd
{
public:
    SageDeliveryPreviewPanel();
    virtual ~SageDeliveryPreviewPanel();

private:
    SageDeliveryPreviewPanel(const SageDeliveryPreviewPanel& rhs);
    SageDeliveryPreviewPanel& operator=(const SageDeliveryPreviewPanel& rhs);

public:
    BOOL Create(CWnd* pParent, UINT nId);
    void ShowFile(SageDeliveryFileDto* pFile, const CString& strDefaultDate);
    void Clear();
    void Layout(const CRect& rectPanel);

protected:
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
    afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
    afx_msg void OnDestroy();
    DECLARE_MESSAGE_MAP()

private:
    void DestroyBlocks();
    void LayoutBlocks();
    int  CalcContentHeight() const;
    int  GetBlockWidth() const;
    void ScrollTo(int nPosition);

private:
    std::vector<SageDeliveryBlockPanel*> m_arrBlockPanels;
    int m_nScrollPos;
    CSageScrollBar m_wndScroll;
};
