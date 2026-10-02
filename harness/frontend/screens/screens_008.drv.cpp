// Harness driver for src/frontend/screens/screens_008.cpp.
#define SS_GLOBALS
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_SETPROMPT
#define SS_PROMPTTEXTS
#include "screen_standins.h"
// CRT qsort stand-in (the harness links no CRT): lets the callback escape.
extern "C" void __cdecl qsort(void *base, unsigned n, unsigned size, int (__cdecl *cmp)(const void *, const void *))
{
    g_ssSink[30] = (int)base + n + size;
    g_ssSink[31] = cmp(base, (char *)base + size);
}

int CompareResultEntries(const void *pa, const void *pb);
char g_results[8][0x38];
#include "frontend/fetextrecord.h"
CFeTextRecord g_textTemplate, g_textRecords[20];
volatile int g_textIndex;
// 0x75B8C / 0x970FF: the game calls the out-of-line operator= (this=EAX, source=ECX).
void CopyTextRecords()
{
    g_textRecords[2] = g_textTemplate;
    g_textRecords[g_textIndex] = g_textTemplate;
}
volatile int g_drvSink;

extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    // 0x755E0: qsort(g_results, 8, 0x38, CompareResultEntries)
    qsort(g_results, 8, 0x38, CompareResultEntries);
    CopyTextRecords();
    // Callers like 0x6D537: prompt=EAX, messageId=EBX, title and this pushed.
    if (n == 1)
        g_drvSink = g_screenMgr.m_s0F0C.Show(0x81, 0x44F, 2);
    else
        g_drvSink = g_screenMgr.m_s0F0C.Show(0x81, 0x63, 9);
}
