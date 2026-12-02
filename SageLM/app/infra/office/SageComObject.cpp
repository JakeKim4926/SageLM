#include "pch.h"
#include "app/infra/office/SageComObject.h"
#include "app/infra/office/SageOfficeDefine.h"

namespace {

constexpr UINT SAGE_COM_MEMBER_NAME_COUNT = 1;
constexpr UINT SAGE_COM_PUT_NAMED_ARG_COUNT = 1;
constexpr int SAGE_COM_PUT_VALUE_ARG_COUNT = 1;

}

SageComObject::SageComObject()
    : m_pDispatch(NULL) {
}

SageComObject::~SageComObject() {
    Reset();
}

BOOL SageComObject::CreateFromProgId(LPCWSTR pszProgId, CString& strError) {
    Reset();

    CLSID clsid;
    HRESULT hr = ::CLSIDFromProgID(pszProgId, &clsid);
    if (SUCCEEDED(hr))
        hr = ::CoCreateInstance(clsid, NULL, CLSCTX_LOCAL_SERVER, IID_IDispatch, reinterpret_cast<void**>(&m_pDispatch));
    if (FAILED(hr)) {
        m_pDispatch = NULL;
        strError.Format(SAGE_UI_COM_CREATE_FAILED_FORMAT, static_cast<unsigned int>(hr));
        return FALSE;
    }
    return TRUE;
}

void SageComObject::Reset() {
    if (m_pDispatch != NULL) {
        m_pDispatch->Release();
        m_pDispatch = NULL;
    }
}

BOOL SageComObject::IsEmpty() const {
    return m_pDispatch == NULL;
}

void SageComObject::CopyToVariant(VARIANT& outValue) const {
    ::VariantInit(&outValue);
    if (m_pDispatch == NULL)
        return;
    m_pDispatch->AddRef();
    outValue.vt = VT_DISPATCH;
    outValue.pdispVal = m_pDispatch;
}

BOOL SageComObject::GetValue(LPCWSTR pszName, VARIANT* pArgs, int nArgCount, VARIANT& outValue, CString& strError) {
    return Invoke(DISPATCH_PROPERTYGET | DISPATCH_METHOD, pszName, pArgs, nArgCount, &outValue, strError);
}

BOOL SageComObject::GetInt(LPCWSTR pszName, int& nValue, CString& strError) {
    VARIANT value;
    ::VariantInit(&value);
    if (!GetValue(pszName, NULL, 0, value, strError))
        return FALSE;

    HRESULT hr = ::VariantChangeType(&value, &value, 0, VT_I4);
    if (FAILED(hr)) {
        ::VariantClear(&value);
        strError.Format(SAGE_UI_COM_UNEXPECTED_RESULT_FORMAT, pszName);
        return FALSE;
    }
    nValue = value.lVal;
    ::VariantClear(&value);
    return TRUE;
}

BOOL SageComObject::GetChild(LPCWSTR pszName, VARIANT* pArgs, int nArgCount, SageComObject& outChild, CString& strError) {
    outChild.Reset();

    VARIANT value;
    ::VariantInit(&value);
    if (!GetValue(pszName, pArgs, nArgCount, value, strError))
        return FALSE;

    if (value.vt != VT_DISPATCH || value.pdispVal == NULL) {
        ::VariantClear(&value);
        strError.Format(SAGE_UI_COM_UNEXPECTED_RESULT_FORMAT, pszName);
        return FALSE;
    }
    outChild.AttachFromVariant(value);
    return TRUE;
}

BOOL SageComObject::PutBool(LPCWSTR pszName, BOOL bValue, CString& strError) {
    VARIANT value;
    ::VariantInit(&value);
    value.vt = VT_BOOL;
    value.boolVal = bValue ? VARIANT_TRUE : VARIANT_FALSE;
    return Invoke(DISPATCH_PROPERTYPUT, pszName, &value, SAGE_COM_PUT_VALUE_ARG_COUNT, NULL, strError);
}

BOOL SageComObject::PutValue(LPCWSTR pszName, const VARIANT& value, CString& strError) {
    VARIANT argument = value;
    return Invoke(DISPATCH_PROPERTYPUT, pszName, &argument, SAGE_COM_PUT_VALUE_ARG_COUNT, NULL, strError);
}

BOOL SageComObject::CallMethod(LPCWSTR pszName, VARIANT* pArgs, int nArgCount, VARIANT& outResult, CString& strError) {
    return Invoke(DISPATCH_METHOD, pszName, pArgs, nArgCount, &outResult, strError);
}

BOOL SageComObject::Invoke(
    WORD wFlags,
    LPCWSTR pszName,
    VARIANT* pArgs,
    int nArgCount,
    VARIANT* pResult,
    CString& strError) {
    if (m_pDispatch == NULL) {
        strError.Format(SAGE_UI_COM_CALL_FAILED_FORMAT, pszName, static_cast<unsigned int>(E_POINTER));
        return FALSE;
    }

    DISPID dispId = DISPID_UNKNOWN;
    LPOLESTR pszMember = const_cast<LPOLESTR>(pszName);
    HRESULT hr = m_pDispatch->GetIDsOfNames(IID_NULL, &pszMember, SAGE_COM_MEMBER_NAME_COUNT, LOCALE_USER_DEFAULT, &dispId);
    if (FAILED(hr)) {
        strError.Format(SAGE_UI_COM_CALL_FAILED_FORMAT, pszName, static_cast<unsigned int>(hr));
        return FALSE;
    }

    std::vector<VARIANT> arrReversedArgs(nArgCount);
    for (int i = 0; i < nArgCount; ++i)
        arrReversedArgs[i] = pArgs[nArgCount - 1 - i];

    DISPID dispIdNamed = DISPID_PROPERTYPUT;
    DISPPARAMS params;
    params.rgvarg = (nArgCount > 0) ? arrReversedArgs.data() : NULL;
    params.cArgs = static_cast<UINT>(nArgCount);
    params.rgdispidNamedArgs = NULL;
    params.cNamedArgs = 0;
    if ((wFlags & DISPATCH_PROPERTYPUT) != 0) {
        params.rgdispidNamedArgs = &dispIdNamed;
        params.cNamedArgs = SAGE_COM_PUT_NAMED_ARG_COUNT;
    }

    hr = m_pDispatch->Invoke(dispId, IID_NULL, LOCALE_USER_DEFAULT, wFlags, &params, pResult, NULL, NULL);
    if (FAILED(hr)) {
        strError.Format(SAGE_UI_COM_CALL_FAILED_FORMAT, pszName, static_cast<unsigned int>(hr));
        return FALSE;
    }
    return TRUE;
}

void SageComObject::AttachFromVariant(VARIANT& value) {
    Reset();
    m_pDispatch = value.pdispVal;
    value.pdispVal = NULL;
    value.vt = VT_EMPTY;
}
