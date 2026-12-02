#include "pch.h"
#include "app/core/export/SageExportAccess.h"

namespace {

ISageTableWriter* g_pTableWriter = NULL;

}

namespace SageExportAccess {

void ConnectWriter(ISageTableWriter* pWriter) {
    g_pTableWriter = pWriter;
}

void DisconnectWriter() {
    g_pTableWriter = NULL;
}

ISageTableWriter* FindWriter() {
    return g_pTableWriter;
}

}
