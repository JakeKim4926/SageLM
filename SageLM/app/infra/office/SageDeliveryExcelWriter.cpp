#include "pch.h"
#include "app/infra/office/SageDeliveryExcelWriter.h"
#include "app/infra/office/SageComObject.h"
#include "app/infra/office/SageExcelApp.h"
#include "app/infra/office/SageOfficeDefine.h"
#include "app/infra/file/SageFileUtils.h"
#include "app/core/delivery/SageDeliveryPlanner.h"
#include "app/core/ledger/SageLedgerFormatter.h"

namespace {

constexpr LPCWSTR SAGE_DELIVERY_TEMPLATE_RELATIVE_PATH = L"templates\\delivery_note.xls";
constexpr int SAGE_DELIVERY_SHEET_ROWS_PER_PAGE = 51;
constexpr int SAGE_DELIVERY_SHEET_FIRST_ROW = 1;
constexpr int SAGE_DELIVERY_ROW_DATE = 5;
constexpr int SAGE_DELIVERY_ROW_RECIPIENT = 6;
constexpr int SAGE_DELIVERY_ROW_AMOUNT = 8;
constexpr int SAGE_DELIVERY_ROW_FIRST_ITEM = 12;
constexpr int SAGE_DELIVERY_ROW_SUPPLY = 43;
constexpr int SAGE_DELIVERY_ROW_TAX = 44;
constexpr int SAGE_DELIVERY_ROW_TOTAL = 45;
constexpr int SAGE_DELIVERY_FIRST_SHEET = 1;
constexpr int SAGE_DELIVERY_SINGLE_ARG_COUNT = 1;
constexpr int SAGE_DELIVERY_DATE_FIELD_COUNT = 3;
constexpr LPCWSTR SAGE_DELIVERY_COL_NUMBER = L"A";
constexpr LPCWSTR SAGE_DELIVERY_COL_ORDER_NO = L"B";
constexpr LPCWSTR SAGE_DELIVERY_COL_ITEM_NAME = L"C";
constexpr LPCWSTR SAGE_DELIVERY_COL_QUANTITY = L"D";
constexpr LPCWSTR SAGE_DELIVERY_COL_UNIT = L"E";
constexpr LPCWSTR SAGE_DELIVERY_COL_UNIT_PRICE = L"F";
constexpr LPCWSTR SAGE_DELIVERY_COL_AMOUNT = L"G";
constexpr LPCWSTR SAGE_DELIVERY_ROWS_FORMAT = L"%d:%d";
constexpr LPCWSTR SAGE_DELIVERY_RANGE_FORMAT = L"%s%d:%s%d";
constexpr LPCWSTR SAGE_DELIVERY_DATE_PARSE_FORMAT = L"%d-%d-%d";
constexpr LPCWSTR SAGE_DELIVERY_DATE_TEXT_FORMAT = L"서 기   %d   년  %02d 월  %02d 일";
constexpr LPCWSTR SAGE_DELIVERY_RECIPIENT_FORMAT = L"%s %s 교수님 귀하";
constexpr LPCWSTR SAGE_DELIVERY_AMOUNT_FORMAT = L"일        금  : \\  %s--   원정";

int GetPageTopRow(int nPageIndex) {
    return nPageIndex * SAGE_DELIVERY_SHEET_ROWS_PER_PAGE;
}

CString BuildDateText(const CString& strDate) {
    int nYear = 0;
    int nMonth = 0;
    int nDay = 0;
    if (swscanf_s(strDate, SAGE_DELIVERY_DATE_PARSE_FORMAT, &nYear, &nMonth, &nDay) != SAGE_DELIVERY_DATE_FIELD_COUNT)
        return strDate;
    CString strText;
    strText.Format(SAGE_DELIVERY_DATE_TEXT_FORMAT, nYear, nMonth, nDay);
    return strText;
}

}

BOOL SageDeliveryExcelWriter::WriteDeliveryFile(const SageDeliveryFileDto& file, const CString& strOutputPath,
                                                CString& strError) {
    CString strTemplatePath;
    if (!FindTemplatePath(strTemplatePath, strError))
        return FALSE;
    if (FileExists(strOutputPath)) {
        strError.Format(SAGE_UI_DELIVERY_FILE_EXISTS_FORMAT, static_cast<LPCWSTR>(strOutputPath));
        return FALSE;
    }

    HRESULT hr = ::CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) {
        strError.Format(SAGE_UI_COM_INIT_FAILED_FORMAT, static_cast<unsigned int>(hr));
        return FALSE;
    }

    BOOL bResult = FALSE;
    {
        SageComObject excel;
        if (excel.CreateFromProgId(SAGE_EXCEL_PROG_ID, strError)) {
            SageExcelApp::ApplyQuietMode(excel);
            bResult = WriteWithExcel(excel, file, strTemplatePath, strOutputPath, strError);
            SageExcelApp::QuitExcel(excel);
        }
    }

    ::CoUninitialize();
    return bResult;
}

