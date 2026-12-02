#include "pch.h"
#include "app/infra/db/SagePrepaymentRepository.h"
#include "app/infra/db/RepositoryHelper.h"
#include "app/core/import/SageImportDefine.h"

namespace {

constexpr const char* SAGE_PREPAYMENT_SQL_BALANCES =
    "SELECT IFNULL(company, ''), IFNULL(professor, ''), "
    "IFNULL(SUM(CASE WHEN kind = ? THEN deposit_total END), 0), "
    "IFNULL(SUM(CASE WHEN kind = ? THEN settle_total END), 0), "
    "SUM(CASE WHEN kind = ? THEN 1 ELSE 0 END), SUM(CASE WHEN kind = ? THEN 1 ELSE 0 END) "
    "FROM SagePrepayment GROUP BY IFNULL(company, ''), IFNULL(professor, '')";
constexpr const char* SAGE_PREPAYMENT_SQL_DEPOSITS =
    "SELECT id, deposit_year, deposit_year_raw, deposit_month, deposit_month_raw, deposit_day, deposit_day_raw, "
    "deposit_supply_amount, deposit_supply_amount_raw, deposit_total, deposit_total_raw, memo "
    "FROM SagePrepayment WHERE kind = ? AND IFNULL(company, '') = ? AND IFNULL(professor, '') = ? ORDER BY source_row, id";
constexpr const char* SAGE_PREPAYMENT_SQL_SETTLES =
    "SELECT id, settle_date, order_no, item_name, quantity, quantity_raw, unit, unit_price, unit_price_raw, "
    "settle_supply_amount, settle_supply_amount_raw, settle_vat, settle_vat_raw, settle_total, settle_total_raw, memo "
    "FROM SagePrepayment WHERE kind = ? AND IFNULL(company, '') = ? AND IFNULL(professor, '') = ? ORDER BY source_row, id";
constexpr LPCWSTR SAGE_UI_PREPAYMENT_DB_CLOSED = L"SQLite DB가 열려 있지 않습니다.";

enum SagePrepaymentBalanceColumn
{
    SAGE_PREPAYMENT_BALANCE_COL_COMPANY,
    SAGE_PREPAYMENT_BALANCE_COL_PROFESSOR,
    SAGE_PREPAYMENT_BALANCE_COL_DEPOSIT,
    SAGE_PREPAYMENT_BALANCE_COL_SETTLE,
    SAGE_PREPAYMENT_BALANCE_COL_DEPOSIT_COUNT,
    SAGE_PREPAYMENT_BALANCE_COL_SETTLE_COUNT
};

enum SagePrepaymentBalanceParam
{
    SAGE_PREPAYMENT_BALANCE_PARAM_DEPOSIT_SUM = 1,
    SAGE_PREPAYMENT_BALANCE_PARAM_SETTLE_SUM,
    SAGE_PREPAYMENT_BALANCE_PARAM_DEPOSIT_COUNT,
    SAGE_PREPAYMENT_BALANCE_PARAM_SETTLE_COUNT
};

enum SagePrepaymentDetailParam
{
    SAGE_PREPAYMENT_DETAIL_PARAM_KIND = 1,
    SAGE_PREPAYMENT_DETAIL_PARAM_COMPANY,
    SAGE_PREPAYMENT_DETAIL_PARAM_PROFESSOR
};

enum SagePrepaymentDepositColumn
{
    SAGE_PREPAYMENT_DEPOSIT_COL_ID,
    SAGE_PREPAYMENT_DEPOSIT_COL_YEAR,
    SAGE_PREPAYMENT_DEPOSIT_COL_YEAR_RAW,
    SAGE_PREPAYMENT_DEPOSIT_COL_MONTH,
    SAGE_PREPAYMENT_DEPOSIT_COL_MONTH_RAW,
    SAGE_PREPAYMENT_DEPOSIT_COL_DAY,
    SAGE_PREPAYMENT_DEPOSIT_COL_DAY_RAW,
    SAGE_PREPAYMENT_DEPOSIT_COL_SUPPLY,
    SAGE_PREPAYMENT_DEPOSIT_COL_SUPPLY_RAW,
    SAGE_PREPAYMENT_DEPOSIT_COL_TOTAL,
    SAGE_PREPAYMENT_DEPOSIT_COL_TOTAL_RAW,
    SAGE_PREPAYMENT_DEPOSIT_COL_MEMO
};

enum SagePrepaymentSettleColumn
{
    SAGE_PREPAYMENT_SETTLE_COL_ID,
    SAGE_PREPAYMENT_SETTLE_COL_DATE,
    SAGE_PREPAYMENT_SETTLE_COL_ORDER_NO,
    SAGE_PREPAYMENT_SETTLE_COL_ITEM_NAME,
    SAGE_PREPAYMENT_SETTLE_COL_QUANTITY,
    SAGE_PREPAYMENT_SETTLE_COL_QUANTITY_RAW,
    SAGE_PREPAYMENT_SETTLE_COL_UNIT,
    SAGE_PREPAYMENT_SETTLE_COL_UNIT_PRICE,
    SAGE_PREPAYMENT_SETTLE_COL_UNIT_PRICE_RAW,
    SAGE_PREPAYMENT_SETTLE_COL_SUPPLY,
    SAGE_PREPAYMENT_SETTLE_COL_SUPPLY_RAW,
    SAGE_PREPAYMENT_SETTLE_COL_VAT,
    SAGE_PREPAYMENT_SETTLE_COL_VAT_RAW,
    SAGE_PREPAYMENT_SETTLE_COL_TOTAL,
    SAGE_PREPAYMENT_SETTLE_COL_TOTAL_RAW,
    SAGE_PREPAYMENT_SETTLE_COL_MEMO
};

SagePrepaymentNumberDto ReadNumber(sqlite3_stmt* pStatement, int nValueColumn, int nRawColumn) {
    SagePrepaymentNumberDto number;
    number.bHasValue = RepositoryHelper::IsColumnNull(pStatement, nValueColumn) ? FALSE : TRUE;
    number.nValue = sqlite3_column_int64(pStatement, nValueColumn);
    number.strRaw = RepositoryHelper::GetColumnText(pStatement, nRawColumn);
    return number;
}

}

