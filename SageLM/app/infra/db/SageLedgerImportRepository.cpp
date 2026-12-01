#include "pch.h"
#include "app/infra/db/SageLedgerImportRepository.h"
#include "app/infra/db/RepositoryHelper.h"
#include "app/core/import/SageLedgerImportSpec.h"
#include "app/core/import/SageImportDefine.h"

namespace {

constexpr LPCWSTR SAGE_SQL_HAS_LEDGER_DATA =
    L"SELECT EXISTS (SELECT 1 FROM SageOrderItem) "
    L"OR EXISTS (SELECT 1 FROM SagePrepayment) "
    L"OR EXISTS (SELECT 1 FROM SagePriceItem) "
    L"OR EXISTS (SELECT 1 FROM SageCellMemo);";

const LPCWSTR g_arrDeleteStatements[] = {
    L"DELETE FROM SageCellMemo;",
    L"DELETE FROM SagePriceItem;",
    L"DELETE FROM SagePrepayment;",
    L"DELETE FROM SageOrderItem;"
};

constexpr int SAGE_SQL_DELETE_STATEMENT_COUNT = sizeof(g_arrDeleteStatements) / sizeof(g_arrDeleteStatements[0]);

constexpr LPCWSTR SAGE_SQL_INSERT_ORDER_ITEM =
    L"INSERT INTO SageOrderItem ("
    L"source_row, status, received, order_date, order_date_raw, company, "
    L"professor, order_no, item_name, quantity, quantity_raw, unit, "
    L"unit_price, unit_price_raw, supply_amount, supply_amount_raw, vat, vat_raw, "
    L"total, total_raw, prepaid_year, prepaid_year_raw, prepaid_month, prepaid_month_raw, "
    L"prepaid_day, prepaid_day_raw, invoice_year, invoice_year_raw, invoice_month, invoice_month_raw, "
    L"invoice_day, invoice_day_raw, invoice_issuer, prepay_settlement, collection, collection_date, "
    L"payment_method, purchase_quantity, purchase_quantity_raw, unit_cost, unit_cost_raw, cost_amount, "
    L"cost_amount_raw, category, purchase_invoice_date, purchase_invoice_date_raw, supplier, purchase_order_date, "
    L"purchase_order_date_raw, receiving_note, memo) "
    L"VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";

constexpr LPCWSTR SAGE_SQL_INSERT_PREPAYMENT =
    L"INSERT INTO SagePrepayment ("
    L"source_row, kind, company, professor, order_no, item_name, "
    L"quantity, quantity_raw, unit, unit_price, unit_price_raw, settle_supply_amount, "
    L"settle_supply_amount_raw, settle_vat, settle_vat_raw, settle_total, settle_total_raw, deposit_year, "
    L"deposit_year_raw, deposit_month, deposit_month_raw, deposit_day, deposit_day_raw, deposit_supply_amount, "
    L"deposit_supply_amount_raw, deposit_total, deposit_total_raw, balance, balance_raw, settle_date, "
    L"memo) "
    L"VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";

constexpr LPCWSTR SAGE_SQL_INSERT_PRICE_ITEM =
    L"INSERT INTO SagePriceItem (item_name, sale_price, cost_price) VALUES (?, ?, ?);";

constexpr LPCWSTR SAGE_SQL_INSERT_CELL_MEMO =
    L"INSERT INTO SageCellMemo (sheet, source_row, source_column, memo_text) VALUES (?, ?, ?, ?);";

constexpr int SAGE_SQL_FIRST_BIND_INDEX = 1;
constexpr int SAGE_SQL_FIRST_COLUMN = 0;
constexpr int SAGE_SQL_WHOLE_STRING = -1;

typedef const SageImportColumnSpec& (*SageColumnSpecGetter)(int nIndex);

class SageSqlStatement
{
public:
    SageSqlStatement()
        : m_pStatement(NULL) {
    }

    ~SageSqlStatement() {
        if (m_pStatement != NULL)
            sqlite3_finalize(m_pStatement);
    }

private:
    SageSqlStatement(const SageSqlStatement& rhs);
    SageSqlStatement& operator=(const SageSqlStatement& rhs);

public:
    BOOL Prepare(sqlite3* pDb, LPCWSTR pszSql, CString& strError) {
        if (sqlite3_prepare16_v2(pDb, pszSql, SAGE_SQL_WHOLE_STRING, &m_pStatement, NULL) != SQLITE_OK) {
            strError = RepositoryHelper::GetLastError(pDb);
            return FALSE;
        }
        return TRUE;
    }

