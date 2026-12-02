#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/prepayment/SagePrepaymentEditor.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

SagePrepaymentNumberDto MakeEditorNumber(LONGLONG nValue) {
    SagePrepaymentNumberDto number;
    number.bHasValue = TRUE;
    number.nValue = nValue;
    return number;
}

SagePrepaymentDepositInputDto MakeDepositInput() {
    SagePrepaymentDepositInputDto input;
    input.strCompany = L" 고대구로 ";
    input.strProfessor = L"박지훈";
    input.strDate = L"2026-09-03";
    input.strSupply = L"3,000,000";
    input.strTotal = L"3,300,000";
    input.strMemo = L"3차 선입금";
    return input;
}

SagePrepaymentSettleInputDto MakeSettleInput() {
    SagePrepaymentSettleInputDto input;
    input.strOrderNo = L"LM260910A-03";
    input.strItemName = L"Lipofectamine 2000";
    input.strQuantity = L"2";
    input.strUnit = L"ea";
    input.strUnitPrice = L"856,000";
    input.strSettleDate = L"2026-09-10";
    return input;
}

std::vector<SagePrepaymentOrderCandidateDto> MakeCandidates() {
    std::vector<SagePrepaymentOrderCandidateDto> arrCandidates;
    SagePrepaymentOrderCandidateDto first;
    first.strOrderNo = L"LM260910A-03";
    first.strItemName = L"Lipofectamine 2000\n";
    first.quantity = MakeEditorNumber(1);
    first.strUnit = L"ea";
    first.unitPrice = MakeEditorNumber(WonToMoney(856000));
    arrCandidates.push_back(first);
    SagePrepaymentOrderCandidateDto second;
    second.strOrderNo = L"LM260911B-01";
    second.strItemName = L"Trizol";
    second.quantity = MakeEditorNumber(3);
    second.strUnit = L"pk";
    second.unitPrice = MakeEditorNumber(WonToMoney(120000));
    arrCandidates.push_back(second);
    return arrCandidates;
}

}

