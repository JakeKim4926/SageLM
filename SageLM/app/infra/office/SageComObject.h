#pragma once

#include <oaidl.h>

class SageComObject
{
public:
    SageComObject();
    ~SageComObject();

private:
    SageComObject(const SageComObject& rhs);
    SageComObject& operator=(const SageComObject& rhs);

public:
    BOOL CreateFromProgId(LPCWSTR pszProgId, CString& strError);
    void Reset();
    BOOL IsEmpty() const;
    void CopyToVariant(VARIANT& outValue) const;

    BOOL GetValue(LPCWSTR pszName, VARIANT* pArgs, int nArgCount, VARIANT& outValue, CString& strError);
    BOOL GetInt(LPCWSTR pszName, int& nValue, CString& strError);
    BOOL GetChild(LPCWSTR pszName, VARIANT* pArgs, int nArgCount, SageComObject& outChild, CString& strError);
    BOOL PutBool(LPCWSTR pszName, BOOL bValue, CString& strError);
    BOOL PutValue(LPCWSTR pszName, const VARIANT& value, CString& strError);
    BOOL CallMethod(LPCWSTR pszName, VARIANT* pArgs, int nArgCount, VARIANT& outResult, CString& strError);

private:
    BOOL Invoke(WORD wFlags, LPCWSTR pszName, VARIANT* pArgs, int nArgCount, VARIANT* pResult, CString& strError);
    void AttachFromVariant(VARIANT& value);

private:
    IDispatch* m_pDispatch;
};
