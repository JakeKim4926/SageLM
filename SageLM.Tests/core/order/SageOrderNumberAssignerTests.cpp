#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/order/SageOrderNumberAssigner.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

SageOrderConfirmRowDto MakeRow(__int64 nId, int nStatus, LPCWSTR pszDate, LPCWSTR pszCompany, LPCWSTR pszProfessor,
                               LPCWSTR pszOrderNo) {
    SageOrderConfirmRowDto row;
    row.nId = nId;
    row.nStatus = nStatus;
    row.strOrderDate = pszDate;
    row.strCompany = pszCompany;
    row.strProfessor = pszProfessor;
    row.strOrderNo = pszOrderNo;
    return row;
}

class FakeOrderStore : public ISageOrderStore
{
public:
    std::vector<SageOrderConfirmRowDto> arrRows;
    std::vector<CString> arrExistingNos;
    std::vector<__int64> arrConfirmedIds;
    std::vector<SageOrderNumberAssignmentDto> arrSavedAssignments;

    virtual BOOL LoadOrderNumbers(const CString& strNumberHead, std::vector<CString>& arrOrderNos, CString& strError) {
        UNREFERENCED_PARAMETER(strError);
        arrOrderNos.clear();
        for (const CString& strOrderNo : arrExistingNos) {
            if (strOrderNo.Left(strNumberHead.GetLength()) == strNumberHead)
                arrOrderNos.push_back(strOrderNo);
        }
        return TRUE;
    }
    virtual BOOL FindExistingOrderNumbers(const std::vector<CString>& arrOrderNos, std::vector<CString>& arrExisting,
                                          CString& strError) {
        UNREFERENCED_PARAMETER(arrOrderNos);
        UNREFERENCED_PARAMETER(arrExisting);
        UNREFERENCED_PARAMETER(strError);
        return TRUE;
    }
    virtual BOOL SaveOrderRecords(const std::vector<SageLedgerRecord>& arrRecords, CString& strError) {
        UNREFERENCED_PARAMETER(arrRecords);
        UNREFERENCED_PARAMETER(strError);
        return TRUE;
    }
    virtual BOOL LoadPriceItems(std::vector<SageOrderPriceItemDto>& arrItems, CString& strError) {
        UNREFERENCED_PARAMETER(arrItems);
        UNREFERENCED_PARAMETER(strError);
        return TRUE;
    }
    virtual BOOL LoadConfirmRows(const std::vector<__int64>& arrIds, std::vector<SageOrderConfirmRowDto>& arrLoaded,
                                 CString& strError) {
        UNREFERENCED_PARAMETER(arrIds);
        UNREFERENCED_PARAMETER(strError);
        arrLoaded = arrRows;
        return TRUE;
    }
    virtual BOOL ConfirmOrders(const std::vector<__int64>& arrIds, const std::vector<SageOrderNumberAssignmentDto>& arrAssignments,
                               CString& strError) {
        UNREFERENCED_PARAMETER(strError);
        arrConfirmedIds = arrIds;
        arrSavedAssignments = arrAssignments;
        return TRUE;
    }
};

}

