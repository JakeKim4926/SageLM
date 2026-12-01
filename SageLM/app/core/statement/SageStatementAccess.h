#pragma once

#include "app/core/statement/ISageStatementStore.h"
#include "app/core/statement/ISageStatementWriter.h"

namespace SageStatementAccess {
    void Connect(ISageStatementStore* pStore, ISageStatementWriter* pWriter);
    void Disconnect();
    ISageStatementStore* FindStore();
    ISageStatementWriter* FindWriter();
}
