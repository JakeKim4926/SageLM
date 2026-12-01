#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/price/SagePriceItemEditor.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

std::vector<SagePriceItemDto> BuildExisting() {
    std::vector<SagePriceItemDto> arrItems(2);
    arrItems[0].nId = 7;
    arrItems[0].strItemName = L"Gibco, 11965092, DMEM, 500mL";
    arrItems[1].nId = 8;
    arrItems[1].strItemName = L"Qiagen, 74104, RNeasy";
    return arrItems;
}

SagePriceInputDto MakeInput(LPCWSTR pszName, LPCWSTR pszSale, LPCWSTR pszCost, LPCWSTR pszDate) {
    SagePriceInputDto input;
    input.strItemName = pszName;
    input.strSalePrice = pszSale;
    input.strCostPrice = pszCost;
    input.strExpectedDate = pszDate;
    return input;
}

}

TEST_CLASS(SagePriceItemEditorTests) {
public:
    TEST_METHOD(Validate_R_PR_2_BuildsItemWithTrimmedTextAndMoney) {
        SagePriceInputDto input = MakeInput(L"  New item  ", L"21,000", L"", L"2026-12-10");
        input.nStock = SAGE_PRICE_STOCK_YES;
        input.strLeadTime = L" 1주 ";
        SagePriceItemDto item;
        std::vector<SagePriceIssueDto> arrIssues;
        Assert::IsTrue(SagePriceItemEditor::Validate(input, 0, BuildExisting(), item, arrIssues) == TRUE);
        Assert::AreEqual(L"New item", static_cast<LPCWSTR>(item.strItemName));
        Assert::IsTrue(item.bHasSalePrice == TRUE);
        Assert::AreEqual(static_cast<SageMoney>(2100000), item.nSalePrice);
        Assert::IsTrue(item.bHasCostPrice == FALSE);
        Assert::IsTrue(item.nStock == SAGE_PRICE_STOCK_YES);
        Assert::AreEqual(L"1주", static_cast<LPCWSTR>(item.strLeadTime));
    }

    TEST_METHOD(Validate_R_PR_2_DuplicateNameAfterTrimIsRejected) {
        SagePriceInputDto input = MakeInput(L"Gibco, 11965092, DMEM, 500mL ", L"", L"", L"");
        SagePriceItemDto item;
        std::vector<SagePriceIssueDto> arrIssues;
        Assert::IsTrue(SagePriceItemEditor::Validate(input, 8, BuildExisting(), item, arrIssues) == FALSE);
        Assert::AreEqual(static_cast<size_t>(1), arrIssues.size());
        Assert::IsTrue(arrIssues[0].nField == SAGE_PRICE_INPUT_NAME);
        Assert::AreEqual(static_cast<__int64>(7), arrIssues[0].nDuplicateId);
        Assert::IsTrue(SagePriceItemEditor::Validate(input, 7, BuildExisting(), item, arrIssues) == TRUE);
    }

    TEST_METHOD(Validate_R_PR_2_ReportsEmptyNameNumberAndDate) {
        SagePriceInputDto input = MakeInput(L" ", L"18,4OO", L"abc", L"2026/12/10");
        SagePriceItemDto item;
        std::vector<SagePriceIssueDto> arrIssues;
        Assert::IsTrue(SagePriceItemEditor::Validate(input, 0, BuildExisting(), item, arrIssues) == FALSE);
        Assert::AreEqual(static_cast<size_t>(4), arrIssues.size());
        Assert::IsTrue(arrIssues[0].nField == SAGE_PRICE_INPUT_NAME);
        Assert::IsTrue(arrIssues[1].nField == SAGE_PRICE_INPUT_SALE);
        Assert::IsTrue(arrIssues[2].nField == SAGE_PRICE_INPUT_COST);
        Assert::IsTrue(arrIssues[3].nField == SAGE_PRICE_INPUT_EXPECTED_DATE);
    }

    TEST_METHOD(BuildInput_RoundTripsAndDetectsChange) {
        SagePriceItemDto item;
        item.nId = 3;
        item.strItemName = L"Item";
        item.bHasSalePrice = TRUE;
        item.nSalePrice = 2100000;
        SagePriceInputDto input = SagePriceItemEditor::BuildInput(item);
        Assert::AreEqual(L"21,000", static_cast<LPCWSTR>(input.strSalePrice));
        Assert::IsTrue(input.strCostPrice.IsEmpty() == TRUE);
        SagePriceInputDto changed = input;
        Assert::IsTrue(SagePriceItemEditor::IsSameInput(input, changed) == TRUE);
        changed.nStock = SAGE_PRICE_STOCK_NO;
        Assert::IsTrue(SagePriceItemEditor::IsSameInput(input, changed) == FALSE);
    }
};

}
