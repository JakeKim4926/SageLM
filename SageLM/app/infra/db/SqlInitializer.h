#pragma once

#include "pch.h"
#include "app/infra/db/SqlContext.h"

class SqlInitializer {
public:
    SqlInitializer(SqlContext* pSqlContext);
    ~SqlInitializer();

public:
    BOOL Initialize(CString& strInitialAdminPassword, CString& strError);

private:
    BOOL CreateTables(CString& strInitialAdminPassword, CString& strError);

private:
    BOOL CreateSageUserTable(CString& strInitialAdminPassword, CString& strError);
    BOOL HasColumn(const CString& strTableName, const CString& strColumnName,
                   BOOL& bExists, CString& strError);
    BOOL MigrateSageUserColumns(CString& strError);

private:
    BOOL SeedDefaultAdmin(CString& strInitialAdminPassword, CString& strError);

private:
    SqlContext* m_pSqlContext;
};
