#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/delivery/SageDeliveryPriceCheck.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

SageDeliveryItemDto MakePricedItem(LPCWSTR pszItemName, LONGLONG nUnitPriceWon) {
    SageDeliveryItemDto item;
    item.m_strCompany = L"고대구로병원";
    item.m_strProfessor = L"박지훈";
    item.m_strItemName = pszItemName;
    item.m_nUnitPrice = WonToMoney(nUnitPriceWon);
    item.m_bHasUnitPrice = TRUE;
    item.m_nQuantity = 1;
    return item;
}

SageStoredPriceDto MakeStored(LONGLONG nSalePriceWon) {
    SageStoredPriceDto stored;
    stored.m_bHasSalePrice = TRUE;
    stored.m_nSalePrice = WonToMoney(nSalePriceWon);
    return stored;
}

}

TEST_CLASS(SageDeliveryPriceCheckTests) {
public:
    TEST_METHOD(Compare_R_PR_3_MissingItemIsNew) {
        std::vector<SageDeliveryItemDto> arrItems;
        arrItems.push_back(MakePricedItem(L"DMEM 500mL", 21000));
        std::map<CString, SageStoredPriceDto> mapStored;

        std::vector<SageDeliveryPriceCheckDto> arrChecks;
        SageDeliveryPriceCheck::Compare(arrItems, mapStored, arrChecks);

        Assert::AreEqual(static_cast<size_t>(1), arrChecks.size());
        Assert::IsTrue(arrChecks[0].m_nChange == SAGE_DELIVERY_PRICE_NEW);
        Assert::AreEqual(WonToMoney(21000), arrChecks[0].m_nNewPrice);
    }

    TEST_METHOD(Compare_R_PR_4_DifferentPriceAsksUser) {
        std::vector<SageDeliveryItemDto> arrItems;
        arrItems.push_back(MakePricedItem(L"Pen-Strep 100mL", 38000));
        std::map<CString, SageStoredPriceDto> mapStored;
        mapStored[L"Pen-Strep 100mL"] = MakeStored(36000);

        std::vector<SageDeliveryPriceCheckDto> arrChecks;
        SageDeliveryPriceCheck::Compare(arrItems, mapStored, arrChecks);

        Assert::AreEqual(static_cast<size_t>(1), arrChecks.size());
        Assert::IsTrue(arrChecks[0].m_nChange == SAGE_DELIVERY_PRICE_DIFFERENT);
        Assert::IsTrue(arrChecks[0].m_bHasStoredPrice == TRUE);
        Assert::AreEqual(WonToMoney(36000), arrChecks[0].m_nStoredPrice);
        Assert::AreEqual(WonToMoney(38000), arrChecks[0].m_nNewPrice);
        Assert::AreEqual(L"박지훈", static_cast<LPCWSTR>(arrChecks[0].m_strProfessor));
    }

    TEST_METHOD(Compare_R_PR_4_SamePriceNeedsNothing) {
        std::vector<SageDeliveryItemDto> arrItems;
        arrItems.push_back(MakePricedItem(L"RNeasy Mini Kit", 640000));
        std::map<CString, SageStoredPriceDto> mapStored;
        mapStored[L"RNeasy Mini Kit"] = MakeStored(640000);

        std::vector<SageDeliveryPriceCheckDto> arrChecks;
        SageDeliveryPriceCheck::Compare(arrItems, mapStored, arrChecks);

        Assert::IsTrue(arrChecks.empty());
    }

    TEST_METHOD(Compare_R_PR_3_MatchesTrimmedItemName) {
        std::vector<SageDeliveryItemDto> arrItems;
        arrItems.push_back(MakePricedItem(L"  RNeasy Mini Kit ", 640000));
        std::map<CString, SageStoredPriceDto> mapStored;
        mapStored[L"RNeasy Mini Kit"] = MakeStored(640000);

        std::vector<SageDeliveryPriceCheckDto> arrChecks;
        SageDeliveryPriceCheck::Compare(arrItems, mapStored, arrChecks);

        Assert::IsTrue(arrChecks.empty());
    }

    TEST_METHOD(Compare_R_PR_4_StoredWithoutSalePriceAsksUser) {
        std::vector<SageDeliveryItemDto> arrItems;
        arrItems.push_back(MakePricedItem(L"DMSO", 98000));
        std::map<CString, SageStoredPriceDto> mapStored;
        mapStored[L"DMSO"] = SageStoredPriceDto();

        std::vector<SageDeliveryPriceCheckDto> arrChecks;
        SageDeliveryPriceCheck::Compare(arrItems, mapStored, arrChecks);

        Assert::AreEqual(static_cast<size_t>(1), arrChecks.size());
        Assert::IsTrue(arrChecks[0].m_nChange == SAGE_DELIVERY_PRICE_DIFFERENT);
        Assert::IsFalse(arrChecks[0].m_bHasStoredPrice == TRUE);
    }

    TEST_METHOD(Compare_SameNameTwice_ChecksFirstOccurrenceOnce) {
        std::vector<SageDeliveryItemDto> arrItems;
        arrItems.push_back(MakePricedItem(L"DMEM 500mL", 21000));
        arrItems.push_back(MakePricedItem(L"DMEM 500mL", 22000));
        std::map<CString, SageStoredPriceDto> mapStored;
        mapStored[L"DMEM 500mL"] = MakeStored(20000);

        std::vector<SageDeliveryPriceCheckDto> arrChecks;
        SageDeliveryPriceCheck::Compare(arrItems, mapStored, arrChecks);

        Assert::AreEqual(static_cast<size_t>(1), arrChecks.size());
        Assert::AreEqual(WonToMoney(21000), arrChecks[0].m_nNewPrice);
    }

    TEST_METHOD(Compare_ItemWithoutUnitPriceIsSkipped) {
        std::vector<SageDeliveryItemDto> arrItems;
        SageDeliveryItemDto item = MakePricedItem(L"DMEM 500mL", 0);
        item.m_bHasUnitPrice = FALSE;
        arrItems.push_back(item);
        std::map<CString, SageStoredPriceDto> mapStored;

        std::vector<SageDeliveryPriceCheckDto> arrChecks;
        SageDeliveryPriceCheck::Compare(arrItems, mapStored, arrChecks);

        Assert::IsTrue(arrChecks.empty());
    }

    TEST_METHOD(CollectItemNames_TrimsAndDeduplicates) {
        std::vector<SageDeliveryItemDto> arrItems;
        arrItems.push_back(MakePricedItem(L" DMEM 500mL", 21000));
        arrItems.push_back(MakePricedItem(L"DMEM 500mL", 21000));
        arrItems.push_back(MakePricedItem(L"DMSO", 98000));

        std::vector<CString> arrNames;
        SageDeliveryPriceCheck::CollectItemNames(arrItems, arrNames);

        Assert::AreEqual(static_cast<size_t>(2), arrNames.size());
        Assert::AreEqual(L"DMEM 500mL", static_cast<LPCWSTR>(arrNames[0]));
        Assert::AreEqual(L"DMSO", static_cast<LPCWSTR>(arrNames[1]));
    }
};

}
