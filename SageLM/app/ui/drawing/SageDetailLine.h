#pragma once

#include "pch.h"

struct SageDetailLineItem
{
    SageDetailLineItem() {
        bStretch = FALSE;
    }

    CString strLabel;
    CString strValue;
    BOOL bStretch;
};

class CSageDetailLine : public CStatic
{
public:
    void SetContent(const CString& strKey, const std::vector<SageDetailLineItem>& arrItems);
    void ClearContent();
    void SetPlaceholder(const CString& strPlaceholder);

protected:
    virtual void DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct);

private:
    int MeasureText(CDC* pDC, const CString& strText, int nFontRole) const;
    int DrawSegment(CDC* pDC, int nLeft, int nRight, const CRect& rectClient, const CString& strText,
                    int nFontRole, COLORREF clrText);

private:
    CString m_strKey;
    CString m_strPlaceholder;
    std::vector<SageDetailLineItem> m_arrItems;
};