SagePrepaymentRepository::SagePrepaymentRepository(SqlContext* pSqlContext)
    : m_pSqlContext(pSqlContext) {
}

BOOL SagePrepaymentRepository::Prepare(const char* pszSql, sqlite3_stmt*& pStatement, CString& strError) {
    pStatement = NULL;
    if (m_pSqlContext == NULL || !m_pSqlContext->IsOpened()) {
        strError = SAGE_UI_PREPAYMENT_DB_CLOSED;
        return FALSE;
    }
    if (sqlite3_prepare_v2(m_pSqlContext->GetDb(), pszSql, -1, &pStatement, NULL) != SQLITE_OK) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SagePrepaymentRepository::FinishSteps(sqlite3_stmt* pStatement, int nResult, CString& strError) {
    sqlite3_finalize(pStatement);
    if (nResult != SQLITE_DONE) {
        strError = RepositoryHelper::GetLastError(m_pSqlContext->GetDb());
        return FALSE;
    }
    return TRUE;
}

BOOL SagePrepaymentRepository::LoadBalances(std::vector<SagePrepaymentBalanceDto>& arrBalances, CString& strError) {
    arrBalances.clear();
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_PREPAYMENT_SQL_BALANCES, pStatement, strError))
        return FALSE;
    BOOL bBound = RepositoryHelper::BindInt(pStatement, SAGE_PREPAYMENT_BALANCE_PARAM_DEPOSIT_SUM, SAGE_PREPAYMENT_KIND_DEPOSIT, strError)
        && RepositoryHelper::BindInt(pStatement, SAGE_PREPAYMENT_BALANCE_PARAM_SETTLE_SUM, SAGE_PREPAYMENT_KIND_SETTLEMENT, strError)
        && RepositoryHelper::BindInt(pStatement, SAGE_PREPAYMENT_BALANCE_PARAM_DEPOSIT_COUNT, SAGE_PREPAYMENT_KIND_DEPOSIT, strError)
        && RepositoryHelper::BindInt(pStatement, SAGE_PREPAYMENT_BALANCE_PARAM_SETTLE_COUNT, SAGE_PREPAYMENT_KIND_SETTLEMENT, strError);
    if (!bBound) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    int nResult = SQLITE_ROW;
    while ((nResult = sqlite3_step(pStatement)) == SQLITE_ROW) {
        SagePrepaymentBalanceDto balance;
        balance.strCompany = RepositoryHelper::GetColumnText(pStatement, SAGE_PREPAYMENT_BALANCE_COL_COMPANY);
        balance.strProfessor = RepositoryHelper::GetColumnText(pStatement, SAGE_PREPAYMENT_BALANCE_COL_PROFESSOR);
        balance.nDepositTotal = sqlite3_column_int64(pStatement, SAGE_PREPAYMENT_BALANCE_COL_DEPOSIT);
        balance.nSettleTotal = sqlite3_column_int64(pStatement, SAGE_PREPAYMENT_BALANCE_COL_SETTLE);
        balance.nDepositCount = sqlite3_column_int(pStatement, SAGE_PREPAYMENT_BALANCE_COL_DEPOSIT_COUNT);
        balance.nSettleCount = sqlite3_column_int(pStatement, SAGE_PREPAYMENT_BALANCE_COL_SETTLE_COUNT);
        arrBalances.push_back(balance);
    }
    return FinishSteps(pStatement, nResult, strError);
}

