// Driver for src/eaonline/rankquery.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/rankquery.h"

RankQueryT g_eaQuery;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    RankQuerySelect(&g_eaQuery, 1, -100, 4);
    RankQueryFreeSlot(&g_eaQuery, 2);
    RankQueryCreate(0);
}
