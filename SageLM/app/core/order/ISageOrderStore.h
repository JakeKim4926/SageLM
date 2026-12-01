#pragma once

#include "app/core/order/SageOrderDto.h"
#include "app/core/ledger/SageLedgerTypes.h"

class ISageOrderStore
{
public:
    virtual ~ISageOrderStore() {}

    virtual BOOL LoadOrderNumbers(const CString& strNumberHead, std::vector<CString>& arrOrderNos, CString& strError) = 0;
    virtual BOOL FindExistingOrderNumbers(const std::vector<CString>& arrOrderNos, std::vector<CString>& arrExisting,
                                          CString& strError) = 0;
    virtual BOOL SaveOrderRecords(const std::vector<SageLedgerRecord>& arrRecords, CString& strError) = 0;
    virtual BOOL LoadPriceItems(std::vector<SageOrderPriceItemDto>& arrItems, CString& strError) = 0;
};
