#include "pch.h"
#include "app/infra/db/SageDBMgr.h"

SageDBMgr& SageDBMgr::GetInstance() {
    static SageDBMgr instance;
    return instance;
}

SageDBMgr::SageDBMgr() {
    m_bInitialized = FALSE;
}

SageDBMgr::~SageDBMgr() {
    Finalize();
}

BOOL SageDBMgr::Initialize(CString& strError) {
    SqlInitializer sqlInitializer(&m_sqlContext);

    if (m_bInitialized == TRUE) {
        return TRUE;
    }

    if (m_sqlContext.OpenDefault(strError) == FALSE) {
        return FALSE;
    }

    if (sqlInitializer.Initialize(strError) == FALSE) {
        m_sqlContext.Close();
        return FALSE;
    }

    m_bInitialized = TRUE;

    return TRUE;
}

void SageDBMgr::Finalize() {
    m_sqlContext.Close();

    m_bInitialized = FALSE;
}

BOOL SageDBMgr::IsInitialized() const {
    return m_bInitialized;
}

SqlContext* SageDBMgr::GetSqlContext() {
    return &m_sqlContext;
}
