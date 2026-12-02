#pragma once

#include "pch.h"
#include "app/core/prepayment/ISagePrepaymentStore.h"
#include "app/infra/db/SqlContext.h"

class SagePrepaymentRepository : public ISagePrepaymentStore
{
public:
    explicit SagePrepaymentRepository(SqlContext* pSqlContext);

private:
    SagePrepaymentRepository(const SagePrepaymentRepository& rhs);
    SagePrepaymentRepository& operator=(const SagePrepaymentRepository& rhs);

public:
    virtual BOOL LoadBalances(std::vector<SagePrepaymentBalanceDto>& arrBalances, CString& strError);
    virtual BOOL LoadDetail(const CString& strCompany, const CString& strProfessor, SagePrepaymentDetailDto& outDetail,
                            CString& strError);
    virtual BOOL LoadOrderCandidates(std::vector<SagePrepaymentOrderCandidateDto>& arrCandidates, CString& strError);
    virtual BOOL SaveDeposit(const SagePrepaymentDepositSaveDto& deposit, __int64& nSavedId, CString& strError);
    virtual BOOL SaveSettle(const SagePrepaymentSettleSaveDto& settle, __int64& nSavedId, CString& strError);
    virtual BOOL DeleteEntry(__int64 nId, CString& strError);

private:
    BOOL Prepare(const char* pszSql, sqlite3_stmt*& pStatement, CString& strError);
    BOOL BindCustomer(sqlite3_stmt* pStatement, const CString& strCompany, const CString& strProfessor, CString& strError);
    BOOL LoadDeposits(const CString& strCompany, const CString& strProfessor, std::vector<SagePrepaymentDepositDto>& arrDeposits,
                      CString& strError);
    BOOL LoadSettles(const CString& strCompany, const CString& strProfessor, std::vector<SagePrepaymentSettleDto>& arrSettles,
                     CString& strError);
    BOOL FinishSteps(sqlite3_stmt* pStatement, int nResult, CString& strError);
    BOOL BindDepositFields(sqlite3_stmt* pStatement, int& nIndex, const SagePrepaymentDepositSaveDto& deposit, CString& strError);
    BOOL BindSettleFields(sqlite3_stmt* pStatement, int& nIndex, const SagePrepaymentSettleSaveDto& settle, CString& strError);
    BOOL BindOptionalText(sqlite3_stmt* pStatement, int nIndex, const CString& strValue, CString& strError);
    BOOL RunWrite(sqlite3_stmt* pStatement, BOOL bBound, __int64 nId, __int64& nSavedId, CString& strError);

private:
    SqlContext* m_pSqlContext;
};