BOOL SagePrepaymentRepository::BindCustomer(sqlite3_stmt* pStatement, const CString& strCompany, const CString& strProfessor,
                                            CString& strError) {
    BOOL bBound = RepositoryHelper::BindText(pStatement, SAGE_PREPAYMENT_DETAIL_PARAM_COMPANY, strCompany, strError)
        && RepositoryHelper::BindText(pStatement, SAGE_PREPAYMENT_DETAIL_PARAM_PROFESSOR, strProfessor, strError);
    if (!bBound)
        sqlite3_finalize(pStatement);
    return bBound;
}

BOOL SagePrepaymentRepository::LoadDetail(const CString& strCompany, const CString& strProfessor, SagePrepaymentDetailDto& outDetail,
                                          CString& strError) {
    outDetail = SagePrepaymentDetailDto();
    return LoadDeposits(strCompany, strProfessor, outDetail.arrDeposits, strError)
        && LoadSettles(strCompany, strProfessor, outDetail.arrSettles, strError);
}

BOOL SagePrepaymentRepository::LoadDeposits(const CString& strCompany, const CString& strProfessor,
                                            std::vector<SagePrepaymentDepositDto>& arrDeposits, CString& strError) {
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_PREPAYMENT_SQL_DEPOSITS, pStatement, strError))
        return FALSE;
    if (!RepositoryHelper::BindInt(pStatement, SAGE_PREPAYMENT_DETAIL_PARAM_KIND, SAGE_PREPAYMENT_KIND_DEPOSIT, strError)) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    if (!BindCustomer(pStatement, strCompany, strProfessor, strError))
        return FALSE;
    int nResult = SQLITE_ROW;
    while ((nResult = sqlite3_step(pStatement)) == SQLITE_ROW) {
        SagePrepaymentDepositDto deposit;
        deposit.nId = sqlite3_column_int64(pStatement, SAGE_PREPAYMENT_DEPOSIT_COL_ID);
        deposit.year = ReadNumber(pStatement, SAGE_PREPAYMENT_DEPOSIT_COL_YEAR, SAGE_PREPAYMENT_DEPOSIT_COL_YEAR_RAW);
        deposit.month = ReadNumber(pStatement, SAGE_PREPAYMENT_DEPOSIT_COL_MONTH, SAGE_PREPAYMENT_DEPOSIT_COL_MONTH_RAW);
        deposit.day = ReadNumber(pStatement, SAGE_PREPAYMENT_DEPOSIT_COL_DAY, SAGE_PREPAYMENT_DEPOSIT_COL_DAY_RAW);
        deposit.supply = ReadNumber(pStatement, SAGE_PREPAYMENT_DEPOSIT_COL_SUPPLY, SAGE_PREPAYMENT_DEPOSIT_COL_SUPPLY_RAW);
        deposit.total = ReadNumber(pStatement, SAGE_PREPAYMENT_DEPOSIT_COL_TOTAL, SAGE_PREPAYMENT_DEPOSIT_COL_TOTAL_RAW);
        deposit.strMemo = RepositoryHelper::GetColumnText(pStatement, SAGE_PREPAYMENT_DEPOSIT_COL_MEMO);
        arrDeposits.push_back(deposit);
    }
    return FinishSteps(pStatement, nResult, strError);
}

