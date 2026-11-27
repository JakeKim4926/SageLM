#include "pch.h"
#include "app/infra/db/SageDBMgr.h"

SageDBMgr& SageDBMgr::GetInstance() {
    static SageDBMgr instance;
    return instance;
}

SageDBMgr::SageDBMgr() {
    m_bInitialized = FALSE;

    m_pUserRepository = NULL;
    m_pUserService = NULL;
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

    if (sqlInitializer.Initialize(m_strInitialAdminPassword, strError) == FALSE) {
        m_sqlContext.Close();
        return FALSE;
    }

    if (CreateRepositories(strError) == FALSE) {
        DeleteRepositories();
        m_sqlContext.Close();
        return FALSE;
    }

    if (CreateServices(strError) == FALSE) {
        DeleteServices();
        DeleteRepositories();
        m_sqlContext.Close();
        return FALSE;
    }

    m_bInitialized = TRUE;

    return TRUE;
}

void SageDBMgr::Finalize() {
    DeleteServices();
    DeleteRepositories();

    m_sqlContext.Close();

    m_bInitialized = FALSE;
}

BOOL SageDBMgr::IsInitialized() const {
    return m_bInitialized;
}

const CString& SageDBMgr::GetInitialAdminPassword() const {
    return m_strInitialAdminPassword;
}

void SageDBMgr::ClearInitialAdminPassword() {
    m_strInitialAdminPassword.Empty();
}

SqlContext* SageDBMgr::GetSqlContext() {
    return &m_sqlContext;
}

SageUserRepository* SageDBMgr::GetUserRepository() {
    return m_pUserRepository;
}

SageUserService* SageDBMgr::GetUserService() {
    return m_pUserService;
}

BOOL SageDBMgr::CreateRepositories(CString& strError) {
    if (m_sqlContext.IsOpened() == FALSE) {
        strError = _T("SQLite DB가 열려 있지 않습니다.");
        return FALSE;
    }

    DeleteRepositories();

    m_pUserRepository = new SageUserRepository(&m_sqlContext);

    if (m_pUserRepository == NULL) {
        strError = _T("SageUserRepository 생성 실패");
        return FALSE;
    }

    return TRUE;
}

BOOL SageDBMgr::CreateServices(CString& strError) {
    if (m_pUserRepository == NULL) {
        strError = _T("SageUserRepository가 생성되지 않았습니다.");
        return FALSE;
    }

    DeleteServices();

    m_pUserService = new SageUserService(m_pUserRepository);

    if (m_pUserService == NULL) {
        strError = _T("SageUserService 생성 실패");
        return FALSE;
    }

    return TRUE;
}

void SageDBMgr::DeleteServices() {
    if (m_pUserService != NULL) {
        delete m_pUserService;
        m_pUserService = NULL;
    }
}

void SageDBMgr::DeleteRepositories() {
    if (m_pUserRepository != NULL) {
        delete m_pUserRepository;
        m_pUserRepository = NULL;
    }
}
