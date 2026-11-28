// Driver for src/eaonline/rankquery.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/rankquery.h"

RankQueryT g_eaQuery;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    RankQuerySelect(&g_eaQuery, 1, -100, 4);
    RankQueryFreeSlot(&g_eaQuery, 2);
    RankQueryCreate(0);
    const char *apNames[2] = { "a", "b" };
    unsigned int uFlags;
    RankQueryNotify(0, 0, &g_eaQuery.aSlot[1]);
    RankQueryMatch(&g_eaQuery, &g_eaQuery.aSlot[0], 1, 2, apNames, 2);
    RankQuerySet(&g_eaQuery, &g_eaQuery.aSlot[0], 3, 4, apNames, 2);
    RankQueryStatus(&g_eaQuery, 0x63617465);
    RankQueryReset(&g_eaQuery, 1);
    RankQueryGetFlags(&g_eaQuery, 1, &uFlags);
    RankQueryCount(&g_eaQuery);
    RankQueryFunc_21AD80(&g_eaQuery, 0, -98);
    RankQueryDestroy(&g_eaQuery);
}