BOOL SagePrepaymentRepository::LoadSettles(const CString& strCompany, const CString& strProfessor,
                                           std::vector<SagePrepaymentSettleDto>& arrSettles, CString& strError) {
    sqlite3_stmt* pStatement = NULL;
    if (!Prepare(SAGE_PREPAYMENT_SQL_SETTLES, pStatement, strError))
        return FALSE;
    if (!RepositoryHelper::BindInt(pStatement, SAGE_PREPAYMENT_DETAIL_PARAM_KIND, SAGE_PREPAYMENT_KIND_SETTLEMENT, strError)) {
        sqlite3_finalize(pStatement);
        return FALSE;
    }
    if (!BindCustomer(pStatement, strCompany, strProfessor, strError))
        return FALSE;
    int nResult = SQLITE_ROW;
    while ((nResult = sqlite3_step(pStatement)) == SQLITE_ROW) {
        SagePrepaymentSettleDto settle;
        settle.nId = sqlite3_column_int64(pStatement, SAGE_PREPAYMENT_SETTLE_COL_ID);
        settle.strSettleDate = RepositoryHelper::GetColumnText(pStatement, SAGE_PREPAYMENT_SETTLE_COL_DATE);
        settle.strOrderNo = RepositoryHelper::GetColumnText(pStatement, SAGE_PREPAYMENT_SETTLE_COL_ORDER_NO);
        settle.strItemName = RepositoryHelper::GetColumnText(pStatement, SAGE_PREPAYMENT_SETTLE_COL_ITEM_NAME);
        settle.quantity = ReadNumber(pStatement, SAGE_PREPAYMENT_SETTLE_COL_QUANTITY, SAGE_PREPAYMENT_SETTLE_COL_QUANTITY_RAW);
        settle.strUnit = RepositoryHelper::GetColumnText(pStatement, SAGE_PREPAYMENT_SETTLE_COL_UNIT);
        settle.unitPrice = ReadNumber(pStatement, SAGE_PREPAYMENT_SETTLE_COL_UNIT_PRICE, SAGE_PREPAYMENT_SETTLE_COL_UNIT_PRICE_RAW);
        settle.supply = ReadNumber(pStatement, SAGE_PREPAYMENT_SETTLE_COL_SUPPLY, SAGE_PREPAYMENT_SETTLE_COL_SUPPLY_RAW);
        settle.vat = ReadNumber(pStatement, SAGE_PREPAYMENT_SETTLE_COL_VAT, SAGE_PREPAYMENT_SETTLE_COL_VAT_RAW);
        settle.total = ReadNumber(pStatement, SAGE_PREPAYMENT_SETTLE_COL_TOTAL, SAGE_PREPAYMENT_SETTLE_COL_TOTAL_RAW);
        settle.strMemo = RepositoryHelper::GetColumnText(pStatement, SAGE_PREPAYMENT_SETTLE_COL_MEMO);
        arrSettles.push_back(settle);
    }
    return FinishSteps(pStatement, nResult, strError);
}
