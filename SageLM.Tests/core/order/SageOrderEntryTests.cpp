#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/order/SageOrderEntry.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

SageOrderHeaderDto MakeHeader() {
    SageOrderHeaderDto header;
    header.strCompany = L"고대구로병원";
    header.strProfessor = L"박지훈";
    header.strOrderDate = L"2026-09-04";
    header.strPrefix = L"LM260904A";
    header.strMemo = L"메일 9/4 — 급하지 않음";
    header.nStatus = SAGE_ORDER_STATUS_QUOTE;
    return header;
}

SageOrderLineDto MakeLine(LPCWSTR pszName, LPCWSTR pszQuantity, LPCWSTR pszPrice, LPCWSTR pszCost) {
    SageOrderLineDto line;
    line.strItemName = pszName;
    line.strQuantity = pszQuantity;
    line.strUnit = L"ea";
    line.strUnitPrice = pszPrice;
    line.strUnitCost = pszCost;
    return line;
}

}

TEST_CLASS(SageOrderEntryTests) {
public:
    TEST_METHOD(RenumberLines_R_OR_4_KeepsEditedNumbers) {
        std::vector<SageOrderLineDto> arrLines(3);
        arrLines[1].strOrderNo = L"LM260904Z-09";
        arrLines[1].bOrderNoEdited = TRUE;
        SageOrderEntry::RenumberLines(L"LM260904A", arrLines);
        Assert::AreEqual(L"LM260904A-01", static_cast<LPCWSTR>(arrLines[0].strOrderNo));
        Assert::AreEqual(L"LM260904Z-09", static_cast<LPCWSTR>(arrLines[1].strOrderNo));
        Assert::AreEqual(L"LM260904A-03", static_cast<LPCWSTR>(arrLines[2].strOrderNo));
    }

    TEST_METHOD(BuildRecord_R_OR_5_R_OR_6_CopiesMemoAndPurchaseQuantity) {
        SageOrderLineDto line = MakeLine(L"RNeasy Mini Kit", L"2", L"640,000", L"512,000");
        line.strOrderNo = L"LM260904A-01";
        SageLedgerRecord record = SageOrderEntry::BuildRecord(MakeHeader(), line);
        Assert::AreEqual(SAGE_ORDER_STATUS_QUOTE, record.nStatus);
        Assert::AreEqual(SAGE_ORDER_RECEIVED_NO, record.nReceived);
        Assert::AreEqual(L"메일 9/4 — 급하지 않음", static_cast<LPCWSTR>(record.arrFields[SAGE_LEDGER_VIEW_COL_MEMO].strText));
        Assert::AreEqual(L"2026-09-04", static_cast<LPCWSTR>(record.arrFields[SAGE_LEDGER_VIEW_COL_ORDER_DATE].strText));
        Assert::AreEqual(2LL, record.arrFields[SAGE_LEDGER_VIEW_COL_PURCHASE_QUANTITY].nNumber);
        Assert::AreEqual(WonToMoney(1280000), record.arrFields[SAGE_LEDGER_VIEW_COL_SUPPLY].nNumber);
        Assert::AreEqual(WonToMoney(1024000), record.arrFields[SAGE_LEDGER_VIEW_COL_COST_AMOUNT].nNumber);
    }

    TEST_METHOD(BuildRecord_R_OR_6_NoCostLeavesPurchaseQuantityEmpty) {
        SageLedgerRecord record = SageOrderEntry::BuildRecord(MakeHeader(), MakeLine(L"DMEM", L"6", L"21,000", L""));
        Assert::IsFalse(record.arrFields[SAGE_LEDGER_VIEW_COL_PURCHASE_QUANTITY].bHasValue == TRUE);
        Assert::IsFalse(record.arrFields[SAGE_LEDGER_VIEW_COL_COST_AMOUNT].bHasValue == TRUE);
    }

    TEST_METHOD(Validate_R_OR_7_ReportsMissingAndInvalidFields) {
        SageOrderHeaderDto header = MakeHeader();
        header.strCompany = L" ";
        std::vector<SageOrderLineDto> arrLines;
        arrLines.push_back(MakeLine(L"A", L"1", L"100", L""));
        arrLines.push_back(MakeLine(L"B", L"", L"100", L""));
        arrLines.push_back(MakeLine(L"", L"2박스", L"1.234", L""));
        arrLines.push_back(SageOrderLineDto());
        SageOrderEntry::RenumberLines(header.strPrefix, arrLines);
        std::vector<SageOrderIssueDto> arrIssues;
        SageOrderEntry::Validate(header, arrLines, arrIssues);
        Assert::AreEqual(static_cast<size_t>(5), arrIssues.size());
        Assert::AreEqual(L"상호 빈 칸", static_cast<LPCWSTR>(arrIssues[0].strText));
        Assert::AreEqual(L"2행 수량 빈 칸", static_cast<LPCWSTR>(arrIssues[1].strText));
        Assert::AreEqual(L"3행 품목명 빈 칸", static_cast<LPCWSTR>(arrIssues[2].strText));
        Assert::AreEqual(L"3행 수량에 숫자가 아닌 값", static_cast<LPCWSTR>(arrIssues[3].strText));
        Assert::AreEqual(L"3행 판매 단가에 숫자가 아닌 값", static_cast<LPCWSTR>(arrIssues[4].strText));
    }

    TEST_METHOD(Validate_R_OR_7_RepeatedOrderNumber) {
        std::vector<SageOrderLineDto> arrLines;
        arrLines.push_back(MakeLine(L"A", L"1", L"100", L""));
        arrLines.push_back(MakeLine(L"B", L"1", L"100", L""));
        arrLines[0].strOrderNo = L"LM260904A-01";
        arrLines[1].strOrderNo = L"LM260904A-01";
        std::vector<SageOrderIssueDto> arrIssues;
        SageOrderEntry::Validate(MakeHeader(), arrLines, arrIssues);
        Assert::AreEqual(static_cast<size_t>(1), arrIssues.size());
        Assert::AreEqual(1, arrIssues[0].nLine);
    }

    TEST_METHOD(AddExistingOrderNoIssues_R_OR_7_AndSummary) {
        std::vector<SageOrderLineDto> arrLines;
        arrLines.push_back(MakeLine(L"A", L"1", L"100", L""));
        arrLines.push_back(MakeLine(L"B", L"1", L"100", L""));
        SageOrderEntry::RenumberLines(L"LM260904A", arrLines);
        std::vector<SageOrderIssueDto> arrIssues;
        SageOrderEntry::Validate(MakeHeader(), arrLines, arrIssues);
        std::vector<CString> arrExisting(1, CString(L"LM260904A-02"));
        SageOrderEntry::AddExistingOrderNoIssues(arrLines, arrExisting, arrIssues);
        Assert::AreEqual(L"1건을 고쳐야 저장됩니다 — 2행 수주번호가 원장에 이미 있음",
                         static_cast<LPCWSTR>(SageOrderEntry::BuildIssueSummary(arrIssues)));
    }

    TEST_METHOD(CalcTotals_R_CA_SkipsBlankLines) {
        std::vector<SageOrderLineDto> arrLines;
        arrLines.push_back(MakeLine(L"A", L"3", L"17,181.5", L""));
        arrLines.push_back(SageOrderLineDto());
        arrLines.push_back(MakeLine(L"B", L"1", L"1,000", L""));
        SageOrderTotalsDto totals = SageOrderEntry::CalcTotals(arrLines);
        Assert::AreEqual(2, totals.nLineCount);
        Assert::AreEqual(5254450LL, totals.nSupply);
        Assert::AreEqual(515445LL + WonToMoney(100), totals.nTax);
        Assert::AreEqual(totals.nSupply + totals.nTax, totals.nTotal);
    }

    TEST_METHOD(BuildRecords_SkipsBlankLines) {
        std::vector<SageOrderLineDto> arrLines;
        arrLines.push_back(SageOrderLineDto());
        arrLines.push_back(MakeLine(L"A", L"1", L"100", L""));
        std::vector<SageLedgerRecord> arrRecords;
        SageOrderEntry::BuildRecords(MakeHeader(), arrLines, arrRecords);
        Assert::AreEqual(static_cast<size_t>(1), arrRecords.size());
    }
};

}
