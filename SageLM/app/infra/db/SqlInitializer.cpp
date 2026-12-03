#include "pch.h"
#include "app/infra/db/SqlInitializer.h"

namespace {

const LPCTSTR g_arrCreateStatements[] = {
    _T("CREATE TABLE IF NOT EXISTS SageOrderItem (")
    _T("id INTEGER PRIMARY KEY, ")
    _T("source_row INTEGER NOT NULL, ")
    _T("status INTEGER NOT NULL, ")
    _T("received INTEGER NOT NULL, ")
    _T("order_date TEXT, ")
    _T("order_date_raw TEXT, ")
    _T("company TEXT, ")
    _T("professor TEXT, ")
    _T("order_no TEXT, ")
    _T("item_name TEXT, ")
    _T("quantity INTEGER, ")
    _T("quantity_raw TEXT, ")
    _T("unit TEXT, ")
    _T("unit_price INTEGER, ")
    _T("unit_price_raw TEXT, ")
    _T("supply_amount INTEGER, ")
    _T("supply_amount_raw TEXT, ")
    _T("vat INTEGER, ")
    _T("vat_raw TEXT, ")
    _T("total INTEGER, ")
    _T("total_raw TEXT, ")
    _T("prepaid_year INTEGER, ")
    _T("prepaid_year_raw TEXT, ")
    _T("prepaid_month INTEGER, ")
    _T("prepaid_month_raw TEXT, ")
    _T("prepaid_day INTEGER, ")
    _T("prepaid_day_raw TEXT, ")
    _T("invoice_year INTEGER, ")
    _T("invoice_year_raw TEXT, ")
    _T("invoice_month INTEGER, ")
    _T("invoice_month_raw TEXT, ")
    _T("invoice_day INTEGER, ")
    _T("invoice_day_raw TEXT, ")
    _T("invoice_issuer TEXT, ")
    _T("prepay_settlement TEXT, ")
    _T("collection TEXT, ")
    _T("collection_date TEXT, ")
    _T("payment_method TEXT, ")
    _T("purchase_quantity INTEGER, ")
    _T("purchase_quantity_raw TEXT, ")
    _T("unit_cost INTEGER, ")
    _T("unit_cost_raw TEXT, ")
    _T("cost_amount INTEGER, ")
    _T("cost_amount_raw TEXT, ")
    _T("category TEXT, ")
    _T("purchase_invoice_date TEXT, ")
    _T("purchase_invoice_date_raw TEXT, ")
    _T("supplier TEXT, ")
    _T("purchase_order_date TEXT, ")
    _T("purchase_order_date_raw TEXT, ")
    _T("receiving_note TEXT, ")
    _T("memo TEXT")
    _T(");"),
    _T("CREATE TABLE IF NOT EXISTS SagePrepayment (")
    _T("id INTEGER PRIMARY KEY, ")
    _T("source_row INTEGER NOT NULL, ")
    _T("kind INTEGER NOT NULL, ")
    _T("company TEXT, ")
    _T("professor TEXT, ")
    _T("order_no TEXT, ")
    _T("item_name TEXT, ")
    _T("quantity INTEGER, ")
    _T("quantity_raw TEXT, ")
    _T("unit TEXT, ")
    _T("unit_price INTEGER, ")
    _T("unit_price_raw TEXT, ")
    _T("settle_supply_amount INTEGER, ")
    _T("settle_supply_amount_raw TEXT, ")
    _T("settle_vat INTEGER, ")
    _T("settle_vat_raw TEXT, ")
    _T("settle_total INTEGER, ")
    _T("settle_total_raw TEXT, ")
    _T("deposit_year INTEGER, ")
    _T("deposit_year_raw TEXT, ")
    _T("deposit_month INTEGER, ")
    _T("deposit_month_raw TEXT, ")
    _T("deposit_day INTEGER, ")
    _T("deposit_day_raw TEXT, ")
    _T("deposit_supply_amount INTEGER, ")
    _T("deposit_supply_amount_raw TEXT, ")
    _T("deposit_total INTEGER, ")
    _T("deposit_total_raw TEXT, ")
    _T("balance INTEGER, ")
    _T("balance_raw TEXT, ")
    _T("settle_date TEXT, ")
    _T("memo TEXT")
    _T(");"),
    _T("CREATE TABLE IF NOT EXISTS SagePriceItem (")
    _T("id INTEGER PRIMARY KEY, ")
    _T("item_name TEXT NOT NULL UNIQUE, ")
    _T("sale_price INTEGER, ")
    _T("cost_price INTEGER, ")
    _T("in_stock INTEGER, ")
    _T("lead_time TEXT, ")
    _T("stock_expected_date TEXT")
    _T(");"),
    _T("CREATE TABLE IF NOT EXISTS SageCellMemo (")
    _T("id INTEGER PRIMARY KEY, ")
    _T("sheet INTEGER NOT NULL, ")
    _T("source_row INTEGER NOT NULL, ")
    _T("source_column INTEGER NOT NULL, ")
    _T("memo_text TEXT NOT NULL")
    _T(");"),
    _T("CREATE TABLE IF NOT EXISTS SageCompany (")
    _T("id INTEGER PRIMARY KEY, ")
    _T("ledger_name TEXT NOT NULL UNIQUE, ")
    _T("formal_name TEXT, ")
    _T("file_short_name TEXT")
    _T(");"),
    _T("CREATE TABLE IF NOT EXISTS SageCustomer (")
    _T("id INTEGER PRIMARY KEY, ")
    _T("company_id INTEGER NOT NULL REFERENCES SageCompany(id) ON DELETE CASCADE, ")
    _T("professor TEXT NOT NULL, ")
    _T("split_rule_enabled INTEGER NOT NULL DEFAULT 0, ")
    _T("UNIQUE (company_id, professor)")
    _T(");"),
    _T("CREATE TABLE IF NOT EXISTS SageIssuedDocument (")
    _T("id INTEGER PRIMARY KEY, ")
    _T("doc_type INTEGER NOT NULL, ")
    _T("issue_date TEXT NOT NULL, ")
    _T("company TEXT NOT NULL, ")
    _T("professor TEXT, ")
    _T("total INTEGER NOT NULL, ")
    _T("file_path TEXT, ")
    _T("created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP")
    _T(");"),
    _T("CREATE TABLE IF NOT EXISTS SageIssuedDocumentItem (")
    _T("id INTEGER PRIMARY KEY, ")
    _T("document_id INTEGER NOT NULL REFERENCES SageIssuedDocument(id) ON DELETE CASCADE, ")
    _T("order_item_id INTEGER REFERENCES SageOrderItem(id) ON DELETE SET NULL, ")
    _T("order_no TEXT, ")
    _T("quantity INTEGER NOT NULL")
    _T(");"),
    _T("CREATE INDEX IF NOT EXISTS IX_SageOrderItem_OrderNo ON SageOrderItem (order_no);"),
    _T("CREATE INDEX IF NOT EXISTS IX_SageOrderItem_ItemName ON SageOrderItem (item_name);"),
    _T("CREATE INDEX IF NOT EXISTS IX_SageOrderItem_OrderDate ON SageOrderItem (order_date);"),
    _T("CREATE INDEX IF NOT EXISTS IX_SageOrderItem_Customer ON SageOrderItem (company, professor);"),
    _T("CREATE INDEX IF NOT EXISTS IX_SagePrepayment_Customer ON SagePrepayment (company, professor);"),
    _T("CREATE INDEX IF NOT EXISTS IX_SageCellMemo_Source ON SageCellMemo (sheet, source_row);"),
    _T("CREATE INDEX IF NOT EXISTS IX_SageIssuedDocumentItem_Document ON SageIssuedDocumentItem (document_id);"),
    _T("CREATE INDEX IF NOT EXISTS IX_SageIssuedDocumentItem_OrderItem ON SageIssuedDocumentItem (order_item_id);")
};

constexpr int SQL_CREATE_STATEMENT_COUNT = sizeof(g_arrCreateStatements) / sizeof(g_arrCreateStatements[0]);

const TCHAR* const g_arrTrimNameStatements[] = {
    _T("UPDATE SageOrderItem SET company = NULLIF(trim(company, ' ' || char(9) || char(10) || char(13)), '') WHERE company <> trim(company, ' ' || char(9) || char(10) || char(13));"),
    _T("UPDATE SageOrderItem SET professor = NULLIF(trim(professor, ' ' || char(9) || char(10) || char(13)), '') WHERE professor <> trim(professor, ' ' || char(9) || char(10) || char(13));"),
    _T("UPDATE SagePrepayment SET company = NULLIF(trim(company, ' ' || char(9) || char(10) || char(13)), '') WHERE company <> trim(company, ' ' || char(9) || char(10) || char(13));"),
    _T("UPDATE SagePrepayment SET professor = NULLIF(trim(professor, ' ' || char(9) || char(10) || char(13)), '') WHERE professor <> trim(professor, ' ' || char(9) || char(10) || char(13));"),
    _T("UPDATE SageIssuedDocument SET company = trim(company, ' ' || char(9) || char(10) || char(13)) WHERE company <> trim(company, ' ' || char(9) || char(10) || char(13));"),
    _T("UPDATE SageIssuedDocument SET professor = NULLIF(trim(professor, ' ' || char(9) || char(10) || char(13)), '') WHERE professor <> trim(professor, ' ' || char(9) || char(10) || char(13));")
};

constexpr int SQL_TRIM_NAME_STATEMENT_COUNT = sizeof(g_arrTrimNameStatements) / sizeof(g_arrTrimNameStatements[0]);

const TCHAR* const g_arrDefaultSplitRuleStatements[] = {
    _T("INSERT INTO SageCompany (ledger_name) VALUES ('고대구로병원') ON CONFLICT(ledger_name) DO NOTHING;"),
    _T("INSERT INTO SageCustomer (company_id, professor, split_rule_enabled) ")
    _T("SELECT id, '최은서', 1 FROM SageCompany WHERE ledger_name = '고대구로병원' ")
    _T("ON CONFLICT(company_id, professor) DO NOTHING;")
};

constexpr int SQL_DEFAULT_SPLIT_RULE_STATEMENT_COUNT = sizeof(g_arrDefaultSplitRuleStatements) / sizeof(g_arrDefaultSplitRuleStatements[0]);

}

