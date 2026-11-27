#pragma once

#include <afxwin.h>

#include "app/infra/db/SqlContext.h"
#include "app/infra/db/SqlInitializer.h"

#include "app/infra/db/SageUserRepository.h"
#include "app/core/auth/SageUserService.h"

#define sageDBMgr SageDBMgr::GetInstance()

class SageDBMgr {
public:
    static SageDBMgr& GetInstance();

private:
    SageDBMgr();
    ~SageDBMgr();

private:
    SageDBMgr(const SageDBMgr& rhs);
    SageDBMgr& operator=(const SageDBMgr& rhs);

public:
    BOOL Initialize(CString& strError);
    void Finalize();

    BOOL IsInitialized() const;
    const CString& GetInitialAdminPassword() const;
    void ClearInitialAdminPassword();

public:
    SqlContext* GetSqlContext();

    SageUserRepository* GetUserRepository();
    SageUserService* GetUserService();

private:
    BOOL CreateRepositories(CString& strError);
    BOOL CreateServices(CString& strError);

    void DeleteServices();
    void DeleteRepositories();

private:
    BOOL m_bInitialized;
    CString m_strInitialAdminPassword;

    SqlContext m_sqlContext;

    SageUserRepository* m_pUserRepository;
    SageUserService* m_pUserService;
};