BOOL SageDeliveryExcelWriter::FindTemplatePath(CString& strTemplatePath, CString& strError) const {
    CString strDirectory;
    if (!GetExecutableDirectory(strDirectory)) {
        strError = SAGE_UI_DELIVERY_PATH_FAILED;
        return FALSE;
    }
    strTemplatePath = CombinePath(strDirectory, SAGE_DELIVERY_TEMPLATE_RELATIVE_PATH);
    if (!FileExists(strTemplatePath)) {
        strError.Format(SAGE_UI_DELIVERY_TEMPLATE_MISSING_FORMAT, static_cast<LPCWSTR>(strTemplatePath));
        return FALSE;
    }
    return TRUE;
}

BOOL SageDeliveryExcelWriter::WriteWithExcel(SageComObject& excel, const SageDeliveryFileDto& file,
                                             const CString& strTemplatePath, const CString& strOutputPath,
                                             CString& strError) const {
    SageComObject workbook;
    if (!SageExcelApp::OpenWorkbook(excel, strTemplatePath, workbook, strError))
        return FALSE;

    SageComObject worksheets;
    SageComObject sheet;
    VARIANT indexArg;
    ::VariantInit(&indexArg);
    indexArg.vt = VT_I4;
    indexArg.lVal = SAGE_DELIVERY_FIRST_SHEET;
    BOOL bResult = workbook.GetChild(SAGE_EXCEL_PROP_WORKSHEETS, NULL, 0, worksheets, strError)
        && worksheets.GetChild(SAGE_EXCEL_PROP_ITEM, &indexArg, SAGE_DELIVERY_SINGLE_ARG_COUNT, sheet, strError)
        && WriteSheet(sheet, file, strError)
        && SageExcelApp::SaveWorkbookAsXls(workbook, strOutputPath, strError);
    SageExcelApp::CloseWorkbook(workbook);
    return bResult;
}

BOOL SageDeliveryExcelWriter::WriteSheet(SageComObject& sheet, const SageDeliveryFileDto& file,
                                         CString& strError) const {
    int nPageCount = 0;
    for (const SageDeliveryBlockDto& block : file.m_arrBlocks)
        nPageCount += SageDeliveryPlanner::CountPages(block);
    if (!KeepItemRowHeight(sheet, strError))
        return FALSE;
    for (int nPage = 1; nPage < nPageCount; ++nPage) {
        if (!CopyPageLayout(sheet, nPage, strError) || !AddPageBreak(sheet, nPage, strError))
            return FALSE;
    }

    int nPageIndex = 0;
    for (const SageDeliveryBlockDto& block : file.m_arrBlocks) {
        int nBlockPages = SageDeliveryPlanner::CountPages(block);
        for (int nBlockPage = 0; nBlockPage < nBlockPages; ++nBlockPage) {
            if (!WritePage(sheet, nPageIndex, file.m_strCompany, block, nBlockPage, strError))
                return FALSE;
            ++nPageIndex;
        }
    }
    return TRUE;
}

BOOL SageDeliveryExcelWriter::KeepItemRowHeight(SageComObject& sheet, CString& strError) const {
    CString strItemNames;
    strItemNames.Format(SAGE_DELIVERY_RANGE_FORMAT, SAGE_DELIVERY_COL_ITEM_NAME, SAGE_DELIVERY_ROW_FIRST_ITEM,
                        SAGE_DELIVERY_COL_ITEM_NAME, SAGE_DELIVERY_ROW_FIRST_ITEM + SAGE_DELIVERY_LINES_PER_PAGE - 1);
    SageComObject range;
    if (!SageExcelApp::GetRange(sheet, strItemNames, range, strError))
        return FALSE;
    return range.PutBool(SAGE_EXCEL_PROP_WRAP_TEXT, FALSE, strError);
}

BOOL SageDeliveryExcelWriter::CopyPageLayout(SageComObject& sheet, int nPageIndex, CString& strError) const {
    CString strSourceRows;
    strSourceRows.Format(SAGE_DELIVERY_ROWS_FORMAT, SAGE_DELIVERY_SHEET_FIRST_ROW, SAGE_DELIVERY_SHEET_ROWS_PER_PAGE);
    SageComObject source;
    SageComObject destination;
    if (!SageExcelApp::GetRange(sheet, strSourceRows, source, strError) ||
        !SageExcelApp::GetRange(sheet, SageExcelApp::BuildCellAddress(SAGE_DELIVERY_COL_NUMBER, GetPageTopRow(nPageIndex) + SAGE_DELIVERY_SHEET_FIRST_ROW),
                                destination, strError))
        return FALSE;

    VARIANT destinationArg;
    destination.CopyToVariant(destinationArg);
    VARIANT result;
    ::VariantInit(&result);
    BOOL bCopied = source.CallMethod(SAGE_EXCEL_METHOD_COPY, &destinationArg, SAGE_DELIVERY_SINGLE_ARG_COUNT, result, strError);
    ::VariantClear(&result);
    ::VariantClear(&destinationArg);
    return bCopied;
}