    sqlite3_stmt* Get() const {
        return m_pStatement;
    }

    BOOL StepDone(sqlite3* pDb, CString& strError) {
        if (sqlite3_step(m_pStatement) != SQLITE_DONE) {
            strError = RepositoryHelper::GetLastError(pDb);
            return FALSE;
        }
        sqlite3_reset(m_pStatement);
        sqlite3_clear_bindings(m_pStatement);
        return TRUE;
    }

private:
    sqlite3_stmt* m_pStatement;
};

BOOL BindOptionalText(sqlite3_stmt* pStatement, int nIndex, BOOL bHasValue, const CString& strValue, CString& strError) {
    if (!bHasValue)
        return RepositoryHelper::BindNull(pStatement, nIndex, strError);
    return RepositoryHelper::BindText(pStatement, nIndex, strValue, strError);
}

BOOL BindOptionalInt64(sqlite3_stmt* pStatement, int nIndex, BOOL bHasValue, __int64 nValue, CString& strError) {
    if (!bHasValue)
        return RepositoryHelper::BindNull(pStatement, nIndex, strError);
    return RepositoryHelper::BindInt64(pStatement, nIndex, nValue, strError);
}

BOOL BindRecordFields(
    sqlite3_stmt* pStatement,
    int nFirstIndex,
    const SageImportRecord& record,
    int nColumnCount,
    SageColumnSpecGetter pfnGetColumn,
    CString& strError) {
    int nIndex = nFirstIndex;
    for (int i = 0; i < nColumnCount; ++i) {
        const SageFieldValue& value = record.arrFields[i];
        SageFieldType nType = pfnGetColumn(i).nType;
        BOOL bBound = (nType == SAGE_FIELD_MONEY || nType == SAGE_FIELD_INTEGER)
            ? BindOptionalInt64(pStatement, nIndex++, value.bHasValue, value.nNumber, strError)
            : BindOptionalText(pStatement, nIndex++, value.bHasValue, value.strText, strError);
        if (!bBound)
            return FALSE;
        if (nType == SAGE_FIELD_TEXT || nType == SAGE_FIELD_NAME)
            continue;
        if (!BindOptionalText(pStatement, nIndex++, !value.strRaw.IsEmpty(), value.strRaw, strError))
            return FALSE;
    }
    return TRUE;
}

BOOL InsertRecords(
    sqlite3* pDb,
    LPCWSTR pszSql,
    const std::vector<SageImportRecord>& arrRecords,
    BOOL bWithReceived,
    int nColumnCount,
    SageColumnSpecGetter pfnGetColumn,
    CString& strError) {
    SageSqlStatement statement;
    if (!statement.Prepare(pDb, pszSql, strError))
        return FALSE;

    for (size_t i = 0; i < arrRecords.size(); ++i) {
        const SageImportRecord& record = arrRecords[i];
        if (static_cast<int>(record.arrFields.size()) != nColumnCount) {
            strError = SAGE_UI_LEDGER_IMPORT_FIELD_MISMATCH;
            return FALSE;
        }

        int nIndex = SAGE_SQL_FIRST_BIND_INDEX;
        if (!RepositoryHelper::BindInt(statement.Get(), nIndex++, record.nSourceRow, strError) ||
            !RepositoryHelper::BindInt(statement.Get(), nIndex++, record.nKind, strError))
            return FALSE;
        if (bWithReceived && !RepositoryHelper::BindInt(statement.Get(), nIndex++, record.nReceived, strError))
            return FALSE;
        if (!BindRecordFields(statement.Get(), nIndex, record, nColumnCount, pfnGetColumn, strError) ||
            !statement.StepDone(pDb, strError))
            return FALSE;
    }
    return TRUE;
}

}

SageLedgerImportRepository::SageLedgerImportRepository(SqlContext* pSqlContext)
    : m_pSqlContext(pSqlContext) {
}

