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

private:
    BOOL Prepare(const char* pszSql, sqlite3_stmt*& pStatement, CString& strError);
    BOOL BindCustomer(sqlite3_stmt* pStatement, const CString& strCompany, const CString& strProfessor, CString& strError);
    BOOL LoadDeposits(const CString& strCompany, const CString& strProfessor, std::vector<SagePrepaymentDepositDto>& arrDeposits,
                      CString& strError);
    BOOL LoadSettles(const CString& strCompany, const CString& strProfessor, std::vector<SagePrepaymentSettleDto>& arrSettles,
                     CString& strError);
    BOOL FinishSteps(sqlite3_stmt* pStatement, int nResult, CString& strError);

private:
    SqlContext* m_pSqlContext;
};