TEST_CLASS(SagePrepaymentEditorTests) {
public:
    TEST_METHOD(CalcDepositTotal_R_PP_4_SupplyTimesOnePointOne) {
        SageMoney nTotal = 0;
        Assert::IsTrue(SagePrepaymentEditor::CalcDepositTotal(L"3,000,000", nTotal));
        Assert::AreEqual(WonToMoney(3300000), nTotal);
        Assert::IsTrue(SagePrepaymentEditor::CalcDepositTotal(L"-1,500,005", nTotal));
        Assert::AreEqual(-165000550LL, nTotal);
        Assert::IsFalse(SagePrepaymentEditor::CalcDepositTotal(L"", nTotal));
    }

    TEST_METHOD(ApplyDeposit_R_PP_4_KeepsEditedTotalOrFillsEmpty) {
        SagePrepaymentDepositInputDto input = MakeDepositInput();
        input.strTotal = L"3,299,999";
        SagePrepaymentDepositSaveDto deposit;
        SagePrepaymentInputField nField = SAGE_PREPAYMENT_INPUT_NONE;
        CString strError;
        Assert::IsTrue(SagePrepaymentEditor::ApplyDepositInput(input, deposit, nField, strError));
        Assert::AreEqual(WonToMoney(3299999), deposit.nTotal);
        input.strTotal = L"";
        Assert::IsTrue(SagePrepaymentEditor::ApplyDepositInput(input, deposit, nField, strError));
        Assert::AreEqual(WonToMoney(3300000), deposit.nTotal);
    }

    TEST_METHOD(ApplyDeposit_R_PP_7_StoresTwoDigitYear) {
        SagePrepaymentDepositSaveDto deposit;
        SagePrepaymentInputField nField = SAGE_PREPAYMENT_INPUT_NONE;
        CString strError;
        Assert::IsTrue(SagePrepaymentEditor::ApplyDepositInput(MakeDepositInput(), deposit, nField, strError));
        Assert::AreEqual(26LL, deposit.nYear);
        Assert::AreEqual(9LL, deposit.nMonth);
        Assert::AreEqual(3LL, deposit.nDay);
        Assert::AreEqual(L"고대구로", static_cast<LPCWSTR>(deposit.strCompany));
        SagePrepaymentDepositInputDto input = MakeDepositInput();
        input.strDate = L"1999-12-31";
        Assert::IsFalse(SagePrepaymentEditor::ApplyDepositInput(input, deposit, nField, strError));
        Assert::AreEqual(static_cast<int>(SAGE_PREPAYMENT_INPUT_DEPOSIT_DATE), static_cast<int>(nField));
        input.strDate = L"2026-02-30";
        Assert::IsFalse(SagePrepaymentEditor::ApplyDepositInput(input, deposit, nField, strError));
        Assert::AreEqual(static_cast<int>(SAGE_PREPAYMENT_INPUT_DEPOSIT_DATE), static_cast<int>(nField));
    }

    TEST_METHOD(ApplyDeposit_R_PP_3_RequiresCustomerAndSupply) {
        SagePrepaymentDepositSaveDto deposit;
        SagePrepaymentInputField nField = SAGE_PREPAYMENT_INPUT_NONE;
        CString strError;
        SagePrepaymentDepositInputDto input = MakeDepositInput();
        input.strProfessor = L"  ";
        Assert::IsFalse(SagePrepaymentEditor::ApplyDepositInput(input, deposit, nField, strError));
        Assert::AreEqual(static_cast<int>(SAGE_PREPAYMENT_INPUT_PROFESSOR), static_cast<int>(nField));
        input = MakeDepositInput();
        input.strSupply = L"삼백만";
        Assert::IsFalse(SagePrepaymentEditor::ApplyDepositInput(input, deposit, nField, strError));
        Assert::AreEqual(static_cast<int>(SAGE_PREPAYMENT_INPUT_SUPPLY), static_cast<int>(nField));
        input = MakeDepositInput();
        input.strTotal = L"x";
        Assert::IsFalse(SagePrepaymentEditor::ApplyDepositInput(input, deposit, nField, strError));
        Assert::AreEqual(static_cast<int>(SAGE_PREPAYMENT_INPUT_TOTAL), static_cast<int>(nField));
    }

    TEST_METHOD(ApplySettle_R_PP_5_StoresKoreanDate) {
        SagePrepaymentSettleSaveDto settle;
        SagePrepaymentInputField nField = SAGE_PREPAYMENT_INPUT_NONE;
        CString strError;
        Assert::IsTrue(SagePrepaymentEditor::ApplySettleInput(MakeSettleInput(), CString(), settle, nField, strError));
        Assert::AreEqual(L"2026년09월10일", static_cast<LPCWSTR>(settle.strSettleDate));
        SagePrepaymentSettleInputDto input = MakeSettleInput();
        input.strSettleDate = L"2026/09/10";
        Assert::IsFalse(SagePrepaymentEditor::ApplySettleInput(input, CString(), settle, nField, strError));
        Assert::AreEqual(static_cast<int>(SAGE_PREPAYMENT_INPUT_SETTLE_DATE), static_cast<int>(nField));
    }

    TEST_METHOD(ApplySettle_R_PP_5_KeepsUnchangedStoredDate) {
        SagePrepaymentSettleSaveDto settle;
        SagePrepaymentInputField nField = SAGE_PREPAYMENT_INPUT_NONE;
        CString strError;
        SagePrepaymentSettleInputDto input = MakeSettleInput();
        input.strSettleDate = L"2024.3.5";
        Assert::IsTrue(SagePrepaymentEditor::ApplySettleInput(input, L"2024.3.5", settle, nField, strError));
        Assert::AreEqual(L"2024.3.5", static_cast<LPCWSTR>(settle.strSettleDate));
        input.strSettleDate = L"2026-09-10";
        Assert::IsTrue(SagePrepaymentEditor::ApplySettleInput(input, L"2026년09월10일", settle, nField, strError));
        Assert::AreEqual(L"2026년09월10일", static_cast<LPCWSTR>(settle.strSettleDate));
        input.strSettleDate = L"2024.3.6";
        Assert::IsFalse(SagePrepaymentEditor::ApplySettleInput(input, L"2024.3.5", settle, nField, strError));
    }

    TEST_METHOD(ApplySettle_R_CA_1_3_CalculatesAmounts) {
        SagePrepaymentSettleSaveDto settle;
        SagePrepaymentInputField nField = SAGE_PREPAYMENT_INPUT_NONE;
        CString strError;
        Assert::IsTrue(SagePrepaymentEditor::ApplySettleInput(MakeSettleInput(), CString(), settle, nField, strError));
        Assert::AreEqual(2LL, settle.nQuantity);
        Assert::AreEqual(WonToMoney(1712000), settle.nSupply);
        Assert::AreEqual(WonToMoney(171200), settle.nVat);
        Assert::AreEqual(WonToMoney(1883200), settle.nTotal);
        SageMoney nSupply = 0;
        SageMoney nVat = 0;
        SageMoney nTotal = 0;
        Assert::IsTrue(SagePrepaymentEditor::CalcSettleAmounts(L"1", L"51,545", nSupply, nVat, nTotal));
        Assert::AreEqual(515450LL, nVat);
        Assert::IsFalse(SagePrepaymentEditor::CalcSettleAmounts(L"", L"51,545", nSupply, nVat, nTotal));
    }

    TEST_METHOD(ApplySettle_R_PP_3_RequiresItemQuantityPrice) {
        SagePrepaymentSettleSaveDto settle;
        SagePrepaymentInputField nField = SAGE_PREPAYMENT_INPUT_NONE;
        CString strError;
        SagePrepaymentSettleInputDto input = MakeSettleInput();
        input.strItemName = L"\n";
        Assert::IsFalse(SagePrepaymentEditor::ApplySettleInput(input, CString(), settle, nField, strError));
        Assert::AreEqual(static_cast<int>(SAGE_PREPAYMENT_INPUT_ITEM_NAME), static_cast<int>(nField));
        input = MakeSettleInput();
        input.strQuantity = L"1.5";
        Assert::IsFalse(SagePrepaymentEditor::ApplySettleInput(input, CString(), settle, nField, strError));
        Assert::AreEqual(static_cast<int>(SAGE_PREPAYMENT_INPUT_QUANTITY), static_cast<int>(nField));
        input = MakeSettleInput();
        input.strUnitPrice = L"ea";
        Assert::IsFalse(SagePrepaymentEditor::ApplySettleInput(input, CString(), settle, nField, strError));
        Assert::AreEqual(static_cast<int>(SAGE_PREPAYMENT_INPUT_UNIT_PRICE), static_cast<int>(nField));
    }

    TEST_METHOD(BuildSettleInput_R_PP_5_ShowsIsoDateAndRawNumbers) {
        SagePrepaymentSettleDto settle;
        settle.strSettleDate = L"2026년09월10일";
        settle.quantity.strRaw = L"선수금";
        settle.unitPrice = MakeEditorNumber(WonToMoney(856000));
        SagePrepaymentSettleInputDto input = SagePrepaymentEditor::BuildSettleInput(settle);
        Assert::AreEqual(L"2026-09-10", static_cast<LPCWSTR>(input.strSettleDate));
        Assert::AreEqual(L"선수금", static_cast<LPCWSTR>(input.strQuantity));
        Assert::AreEqual(L"856,000", static_cast<LPCWSTR>(input.strUnitPrice));
    }

    TEST_METHOD(OrderCandidates_R_PP_6_MatchOrderNoAndFillFields) {
        std::vector<SagePrepaymentOrderCandidateDto> arrCandidates = MakeCandidates();
        std::vector<CString> arrKeys;
        SagePrepaymentEditor::BuildOrderSearchKeys(arrCandidates, arrKeys);
        std::vector<CString> arrTerms;
        std::vector<int> arrMatches;
        SagePrepaymentEditor::FindOrderMatches(arrKeys, L"260910", arrTerms, arrMatches);
        Assert::AreEqual(static_cast<size_t>(1), arrMatches.size());
        Assert::AreEqual(0, arrMatches[0]);
        SagePrepaymentEditor::FindOrderMatches(arrKeys, L"lm2609", arrTerms, arrMatches);
        Assert::AreEqual(static_cast<size_t>(2), arrMatches.size());
        SagePrepaymentEditor::FindOrderMatches(arrKeys, L"Trizol", arrTerms, arrMatches);
        Assert::IsTrue(arrMatches.empty());
        Assert::AreEqual(L"LM260910A-03 · Lipofectamine 2000\n", static_cast<LPCWSTR>(SagePrepaymentEditor::FormatOrderCandidate(arrCandidates[0])));
        SagePrepaymentSettleInputDto input;
        input.strSettleDate = L"2026-09-10";
        SagePrepaymentEditor::ApplyOrderCandidate(arrCandidates[0], input);
        Assert::AreEqual(L"LM260910A-03", static_cast<LPCWSTR>(input.strOrderNo));
        Assert::AreEqual(L"Lipofectamine 2000", static_cast<LPCWSTR>(input.strItemName));
        Assert::AreEqual(L"1", static_cast<LPCWSTR>(input.strQuantity));
        Assert::AreEqual(L"ea", static_cast<LPCWSTR>(input.strUnit));
        Assert::AreEqual(L"856,000", static_cast<LPCWSTR>(input.strUnitPrice));
        Assert::AreEqual(L"2026-09-10", static_cast<LPCWSTR>(input.strSettleDate));
    }

    TEST_METHOD(CollectUnits_R_PP_6_DistinctSorted) {
        std::vector<SagePrepaymentOrderCandidateDto> arrCandidates = MakeCandidates();
        arrCandidates.push_back(arrCandidates[0]);
        std::vector<CString> arrUnits;
        SagePrepaymentEditor::CollectUnits(arrCandidates, arrUnits);
        Assert::AreEqual(static_cast<size_t>(2), arrUnits.size());
        Assert::AreEqual(L"ea", static_cast<LPCWSTR>(arrUnits[0]));
        Assert::AreEqual(L"pk", static_cast<LPCWSTR>(arrUnits[1]));
    }
};

}
