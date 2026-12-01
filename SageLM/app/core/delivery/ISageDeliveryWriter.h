#pragma once

#include "app/core/delivery/SageDeliveryDto.h"

class ISageDeliveryWriter
{
public:
    virtual ~ISageDeliveryWriter() {}

    virtual BOOL WriteDeliveryFile(const SageDeliveryFileDto& file, const CString& strOutputPath, CString& strError) = 0;
};
