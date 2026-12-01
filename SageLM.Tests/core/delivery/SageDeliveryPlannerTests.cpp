#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/delivery/SageDeliveryPlanner.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

const LPCWSTR TEST_DATE = L"2026-12-01";

SageDeliveryItemDto MakeItem(LPCWSTR pszCompany, LPCWSTR pszProfessor, LPCWSTR pszOrderNo,
                             LONGLONG nUnitPriceWon, int nQuantity) {
    SageDeliveryItemDto item;
    item.m_strCompany = pszCompany;
    item.m_strProfessor = pszProfessor;
    item.m_strOrderNo = pszOrderNo;
    item.m_nUnitPrice = WonToMoney(nUnitPriceWon);
    item.m_bHasUnitPrice = TRUE;
    item.m_nQuantity = nQuantity;
    return item;
}

SageDeliveryBlockDto MakeBlock(int nLineCount) {
    SageDeliveryBlockDto block;
    for (int i = 0; i < nLineCount; ++i)
        block.m_arrItems.push_back(MakeItem(L"A", L"P", L"N", 1000, 1));
    return block;
}

}

TEST_CLASS(SageDeliveryPlannerTests) {
public:
    TEST_METHOD(BuildFiles_R_DN_2_OneFilePerCompanyOneBlockPerProfessor) {
        std::vector<SageDeliveryItemDto> arrItems;
        arrItems.push_back(MakeItem(L"고대구로병원", L"박지훈", L"N1", 1000, 1));
        arrItems.push_back(MakeItem(L"고려대", L"이수연", L"N2", 1000, 1));
        arrItems.push_back(MakeItem(L"고대구로병원", L"정하은", L"N3", 1000, 1));
        arrItems.push_back(MakeItem(L"고대구로병원", L"박지훈", L"N4", 1000, 1));

        std::vector<SageDeliveryFileDto> arrFiles;
        SageDeliveryPlanner::BuildFiles(arrItems, TEST_DATE, arrFiles);

        Assert::AreEqual(static_cast<size_t>(2), arrFiles.size());
        Assert::AreEqual(L"고대구로병원", static_cast<LPCWSTR>(arrFiles[0].m_strCompany));
        Assert::AreEqual(L"고려대", static_cast<LPCWSTR>(arrFiles[1].m_strCompany));
        Assert::AreEqual(static_cast<size_t>(2), arrFiles[0].m_arrBlocks.size());
        Assert::AreEqual(L"박지훈", static_cast<LPCWSTR>(arrFiles[0].m_arrBlocks[0].m_strProfessor));
        Assert::AreEqual(L"정하은", static_cast<LPCWSTR>(arrFiles[0].m_arrBlocks[1].m_strProfessor));
        Assert::AreEqual(static_cast<size_t>(2), arrFiles[0].m_arrBlocks[0].m_arrItems.size());
        Assert::AreEqual(L"N1", static_cast<LPCWSTR>(arrFiles[0].m_arrBlocks[0].m_arrItems[0].m_strOrderNo));
        Assert::AreEqual(L"N4", static_cast<LPCWSTR>(arrFiles[0].m_arrBlocks[0].m_arrItems[1].m_strOrderNo));
        Assert::AreEqual(static_cast<size_t>(1), arrFiles[1].m_arrBlocks.size());
    }

    TEST_METHOD(BuildFiles_R_DN_7_EveryBlockStartsWithDefaultDate) {
        std::vector<SageDeliveryItemDto> arrItems;
        arrItems.push_back(MakeItem(L"고려대", L"이수연", L"N1", 1000, 1));
        arrItems.push_back(MakeItem(L"고려대", L"김민수", L"N2", 1000, 1));

        std::vector<SageDeliveryFileDto> arrFiles;
        SageDeliveryPlanner::BuildFiles(arrItems, TEST_DATE, arrFiles);

        for (const SageDeliveryBlockDto& block : arrFiles[0].m_arrBlocks)
            Assert::AreEqual(TEST_DATE, static_cast<LPCWSTR>(block.m_strDate));
    }

    TEST_METHOD(BuildFiles_EmptySelection_NoFiles) {
        std::vector<SageDeliveryItemDto> arrItems;
        std::vector<SageDeliveryFileDto> arrFiles;
        SageDeliveryPlanner::BuildFiles(arrItems, TEST_DATE, arrFiles);
        Assert::IsTrue(arrFiles.empty());
    }

    TEST_METHOD(CountPages_R_DN_5_ContinuesAfter31Lines) {
        Assert::AreEqual(1, SageDeliveryPlanner::CountPages(MakeBlock(1)));
        Assert::AreEqual(1, SageDeliveryPlanner::CountPages(MakeBlock(31)));
        Assert::AreEqual(2, SageDeliveryPlanner::CountPages(MakeBlock(32)));
        Assert::AreEqual(2, SageDeliveryPlanner::CountPages(MakeBlock(62)));
        Assert::AreEqual(3, SageDeliveryPlanner::CountPages(MakeBlock(63)));
    }

    TEST_METHOD(GetPageRange_R_DN_5_OnlyLastPageCarriesTotals) {
        SageDeliveryBlockDto block = MakeBlock(33);

        SageDeliveryPageRangeDto first = SageDeliveryPlanner::GetPageRange(block, 0);
        Assert::AreEqual(0, first.m_nFirstLine);
        Assert::AreEqual(31, first.m_nLineCount);
        Assert::IsFalse(first.m_bLastPage == TRUE);

        SageDeliveryPageRangeDto last = SageDeliveryPlanner::GetPageRange(block, 1);
        Assert::AreEqual(31, last.m_nFirstLine);
        Assert::AreEqual(2, last.m_nLineCount);
        Assert::IsTrue(last.m_bLastPage == TRUE);
    }

    TEST_METHOD(GetPageRange_SinglePage_IsLastPage) {
        SageDeliveryPageRangeDto range = SageDeliveryPlanner::GetPageRange(MakeBlock(5), 0);
        Assert::AreEqual(5, range.m_nLineCount);
        Assert::IsTrue(range.m_bLastPage == TRUE);
    }

    TEST_METHOD(CalcBlockTotal_R_DN_9_UsesAppRoundedTax) {
        SageDeliveryBlockDto block;
        block.m_arrItems.push_back(MakeItem(L"A", L"P", L"N1", 12345, 3));
        block.m_arrItems.push_back(MakeItem(L"A", L"P", L"N2", 500, 2));

        Assert::AreEqual(WonToMoney(38035), SageDeliveryPlanner::CalcBlockSupply(block));
        Assert::AreEqual(380350LL, SageDeliveryPlanner::CalcBlockTax(block));
        Assert::AreEqual(4183850LL, SageDeliveryPlanner::CalcBlockTotal(block));
    }

    TEST_METHOD(CalcBlockTotal_R_DN_5_SumsEveryPage) {
        SageDeliveryBlockDto block = MakeBlock(40);
        Assert::AreEqual(WonToMoney(40000), SageDeliveryPlanner::CalcBlockSupply(block));
        Assert::AreEqual(WonToMoney(44000), SageDeliveryPlanner::CalcBlockTotal(block));
    }

    TEST_METHOD(BuildFileName_R_DN_8_CompanyAndCreatedDate) {
        Assert::AreEqual(L"고대구로병원 납품서 (2026-12-01).xls",
                         static_cast<LPCWSTR>(SageDeliveryPlanner::BuildFileName(L"고대구로병원", TEST_DATE)));
    }

    TEST_METHOD(IsValidDate_R_DN_7_AcceptsRealDatesOnly) {
        Assert::IsTrue(SageDeliveryPlanner::IsValidDate(L"2026-12-01") == TRUE);
        Assert::IsTrue(SageDeliveryPlanner::IsValidDate(L"2028-02-29") == TRUE);
        Assert::IsFalse(SageDeliveryPlanner::IsValidDate(L"2026-02-29") == TRUE);
        Assert::IsFalse(SageDeliveryPlanner::IsValidDate(L"2026-13-01") == TRUE);
        Assert::IsFalse(SageDeliveryPlanner::IsValidDate(L"2026-1-01") == TRUE);
        Assert::IsFalse(SageDeliveryPlanner::IsValidDate(L"2026/12/01") == TRUE);
        Assert::IsFalse(SageDeliveryPlanner::IsValidDate(L"") == TRUE);
    }

    TEST_METHOD(CollectNotices_R_DN_1_CountsMixedRows) {
        std::vector<SageDeliveryItemDto> arrItems;
        arrItems.push_back(MakeItem(L"A", L"P", L"N1", 1000, 1));
        SageDeliveryItemDto quote = MakeItem(L"A", L"P", L"N2", 1000, 1);
        quote.m_nStatus = SAGE_ORDER_STATUS_QUOTE;
        quote.m_nReceived = SAGE_ORDER_RECEIVED_NO;
        arrItems.push_back(quote);
        SageDeliveryItemDto issued = MakeItem(L"A", L"P", L"N3", 1000, 1);
        issued.m_bIssued = TRUE;
        arrItems.push_back(issued);

        SageDeliveryNoticeDto notice = SageDeliveryPlanner::CollectNotices(arrItems);
        Assert::AreEqual(1, notice.m_nQuoteCount);
        Assert::AreEqual(1, notice.m_nNotReceivedCount);
        Assert::AreEqual(1, notice.m_nIssuedCount);
    }
};

}
