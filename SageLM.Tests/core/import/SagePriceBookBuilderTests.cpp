#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/import/SagePriceBookBuilder.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

SageFieldValue MakeMoney(__int64 nCents) {
    SageFieldValue value;
    value.bHasValue = TRUE;
    value.nNumber = nCents;
    return value;
}

SageFieldValue MakeMissing() {
    return SageFieldValue();
}

}

TEST_CLASS(SagePriceBookBuilderTests) {
public:
    TEST_METHOD(AddItem_R_IM_4_SameItem_KeepsHighestSaleAndCostSeparately) {
        SagePriceBookBuilder builder;
        builder.AddItem(L"Opti-MEM 100ml", MakeMoney(4000000), MakeMoney(3230000));
        builder.AddItem(L"Opti-MEM 100ml", MakeMoney(3900000), MakeMoney(3300000));

        const std::vector<SagePriceRecord>& arrItems = builder.GetPriceItems();
        Assert::AreEqual(static_cast<size_t>(1), arrItems.size());
        Assert::AreEqual(4000000LL, arrItems[0].nSalePrice);
        Assert::AreEqual(3300000LL, arrItems[0].nCostPrice);
    }

    TEST_METHOD(AddItem_R_IM_4_NamesDifferingOnlyByEdgeWhitespace_AreOneItem) {
        SagePriceBookBuilder builder;
        builder.AddItem(L"Citric acid, 100g\n", MakeMoney(100), MakeMoney(50));
        builder.AddItem(L" Citric acid, 100g", MakeMoney(200), MakeMoney(40));

        const std::vector<SagePriceRecord>& arrItems = builder.GetPriceItems();
        Assert::AreEqual(static_cast<size_t>(1), arrItems.size());
        Assert::AreEqual(L"Citric acid, 100g", (LPCWSTR)arrItems[0].strItemName);
        Assert::AreEqual(200LL, arrItems[0].nSalePrice);
        Assert::AreEqual(50LL, arrItems[0].nCostPrice);
    }

    TEST_METHOD(AddItem_R_IM_4_MissingPrice_DoesNotOverrideKnownPrice) {
        SagePriceBookBuilder builder;
        builder.AddItem(L"Dropper", MakeMissing(), MakeMoney(5000));
        builder.AddItem(L"Dropper", MakeMoney(0), MakeMissing());

        const SagePriceRecord& item = builder.GetPriceItems()[0];
        Assert::IsTrue(item.bHasSalePrice == TRUE);
        Assert::AreEqual(0LL, item.nSalePrice);
        Assert::IsTrue(item.bHasCostPrice == TRUE);
        Assert::AreEqual(5000LL, item.nCostPrice);
    }

    TEST_METHOD(AddItem_R_IM_4_PrepaymentAndBlankNames_AreNotPriceItems) {
        SagePriceBookBuilder builder;
        builder.AddItem(L"선수금", MakeMoney(268000000), MakeMoney(0));
        builder.AddItem(L"  ", MakeMoney(100), MakeMoney(100));
        builder.AddItem(L"Sample box", MakeMoney(100), MakeMoney(90));

        Assert::AreEqual(static_cast<size_t>(1), builder.GetPriceItems().size());
        Assert::AreEqual(2, builder.GetUniqueItemCount());
    }
};

}