BOOL SageLedgerImportRepository::HasLedgerData(BOOL& bHasData, CString& strError) {
    bHasData = FALSE;
    SageSqlStatement statement;
    sqlite3* pDb = m_pSqlContext->GetDb();
    if (!statement.Prepare(pDb, SAGE_SQL_HAS_LEDGER_DATA, strError))
        return FALSE;
    if (sqlite3_step(statement.Get()) != SQLITE_ROW) {
        strError = RepositoryHelper::GetLastError(pDb);
        return FALSE;
    }
    bHasData = sqlite3_column_int(statement.Get(), SAGE_SQL_FIRST_COLUMN) != 0;
    return TRUE;
}

BOOL SageLedgerImportRepository::ReplaceLedgerData(const SageLedgerImportData& data, CString& strError) {
    if (!m_pSqlContext->BeginTransaction(strError))
        return FALSE;

    if (!WriteLedgerData(data, strError)) {
        CString strRollbackError;
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }

    if (!m_pSqlContext->Commit(strError)) {
        CString strRollbackError;
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }
    return TRUE;
}

BOOL SageLedgerImportRepository::WriteLedgerData(const SageLedgerImportData& data, CString& strError) {
    for (int i = 0; i < SAGE_SQL_DELETE_STATEMENT_COUNT; ++i) {
        if (!m_pSqlContext->Execute(g_arrDeleteStatements[i], strError))
            return FALSE;
    }
    return InsertOrderItems(data.arrOrderItems, strError)
        && InsertPrepayments(data.arrPrepayments, strError)
        && InsertPriceItems(data.arrPriceItems, strError)
        && InsertCellMemos(data.arrComments, strError);
}

BOOL SageLedgerImportRepository::InsertOrderItems(const std::vector<SageImportRecord>& arrRecords, CString& strError) {
    return InsertRecords(
        m_pSqlContext->GetDb(),
        SAGE_SQL_INSERT_ORDER_ITEM,
        arrRecords,
        TRUE,
        SageLedgerImportSpec::GetOrderItemColumnCount(),
        SageLedgerImportSpec::GetOrderItemColumn,
        strError);
}

BOOL SageLedgerImportRepository::InsertPrepayments(const std::vector<SageImportRecord>& arrRecords, CString& strError) {
    return InsertRecords(
        m_pSqlContext->GetDb(),
        SAGE_SQL_INSERT_PREPAYMENT,
        arrRecords,
        FALSE,
        SageLedgerImportSpec::GetPrepaymentColumnCount(),
        SageLedgerImportSpec::GetPrepaymentColumn,
        strError);
}

BOOL SageLedgerImportRepository::InsertPriceItems(const std::vector<SagePriceRecord>& arrItems, CString& strError) {
    sqlite3* pDb = m_pSqlContext->GetDb();
    SageSqlStatement statement;
    if (!statement.Prepare(pDb, SAGE_SQL_INSERT_PRICE_ITEM, strError))
        return FALSE;

    for (size_t i = 0; i < arrItems.size(); ++i) {
        const SagePriceRecord& item = arrItems[i];
        int nIndex = SAGE_SQL_FIRST_BIND_INDEX;
        if (!RepositoryHelper::BindText(statement.Get(), nIndex++, item.strItemName, strError) ||
            !BindOptionalInt64(statement.Get(), nIndex++, item.bHasSalePrice, item.nSalePrice, strError) ||
            !BindOptionalInt64(statement.Get(), nIndex++, item.bHasCostPrice, item.nCostPrice, strError) ||
            !statement.StepDone(pDb, strError))
            return FALSE;
    }
    return TRUE;
}

BOOL SageLedgerImportRepository::InsertCellMemos(const std::vector<SageImportComment>& arrComments, CString& strError) {
    sqlite3* pDb = m_pSqlContext->GetDb();
    SageSqlStatement statement;
    if (!statement.Prepare(pDb, SAGE_SQL_INSERT_CELL_MEMO, strError))
        return FALSE;

    for (size_t i = 0; i < arrComments.size(); ++i) {
        const SageImportComment& comment = arrComments[i];
        int nIndex = SAGE_SQL_FIRST_BIND_INDEX;
        if (!RepositoryHelper::BindInt(statement.Get(), nIndex++, comment.nSheetIndex, strError) ||
            !RepositoryHelper::BindInt(statement.Get(), nIndex++, comment.nRow, strError) ||
            !RepositoryHelper::BindInt(statement.Get(), nIndex++, comment.nColumn, strError) ||
            !RepositoryHelper::BindText(statement.Get(), nIndex++, comment.strText, strError) ||
            !statement.StepDone(pDb, strError))
            return FALSE;
    }
    return TRUE;
}
