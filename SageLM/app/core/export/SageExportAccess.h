#pragma once

#include "app/core/export/ISageTableWriter.h"

namespace SageExportAccess {
    void ConnectWriter(ISageTableWriter* pWriter);
    void DisconnectWriter();
    ISageTableWriter* FindWriter();
}
