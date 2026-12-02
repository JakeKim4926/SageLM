#pragma once

struct SageAmountBoxContent
{
    CString strFirstLabel;
    CString strFirstValue;
    CString strSecondLabel;
    CString strSecondValue;
    CString strTotalLabel;
    CString strTotalValue;
    CString strUnit;
};

class CSageAmountBox : public CStatic
{
    DECLARE_MESSAGE_MAP()

public:
    void SetContent(const SageAmountBoxContent& content);

protected:
    virtual void DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct);

private:
    int DrawLabeledValue(CDC& dc, const CString& strLabel, const CString& strValue, int nX, const CRect& rectRow, UINT nAlign);

private:
    SageAmountBoxContent m_content;
};
