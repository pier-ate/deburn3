// Driver for src/eaonline/hashtable.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/hashtable.h"

EaTableT g_eaTable;
PingManagerT g_eaCache;
EaKeyT g_eaKey;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    int iKey;

    EaTableCreate(100, 200);
    EaTableDestroy(&g_eaTable);
    EaTablePop(&g_eaTable);
    EaTableInsert(&g_eaTable, "abc", &g_eaTable);
    EaTableFind(&g_eaTable, "abc");
    EaTableRemove(&g_eaTable, "abc");
    EaTableInsertInt(&g_eaTable, 5, &g_eaTable);
    EaTableFindInt(&g_eaTable, 5);
    EaTableRemoveInt(&g_eaTable, 5);
    EaTableIterReset(&g_eaTable);
    EaTableIterNext(&g_eaTable, &iKey);
    PingManagerCreate(8);
    PingManagerDestroy(&g_eaCache);
    PingManagerPingAddress(&g_eaCache, &g_eaKey, 1, 2);
    PingManagerPingServer(&g_eaCache, 3, 4, 5);
    PingManagerUpdate(&g_eaCache);
}
