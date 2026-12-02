#pragma once

enum SagePopupMenuKind
{
    SAGE_POPUP_MENU_HEADER,
    SAGE_POPUP_MENU_ITEM,
    SAGE_POPUP_MENU_SEPARATOR
};

enum SagePopupMenuIcon
{
    SAGE_POPUP_ICON_NONE,
    SAGE_POPUP_ICON_ARROW,
    SAGE_POPUP_ICON_ADD,
    SAGE_POPUP_ICON_SPLIT
};

struct SagePopupMenuItem
{
    SagePopupMenuItem() {
        nKind = SAGE_POPUP_MENU_ITEM;
        nIcon = SAGE_POPUP_ICON_NONE;
        nCommand = 0;
    }

    SagePopupMenuKind nKind;
    SagePopupMenuIcon nIcon;
    CString strText;
    CString strValue;
    UINT nCommand;
};

class CSagePopupMenu : public CWnd
{
public:
    CSagePopupMenu();

private:
    CSagePopupMenu(const CSagePopupMenu& rhs);
    CSagePopupMenu& operator=(const CSagePopupMenu& rhs);

public:
    UINT Track(CWnd* pOwner, const CPoint& ptAnchorTopRight, const std::vector<SagePopupMenuItem>& arrItems);

protected:
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    DECLARE_MESSAGE_MAP()

private:
    int  CalcHeight() const;
    int  GetItemHeight(const SagePopupMenuItem& item) const;
    int  HitTest(const CPoint& ptClient) const;
    void SetHover(int nItem);
    void MoveHover(int nStep);
    void DrawMenuItem(CDC& dc, int nItem, const CRect& rectItem);
    void DrawIcon(CDC& dc, SagePopupMenuIcon nIcon, const CRect& rectIcon);
    UINT RunLoop();

private:
    std::vector<SagePopupMenuItem> m_arrItems;
    int m_nHover;
};
