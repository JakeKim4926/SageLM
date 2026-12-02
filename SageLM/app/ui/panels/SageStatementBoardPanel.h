#pragma once

#include "pch.h"
#include "app/core/statement/SageStatementBoardDto.h"
#include "app/ui/drawing/SageScrollBar.h"

class SageStatementSheetCardPanel;

class SageStatementBoardPanel : public CWnd
{
public:
    SageStatementBoardPanel();
    virtual ~SageStatementBoardPanel();

private:
    SageStatementBoardPanel(const SageStatementBoardPanel& rhs);
    SageStatementBoardPanel& operator=(const SageStatementBoardPanel& rhs);

public:
    BOOL Create(CWnd* pParent, UINT nId, HWND hNotifyWnd);
    void ShowBoard(const std::vector<SageStatementBoardSheetDto>& arrSheets, const SageStatementBoardCheckDto& check);
    void SetEditable(BOOL bEditable);
    void Clear();
    void Layout(const CRect& rectPanel);

protected:
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
    afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
    afx_msg void OnDestroy();
    DECLARE_MESSAGE_MAP()

private:
    void DestroyCards();
    void LayoutCards();
    int  GetCardWidth() const;
    int  CalcContentHeight() const;
    void ScrollTo(int nPosition);

private:
    HWND m_hNotifyWnd;
    std::vector<SageStatementSheetCardPanel*> m_arrCards;
    int m_nScrollPos;
    BOOL m_bEditable;
    CSageScrollBar m_wndScroll;
};