BOOL SageDeliveryExcelWriter::AddPageBreak(SageComObject& sheet, int nPageIndex, CString& strError) const {
    SageComObject pageBreaks;
    SageComObject before;
    if (!sheet.GetChild(SAGE_EXCEL_PROP_H_PAGE_BREAKS, NULL, 0, pageBreaks, strError) ||
        !SageExcelApp::GetRange(sheet, SageExcelApp::BuildCellAddress(SAGE_DELIVERY_COL_NUMBER, GetPageTopRow(nPageIndex) + SAGE_DELIVERY_SHEET_FIRST_ROW),
                                before, strError))
        return FALSE;

    VARIANT beforeArg;
    before.CopyToVariant(beforeArg);
    VARIANT result;
    ::VariantInit(&result);
    BOOL bAdded = pageBreaks.CallMethod(SAGE_EXCEL_METHOD_ADD, &beforeArg, SAGE_DELIVERY_SINGLE_ARG_COUNT, result, strError);
    ::VariantClear(&result);
    ::VariantClear(&beforeArg);
    return bAdded;
}

BOOL SageDeliveryExcelWriter::WritePage(SageComObject& sheet, int nPageIndex, const CString& strCompany,
                                        const SageDeliveryBlockDto& block, int nBlockPage, CString& strError) const {
    int nTopRow = GetPageTopRow(nPageIndex);
    CString strRecipient;
    strRecipient.Format(SAGE_DELIVERY_RECIPIENT_FORMAT, static_cast<LPCWSTR>(strCompany),
                        static_cast<LPCWSTR>(block.m_strProfessor));
    CString strAmount;
    strAmount.Format(SAGE_DELIVERY_AMOUNT_FORMAT,
                     static_cast<LPCWSTR>(SageLedgerFormatter::FormatMoney(SageDeliveryPlanner::CalcBlockTotal(block))));
    if (!SageExcelApp::PutText(sheet, SAGE_DELIVERY_COL_NUMBER, nTopRow + SAGE_DELIVERY_ROW_DATE, BuildDateText(block.m_strDate), strError) ||
        !SageExcelApp::PutText(sheet, SAGE_DELIVERY_COL_NUMBER, nTopRow + SAGE_DELIVERY_ROW_RECIPIENT, strRecipient, strError) ||
        !SageExcelApp::PutText(sheet, SAGE_DELIVERY_COL_NUMBER, nTopRow + SAGE_DELIVERY_ROW_AMOUNT, strAmount, strError))
        return FALSE;

    SageDeliveryPageRangeDto range = SageDeliveryPlanner::GetPageRange(block, nBlockPage);
    for (int i = 0; i < range.m_nLineCount; ++i) {
        int nLine = range.m_nFirstLine + i;
        if (!WriteItemRow(sheet, nTopRow + SAGE_DELIVERY_ROW_FIRST_ITEM + i, nLine + 1, block.m_arrItems[nLine], strError))
            return FALSE;
    }
    if (!range.m_bLastPage)
        return TRUE;
    return WriteTotals(sheet, nTopRow, block, strError);
}

BOOL SageDeliveryExcelWriter::WriteItemRow(SageComObject& sheet, int nRow, int nNumber, const SageDeliveryItemDto& item,
                                           CString& strError) const {
    if (!SageExcelApp::PutNumber(sheet, SAGE_DELIVERY_COL_NUMBER, nRow, nNumber, strError) ||
        !SageExcelApp::PutText(sheet, SAGE_DELIVERY_COL_ORDER_NO, nRow, item.m_strOrderNo, strError) ||
        !SageExcelApp::PutText(sheet, SAGE_DELIVERY_COL_ITEM_NAME, nRow, item.m_strItemName, strError) ||
        !SageExcelApp::PutNumber(sheet, SAGE_DELIVERY_COL_QUANTITY, nRow, item.m_nQuantity, strError) ||
        !SageExcelApp::PutText(sheet, SAGE_DELIVERY_COL_UNIT, nRow, item.m_strUnit, strError))
        return FALSE;
    if (!item.m_bHasUnitPrice)
        return TRUE;
    return SageExcelApp::PutMoney(sheet, SAGE_DELIVERY_COL_UNIT_PRICE, nRow, item.m_nUnitPrice, strError)
        && SageExcelApp::PutMoney(sheet, SAGE_DELIVERY_COL_AMOUNT, nRow, SageDeliveryPlanner::CalcLineSupply(item), strError);
}

BOOL SageDeliveryExcelWriter::WriteTotals(SageComObject& sheet, int nTopRow, const SageDeliveryBlockDto& block,
                                          CString& strError) const {
    return SageExcelApp::PutMoney(sheet, SAGE_DELIVERY_COL_AMOUNT, nTopRow + SAGE_DELIVERY_ROW_SUPPLY,
                    SageDeliveryPlanner::CalcBlockSupply(block), strError)
        && SageExcelApp::PutMoney(sheet, SAGE_DELIVERY_COL_AMOUNT, nTopRow + SAGE_DELIVERY_ROW_TAX,
                    SageDeliveryPlanner::CalcBlockTax(block), strError)
        && SageExcelApp::PutMoney(sheet, SAGE_DELIVERY_COL_AMOUNT, nTopRow + SAGE_DELIVERY_ROW_TOTAL,
                    SageDeliveryPlanner::CalcBlockTotal(block), strError);
}