SqlInitializer::SqlInitializer(SqlContext* pSqlContext) {
    m_pSqlContext = pSqlContext;
}

SqlInitializer::~SqlInitializer() {}

BOOL SqlInitializer::Initialize(CString& strError) {
    CString strRollbackError;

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

    if (CreateTables(strError) == FALSE || TrimCustomerNames(strError) == FALSE || SeedDefaultSplitRules(strError) == FALSE) {
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }

    if (m_pSqlContext->Commit(strError) == FALSE) {
        m_pSqlContext->Rollback(strRollbackError);
        return FALSE;
    }

    return TRUE;
}

BOOL SqlInitializer::CreateTables(CString& strError) {
    for (int i = 0; i < SQL_CREATE_STATEMENT_COUNT; ++i) {
        if (m_pSqlContext->Execute(g_arrCreateStatements[i], strError) == FALSE) {
            return FALSE;
        }
    }

    return TRUE;
}

BOOL SqlInitializer::TrimCustomerNames(CString& strError) {
    for (int i = 0; i < SQL_TRIM_NAME_STATEMENT_COUNT; ++i) {
        if (m_pSqlContext->Execute(g_arrTrimNameStatements[i], strError) == FALSE)
            return FALSE;
    }
    return TRUE;
}

BOOL SqlInitializer::SeedDefaultSplitRules(CString& strError) {
    for (int i = 0; i < SQL_DEFAULT_SPLIT_RULE_STATEMENT_COUNT; ++i) {
        if (m_pSqlContext->Execute(g_arrDefaultSplitRuleStatements[i], strError) == FALSE)
            return FALSE;
    }
    return TRUE;
}
