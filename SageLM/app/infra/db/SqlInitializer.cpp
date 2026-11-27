#include "pch.h"
#include "app/infra/db/SqlInitializer.h"

SqlInitializer::SqlInitializer(SqlContext* pSqlContext) {
    m_pSqlContext = pSqlContext;
}

SqlInitializer::~SqlInitializer() {}

BOOL SqlInitializer::Initialize(CString& strError) {
    CString strRollbackError;

    if (m_pSqlContext == NULL) {
        strError = _T("SqlContext가 NULL입니다.");
        return FALSE;
    }

    if (m_pSqlContext->IsOpened() == FALSE) {
        strError = _T("SQLite DB가 열려 있지 않습니다.");
        return FALSE;
    }

    if (m_pSqlContext->BeginTransaction(strError) == FALSE) {
        return FALSE;
    }

    if (CreateTables(strError) == FALSE) {
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }

    if (m_pSqlContext->Commit(strError) == FALSE) {
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }

    return TRUE;
}

BOOL SqlInitializer::CreateTables(CString& strError) {
    UNREFERENCED_PARAMETER(strError);
    return TRUE;
}
