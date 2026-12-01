#pragma once

enum SageCellKind
{
    SAGE_CELL_BLANK,
    SAGE_CELL_NUMBER,
    SAGE_CELL_TEXT,
    SAGE_CELL_ERROR
};

struct SageImportCell
{
    SageImportCell() {
        nKind = SAGE_CELL_BLANK;
    }

    SageImportCell(SageCellKind nCellKind, const CString& strCellText) {
        nKind = nCellKind;
        strText = strCellText;
    }

    SageCellKind nKind;
    CString strText;
};

struct SageImportRow
{
    SageImportRow() {
        nSourceRow = 0;
    }

    int nSourceRow;
    std::vector<SageImportCell> arrCells;
};

struct SageSheetReadRequest
{
    CString strSheetName;
    int nFirstRow;
    int nColumnCount;
};

struct SageImportComment
{
    SageImportComment() {
        nSheetIndex = 0;
        nRow = 0;
        nColumn = 0;
    }

    int nSheetIndex;
    int nRow;
    int nColumn;
    CString strText;
};

struct SageWorkbookContent
{
    std::vector<std::vector<SageImportRow>> arrSheetRows;
    std::vector<SageImportComment> arrComments;
};

enum SageFieldType
{
    SAGE_FIELD_TEXT,
    SAGE_FIELD_NAME,
    SAGE_FIELD_MONEY,
    SAGE_FIELD_INTEGER,
    SAGE_FIELD_DATE
};

struct SageImportColumnSpec
{
    int nSourceColumn;
    SageFieldType nType;
};

struct SageFieldValue
{
    SageFieldValue() {
        bHasValue = FALSE;
        nNumber = 0;
    }

    BOOL bHasValue;
    __int64 nNumber;
    CString strText;
    CString strRaw;
};

struct SageImportRecord
{
    SageImportRecord() {
        nSourceRow = 0;
        nKind = 0;
        nReceived = 0;
    }

    int nSourceRow;
    int nKind;
    int nReceived;
    std::vector<SageFieldValue> arrFields;
};

struct SagePriceRecord
{
    SagePriceRecord() {
        bHasSalePrice = FALSE;
        nSalePrice = 0;
        bHasCostPrice = FALSE;
        nCostPrice = 0;
    }

    CString strItemName;
    BOOL bHasSalePrice;
    __int64 nSalePrice;
    BOOL bHasCostPrice;
    __int64 nCostPrice;
};

struct SageLedgerImportData
{
    std::vector<SageImportRecord> arrOrderItems;
    std::vector<SageImportRecord> arrPrepayments;
    std::vector<SagePriceRecord> arrPriceItems;
    std::vector<SageImportComment> arrComments;
};

struct SageSheetImportCount
{
    SageSheetImportCount() {
        nRead = 0;
        nInserted = 0;
        nSkipped = 0;
        nSkippedEmpty = 0;
        nSkippedResidue = 0;
        nSkippedOther = 0;
        nPreservedCells = 0;
    }

    int nRead;
    int nInserted;
    int nSkipped;
    int nSkippedEmpty;
    int nSkippedResidue;
    int nSkippedOther;
    int nPreservedCells;
};

struct SageImportSummary
{
    SageImportSummary() {
        nUniqueItems = 0;
        nPriceItems = 0;
        nCellMemos = 0;
        nReadMilliseconds = 0;
        nWriteMilliseconds = 0;
    }

    SageSheetImportCount ledger;
    SageSheetImportCount prepayment;
    int nUniqueItems;
    int nPriceItems;
    int nCellMemos;
    __int64 nReadMilliseconds;
    __int64 nWriteMilliseconds;
};
