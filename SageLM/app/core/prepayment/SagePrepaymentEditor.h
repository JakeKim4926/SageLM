#pragma once

#include "app/core/prepayment/SagePrepaymentDto.h"
#include <vector>

enum SagePrepaymentInputField
{
    SAGE_PREPAYMENT_INPUT_NONE,
    SAGE_PREPAYMENT_INPUT_COMPANY,
    SAGE_PREPAYMENT_INPUT_PROFESSOR,
    SAGE_PREPAYMENT_INPUT_DEPOSIT_DATE,
    SAGE_PREPAYMENT_INPUT_SUPPLY,
    SAGE_PREPAYMENT_INPUT_TOTAL,
    SAGE_PREPAYMENT_INPUT_ITEM_NAME,
    SAGE_PREPAYMENT_INPUT_QUANTITY,
    SAGE_PREPAYMENT_INPUT_UNIT_PRICE,
    SAGE_PREPAYMENT_INPUT_SETTLE_DATE
};

struct SagePrepaymentDepositInputDto
{
    CString strCompany;
    CString strProfessor;
    CString strDate;
    CString strSupply;
    CString strTotal;
    CString strMemo;
};

struct SagePrepaymentSettleInputDto
{
    CString strOrderNo;
    CString strItemName;
    CString strQuantity;
    CString strUnit;
    CString strUnitPrice;
    CString strSettleDate;
    CString strMemo;
};

namespace SagePrepaymentEditor {
    SagePrepaymentDepositInputDto BuildDepositInput(const CString& strCompany, const CString& strProfessor,
                                                    const SagePrepaymentDepositDto& deposit);
    SagePrepaymentSettleInputDto BuildSettleInput(const SagePrepaymentSettleDto& settle);
    BOOL CalcDepositTotal(const CString& strSupply, SageMoney& nTotal);
    BOOL CalcSettleAmounts(const CString& strQuantity, const CString& strUnitPrice, SageMoney& nSupply, SageMoney& nVat,
                           SageMoney& nTotal);
    BOOL ApplyDepositInput(const SagePrepaymentDepositInputDto& input, SagePrepaymentDepositSaveDto& deposit,
                           SagePrepaymentInputField& nField, CString& strError);
    BOOL ApplySettleInput(const SagePrepaymentSettleInputDto& input, const CString& strStoredDate, SagePrepaymentSettleSaveDto& settle,
                          SagePrepaymentInputField& nField, CString& strError);
    void BuildOrderSearchKeys(const std::vector<SagePrepaymentOrderCandidateDto>& arrCandidates, std::vector<CString>& arrKeys);
    void FindOrderMatches(const std::vector<CString>& arrKeys, const CString& strInput, std::vector<CString>& arrTerms,
                          std::vector<int>& arrMatches);
    CString FormatOrderCandidate(const SagePrepaymentOrderCandidateDto& candidate);
    void ApplyOrderCandidate(const SagePrepaymentOrderCandidateDto& candidate, SagePrepaymentSettleInputDto& input);
    void CollectUnits(const std::vector<SagePrepaymentOrderCandidateDto>& arrCandidates, std::vector<CString>& arrUnits);
}
