#include "pch.h"
#include "app/core/statement/SageStatementAccess.h"

namespace {

ISageStatementStore* g_pStatementStore = NULL;
ISageStatementWriter* g_pStatementWriter = NULL;

}

namespace SageStatementAccess {

void Connect(ISageStatementStore* pStore, ISageStatementWriter* pWriter) {
    g_pStatementStore = pStore;
    g_pStatementWriter = pWriter;
}

void Disconnect() {
    g_pStatementStore = NULL;
    g_pStatementWriter = NULL;
}

ISageStatementStore* FindStore() {
    return g_pStatementStore;
}

ISageStatementWriter* FindWriter() {
    return g_pStatementWriter;
}

}
