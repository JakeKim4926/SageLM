#pragma once

enum SageRuleCheckState
{
    SAGE_RULE_CHECK_PASS,
    SAGE_RULE_CHECK_FAIL,
    SAGE_RULE_CHECK_INFO,
    SAGE_RULE_CHECK_OFF
};

struct SageRuleCheckItem
{
    SageRuleCheckItem() {
        nState = SAGE_RULE_CHECK_PASS;
        nWeight = 1;
    }

    CString strLabel;
    CString strStatus;
    SageRuleCheckState nState;
    int nWeight;
};

class CSageRuleCheckBar : public CStatic
{
    DECLARE_MESSAGE_MAP()

public:
    void SetItems(const std::vector<SageRuleCheckItem>& arrItems);

protected:
    virtual void DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct);

private:
    void DrawCheckCell(CDC& dc, const SageRuleCheckItem& item, const CRect& rectCell);
    void DrawStateIcon(CDC& dc, SageRuleCheckState nState, const CRect& rectIcon);

private:
    std::vector<SageRuleCheckItem> m_arrItems;
};
