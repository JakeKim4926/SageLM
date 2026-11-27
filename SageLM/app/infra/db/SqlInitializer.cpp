#include "pch.h"
#include "app/infra/db/SqlInitializer.h"
#include "SageDefine.h"
#include "app/infra/db/SageUserRepository.h"
#include "app/core/auth/SageUserService.h"
#include "app/infra/db/RepositoryHelper.h"
#include <bcrypt.h>

#pragma comment(lib, "bcrypt.lib")

namespace {

constexpr LPCWSTR SAGE_TABLE_USER = L"SageUser";
constexpr LPCWSTR SAGE_COLUMN_USER_LOGIN_ID = L"login_id";
constexpr LPCWSTR SAGE_COLUMN_USER_MUST_CHANGE_PW = L"must_change_pw";
constexpr LPCWSTR SAGE_MIGRATION_ADD_MUST_CHANGE_PW_SQL =
	L"ALTER TABLE SageUser ADD COLUMN must_change_pw INTEGER NOT NULL DEFAULT 0;";

BOOL GenerateInitialPassword(CString& strPassword, CString& strError) {
	strPassword.Empty();

	UCHAR arrBytes[SAGE_INITIAL_PW_LENGTH] = { 0 };
	NTSTATUS status = BCryptGenRandom(
		NULL, arrBytes, SAGE_INITIAL_PW_LENGTH, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
	if (!BCRYPT_SUCCESS(status)) {
		strError = SAGE_UI_INITIAL_PW_GENERATE_FAILED;
		return FALSE;
	}

	CString strAlphabet = SAGE_INITIAL_PW_ALPHABET;
	int nAlphabetLength = strAlphabet.GetLength();
	for (int i = 0; i < SAGE_INITIAL_PW_LENGTH; ++i)
		strPassword += strAlphabet[arrBytes[i] % nAlphabetLength];

	SecureZeroMemory(arrBytes, sizeof(arrBytes));
	return TRUE;
}

}

SqlInitializer::SqlInitializer(SqlContext* pSqlContext) {
    m_pSqlContext = pSqlContext;
}

SqlInitializer::~SqlInitializer() {}

BOOL SqlInitializer::Initialize(CString& strInitialAdminPassword, CString& strError) {
    CString strRollbackError;

    strInitialAdminPassword.Empty();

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

    if (MigrateSageUserColumns(strError) == FALSE) {
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }

    if (CreateTables(strInitialAdminPassword, strError) == FALSE) {
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }

    if (m_pSqlContext->Commit(strError) == FALSE) {
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }

    return TRUE;
}

BOOL SqlInitializer::CreateTables(CString& strInitialAdminPassword, CString& strError) {
    return CreateSageUserTable(strInitialAdminPassword, strError);
}

BOOL SqlInitializer::HasColumn(
    const CString& strTableName,
    const CString& strColumnName,
    BOOL& bExists,
    CString& strError
) {
    sqlite3_stmt* pStatement = NULL;
    CStringA strSqlA;

    bExists = FALSE;

    strSqlA = "SELECT COUNT(*) FROM pragma_table_info(?) WHERE name = ?;";

    int nResult = sqlite3_prepare_v2(
        m_pSqlContext->GetDb(), strSqlA.GetString(), -1, &pStatement, NULL);
    if (nResult != SQLITE_OK) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }

    if (RepositoryHelper::BindText(pStatement, 1, strTableName, strError) == FALSE ||
        RepositoryHelper::BindText(pStatement, 2, strColumnName, strError) == FALSE) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }

    nResult = sqlite3_step(pStatement);
    if (nResult == SQLITE_ROW)
        bExists = (sqlite3_column_int(pStatement, 0) > 0) ? TRUE : FALSE;

    sqlite3_finalize(pStatement);

    if (nResult != SQLITE_ROW) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }

    return TRUE;
}

BOOL SqlInitializer::MigrateSageUserColumns(CString& strError) {
    BOOL bTableExists = FALSE;
    BOOL bColumnExists = FALSE;

    if (HasColumn(SAGE_TABLE_USER, SAGE_COLUMN_USER_LOGIN_ID, bTableExists, strError) == FALSE)
        return FALSE;

    if (bTableExists == FALSE)
        return TRUE;

    if (HasColumn(SAGE_TABLE_USER, SAGE_COLUMN_USER_MUST_CHANGE_PW, bColumnExists, strError) == FALSE)
        return FALSE;

    if (bColumnExists == TRUE)
        return TRUE;

    return m_pSqlContext->Execute(SAGE_MIGRATION_ADD_MUST_CHANGE_PW_SQL, strError);
}

BOOL SqlInitializer::CreateSageUserTable(CString& strInitialAdminPassword, CString& strError) {
    CString strSql;

    strSql =
        _T("CREATE TABLE IF NOT EXISTS SageUser (")
        _T("    user_id   INTEGER PRIMARY KEY AUTOINCREMENT,")
        _T("    login_id  TEXT NOT NULL UNIQUE,")
        _T("    pw_hash   TEXT NOT NULL,")
        _T("    role      INTEGER NOT NULL DEFAULT 0,")
        _T("    must_change_pw INTEGER NOT NULL DEFAULT 0,")
        _T("    CHECK (role >= 0),")
        _T("    CHECK (must_change_pw IN (0, 1))")
        _T(");");

    if (m_pSqlContext->Execute(strSql, strError) == FALSE)
        return FALSE;

    if (SeedDefaultAdmin(strInitialAdminPassword, strError) == FALSE)
        return FALSE;

    return TRUE;
}

BOOL SqlInitializer::SeedDefaultAdmin(CString& strInitialAdminPassword, CString& strError) {
    strInitialAdminPassword.Empty();

    sqlite3* pDb = m_pSqlContext->GetDb();
    sqlite3_stmt* pStatement = NULL;

    int nResult = sqlite3_prepare_v2(
        pDb,
        "SELECT COUNT(*) FROM SageUser WHERE login_id = ?;",
        -1, &pStatement, NULL
    );

    if (nResult != SQLITE_OK) {
        strError = _T("기본 관리자 계정 확인 실패");
        return FALSE;
    }

    CStringA strAdminIdA(CT2A(SAGE_DEFAULT_ADMIN_ID, CP_UTF8));
    sqlite3_bind_text(pStatement, 1, strAdminIdA.GetString(), -1, SQLITE_STATIC);

    nResult = sqlite3_step(pStatement);
    int nCount = (nResult == SQLITE_ROW) ? sqlite3_column_int(pStatement, 0) : 0;
    sqlite3_finalize(pStatement);

    if (nCount > 0)
        return TRUE;

    CString strGenerated;
    if (GenerateInitialPassword(strGenerated, strError) == FALSE)
        return FALSE;

    SageUserRepository repo(m_pSqlContext);
    SageUserDto adminDto;
    adminDto.strLoginId = SAGE_DEFAULT_ADMIN_ID;
    adminDto.strPwHash = SageUserService::HashPassword(strGenerated);
    adminDto.nRole = USER_ROLE_ADMIN;
    adminDto.nMustChangePw = SAGE_MUST_CHANGE_PW_REQUIRED;

    int nNewId = 0;
    if (repo.Insert(adminDto, nNewId, strError) == FALSE)
        return FALSE;

    strInitialAdminPassword = strGenerated;
    return TRUE;
}

