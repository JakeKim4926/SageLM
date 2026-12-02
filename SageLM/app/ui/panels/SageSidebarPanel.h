#pragma once

#include "pch.h"
#include "app/ui/drawing/SageLabel.h"
#include "app/ui/drawing/SageSidebarTree.h"

class SageSidebarPanel : public CWnd {
public:
    SageSidebarPanel();

public:
    BOOL Create(CWnd* pParent, UINT nId);
    void Layout(const CRect& rectPanel);
    void BuildTree();
    int  GetSelectedWorkflow() const;
    CString GetSelectedCategory() const;
    void SelectScreen(DWORD_PTR nScreen);

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnSelectionChanged(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnSelectionChanging(NMHDR* pNMHDR, LRESULT* pResult);
    DECLARE_MESSAGE_MAP()

private:
    void CreateControls();
    void NotifyParent(UINT nMessage, WPARAM wParam);
    BOOL IsScreenItem(DWORD_PTR nItemData) const;
    HTREEITEM FindScreenItem(DWORD_PTR nScreen) const;

private:
    CSageLabel m_wndTitle;
    CSageSidebarTree m_wndTree;

private:
    HTREEITEM m_hLastWorkflowItem;
    int m_nSelectedWorkflow;
};