TEST_CLASS(SageOrderNumberAssignerTests) {
public:
    TEST_METHOD(Assign_R_QT_5_SameDateCustomerSharesOneSerial) {
        std::vector<SageOrderConfirmRowDto> arrRows;
        arrRows.push_back(MakeRow(12, SAGE_ORDER_STATUS_QUOTE, L"2026-09-04", L"고려대", L"김교수", L""));
        arrRows.push_back(MakeRow(10, SAGE_ORDER_STATUS_QUOTE, L"2026-09-04", L"고려대", L"김교수", L""));
        arrRows.push_back(MakeRow(11, SAGE_ORDER_STATUS_QUOTE, L"2026-09-04", L"고려대", L"박교수", L""));
        std::map<CString, std::set<CString> > mapUsed;
        mapUsed[L"260904"].insert(L"A");
        std::vector<SageOrderNumberAssignmentDto> arrAssignments;
        int nNoDateCount = -1;
        SageOrderNumberAssigner::Assign(arrRows, mapUsed, arrAssignments, nNoDateCount);
        Assert::AreEqual(0, nNoDateCount);
        Assert::AreEqual(static_cast<size_t>(3), arrAssignments.size());
        Assert::AreEqual(static_cast<__int64>(10), arrAssignments[0].nId);
        Assert::AreEqual(L"LM260904B-01", static_cast<LPCWSTR>(arrAssignments[0].strOrderNo));
        Assert::AreEqual(static_cast<__int64>(12), arrAssignments[1].nId);
        Assert::AreEqual(L"LM260904B-02", static_cast<LPCWSTR>(arrAssignments[1].strOrderNo));
        Assert::AreEqual(static_cast<__int64>(11), arrAssignments[2].nId);
        Assert::AreEqual(L"LM260904C-01", static_cast<LPCWSTR>(arrAssignments[2].strOrderNo));
    }

    TEST_METHOD(Assign_R_QT_5_OnlyQuoteRowsWithoutNumber) {
        std::vector<SageOrderConfirmRowDto> arrRows;
        arrRows.push_back(MakeRow(1, SAGE_ORDER_STATUS_CONFIRMED, L"2026-09-04", L"고려대", L"김교수", L""));
        arrRows.push_back(MakeRow(2, SAGE_ORDER_STATUS_QUOTE, L"2026-09-04", L"고려대", L"김교수", L"LM260904A-01"));
        arrRows.push_back(MakeRow(3, SAGE_ORDER_STATUS_QUOTE, L"2026-09-04", L"고려대", L"김교수", L" "));
        std::map<CString, std::set<CString> > mapUsed;
        std::vector<SageOrderNumberAssignmentDto> arrAssignments;
        int nNoDateCount = 0;
        SageOrderNumberAssigner::Assign(arrRows, mapUsed, arrAssignments, nNoDateCount);
        Assert::AreEqual(static_cast<size_t>(1), arrAssignments.size());
        Assert::AreEqual(static_cast<__int64>(3), arrAssignments[0].nId);
        Assert::AreEqual(L"LM260904A-01", static_cast<LPCWSTR>(arrAssignments[0].strOrderNo));
    }

    TEST_METHOD(Assign_R_QT_5_RowWithoutDateIsCountedNotNumbered) {
        std::vector<SageOrderConfirmRowDto> arrRows;
        arrRows.push_back(MakeRow(1, SAGE_ORDER_STATUS_QUOTE, L"", L"고려대", L"김교수", L""));
        arrRows.push_back(MakeRow(2, SAGE_ORDER_STATUS_QUOTE, L"2026-10-01", L"서울대", L"이교수", L""));
        std::map<CString, std::set<CString> > mapUsed;
        std::vector<SageOrderNumberAssignmentDto> arrAssignments;
        int nNoDateCount = 0;
        SageOrderNumberAssigner::Assign(arrRows, mapUsed, arrAssignments, nNoDateCount);
        Assert::AreEqual(1, nNoDateCount);
        Assert::AreEqual(static_cast<size_t>(1), arrAssignments.size());
        Assert::AreEqual(L"LM261001A-01", static_cast<LPCWSTR>(arrAssignments[0].strOrderNo));
    }

    TEST_METHOD(Confirm_R_QT_5_ReadsUsedNumbersAndConfirmsAllIds) {
        FakeOrderStore store;
        store.arrRows.push_back(MakeRow(5, SAGE_ORDER_STATUS_QUOTE, L"2026-09-04", L"고려대", L"김교수", L""));
        store.arrRows.push_back(MakeRow(6, SAGE_ORDER_STATUS_CONFIRMED, L"2026-09-04", L"고려대", L"김교수", L""));
        store.arrExistingNos.push_back(L"LM260904A-01");
        store.arrExistingNos.push_back(L"LM260904B-01");
        std::vector<__int64> arrIds;
        arrIds.push_back(5);
        arrIds.push_back(6);
        SageOrderConfirmOutcomeDto outcome;
        CString strError;
        Assert::IsTrue(SageOrderNumberAssigner::Confirm(store, arrIds, outcome, strError) == TRUE);
        Assert::AreEqual(1, outcome.nNumberedCount);
        Assert::AreEqual(0, outcome.nNoDateCount);
        Assert::AreEqual(static_cast<size_t>(2), store.arrConfirmedIds.size());
        Assert::AreEqual(static_cast<size_t>(1), store.arrSavedAssignments.size());
        Assert::AreEqual(L"LM260904C-01", static_cast<LPCWSTR>(store.arrSavedAssignments[0].strOrderNo));
    }
};

}
