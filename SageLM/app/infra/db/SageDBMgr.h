#pragma once

#include <afxwin.h>

#include "app/infra/db/SqlContext.h"
#include "app/infra/db/SqlInitializer.h"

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

public:
    SqlContext* GetSqlContext();

private:
    BOOL m_bInitialized;

    SqlContext m_sqlContext;
};
