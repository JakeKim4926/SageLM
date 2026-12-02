#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/ledger/SageLedgerStatusUpdate.h"
#include "app/core/import/SageImportDefine.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

const int TEST_NOT_CALLED = -1;

class FakeLedgerStore : public ISageLedgerStore
{
public:
    FakeLedgerStore() {
        m_nStatus = TEST_NOT_CALLED;
        m_nReceived = TEST_NOT_CALLED;
    }

    virtual BOOL QueryIds(const SageLedgerFilter&, const SageLedgerSort&, std::vector<__int64>&, CString&) { return TRUE; }
    virtual BOOL QuerySummary(const SageLedgerFilter&, SageLedgerSummary&, CString&) { return TRUE; }
    virtual BOOL LoadRecords(const std::vector<__int64>&, std::vector<SageLedgerRecord>&, CString&) { return TRUE; }
    virtual BOOL LoadCustomerOptions(const CString&, SageLedgerCustomerOptions&, CString&) { return TRUE; }

    virtual BOOL UpdateStatus(const std::vector<__int64>& arrIds, int nStatus, CString&) {
        m_arrIds = arrIds;
        m_nStatus = nStatus;
        return TRUE;
    }

    virtual BOOL UpdateReceived(const std::vector<__int64>& arrIds, int nReceived, CString&) {
        m_arrIds = arrIds;
        m_nReceived = nReceived;
        return TRUE;
    }

    virtual BOOL LoadEditOptions(SageLedgerEditOptions&, CString&) { return TRUE; }
    virtual BOOL SaveRecord(const SageLedgerRecord&, __int64&, CString&) { return TRUE; }
    virtual BOOL DeleteRecords(const std::vector<__int64>& arrIds, CString&) {
        m_arrDeletedIds = arrIds;
        return TRUE;
    }

    std::vector<__int64> m_arrIds;
    std::vector<__int64> m_arrDeletedIds;
    int m_nStatus;
    int m_nReceived;
};

std::vector<__int64> MakeIds() {
    std::vector<__int64> arrIds;
    arrIds.push_back(7);
    arrIds.push_back(3);
    return arrIds;
}

}

TEST_CLASS(SageLedgerStatusUpdateTests) {
public:
    TEST_METHOD(Apply_R_RC_2_ReceivesSelectedIds) {
        FakeLedgerStore store;
        CString strError;
        Assert::IsTrue(SageLedgerStatusUpdate::Apply(store, SAGE_LEDGER_UPDATE_RECEIVE, MakeIds(), strError) == TRUE);
        Assert::AreEqual(SAGE_ORDER_RECEIVED_YES, store.m_nReceived);
        Assert::AreEqual(TEST_NOT_CALLED, store.m_nStatus);
        Assert::AreEqual(static_cast<size_t>(2), store.m_arrIds.size());
    }

    TEST_METHOD(Apply_R_RC_3_UnreceivesSelectedIds) {
        FakeLedgerStore store;
        CString strError;
        SageLedgerStatusUpdate::Apply(store, SAGE_LEDGER_UPDATE_UNRECEIVE, MakeIds(), strError);
        Assert::AreEqual(SAGE_ORDER_RECEIVED_NO, store.m_nReceived);
    }

    TEST_METHOD(Apply_R_QT_4_ConfirmAndBackToQuote) {
        FakeLedgerStore store;
        CString strError;
        SageLedgerStatusUpdate::Apply(store, SAGE_LEDGER_UPDATE_CONFIRM, MakeIds(), strError);
        Assert::AreEqual(SAGE_ORDER_STATUS_CONFIRMED, store.m_nStatus);
        SageLedgerStatusUpdate::Apply(store, SAGE_LEDGER_UPDATE_QUOTE, MakeIds(), strError);
        Assert::AreEqual(SAGE_ORDER_STATUS_QUOTE, store.m_nStatus);
        Assert::AreEqual(TEST_NOT_CALLED, store.m_nReceived);
    }

    TEST_METHOD(Apply_EmptySelection_WritesNothing) {
        FakeLedgerStore store;
        CString strError;
        Assert::IsTrue(SageLedgerStatusUpdate::Apply(store, SAGE_LEDGER_UPDATE_CONFIRM, std::vector<__int64>(), strError) == TRUE);
        Assert::AreEqual(TEST_NOT_CALLED, store.m_nStatus);
    }

    TEST_METHOD(Apply_R_LV_5_DeletesSelectedIds) {
        FakeLedgerStore store;
        CString strError;
        Assert::IsTrue(SageLedgerStatusUpdate::Apply(store, SAGE_LEDGER_UPDATE_DELETE, MakeIds(), strError) == TRUE);
        Assert::AreEqual(static_cast<size_t>(2), store.m_arrDeletedIds.size());
        Assert::AreEqual(TEST_NOT_CALLED, store.m_nStatus);
    }

    TEST_METHOD(NeedsConfirmation_R_QT_4_R_LV_5_ConfirmAndDelete) {
        Assert::IsTrue(SageLedgerStatusUpdate::NeedsConfirmation(SAGE_LEDGER_UPDATE_CONFIRM) == TRUE);
        Assert::IsTrue(SageLedgerStatusUpdate::NeedsConfirmation(SAGE_LEDGER_UPDATE_DELETE) == TRUE);
        Assert::IsFalse(SageLedgerStatusUpdate::NeedsConfirmation(SAGE_LEDGER_UPDATE_QUOTE) == TRUE);
        Assert::IsFalse(SageLedgerStatusUpdate::NeedsConfirmation(SAGE_LEDGER_UPDATE_RECEIVE) == TRUE);
        Assert::IsFalse(SageLedgerStatusUpdate::NeedsConfirmation(SAGE_LEDGER_UPDATE_UNRECEIVE) == TRUE);
    }
};

}
