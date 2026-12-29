// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/scoreboard.cpp.
#define SS_GLOBALS
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_SETPROMPT
#define SS_PROMPTTEXTS
#define OWN_g_textBank            // (b6x) config/inobject_keep.txt
#include "screen_standins.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)
// CRT qsort stand-in (the harness links no CRT): lets the callback escape.
extern "C" void __cdecl qsort(void *base, unsigned n, unsigned size, int (__cdecl *cmp)(const void *, const void *))
{
    g_ssSink[30] = (int)base + n + size;
    g_ssSink[31] = cmp(base, (char *)base + size);
}
PIN_FUNC(qsort);

#include "frontend/fetextrecord.h"
#include "frontend/online/boardinput.h"
#include "frontend/online/lobbypage.h"
// AddRow (0x755E0) callees and data.
SOnlineBoardRow g_onlineBoard[8];
SFeGrid g_feBoardGrid;
// f40b: AddRow indexes the real 9-row grids g_feBoardCells (cells, defined further down) / g_feBoardTexts (texts) by
// `[n]`; the row-1 views g_fe_46779C / g_fe_467B86 are gone.
UTF16 g_feBoardTexts[9][5][35];
CFeTextRecord g_feBoardRecords[9][5];
CFeTextRecord g_feBoardRecordTemplate;
UTF16 g_thousandSep;
void *volatile g_p394e[] = { g_feBoardGridBytes, g_onlineBoard, &g_widgetMgr.m_table.m_active, &g_feBoardRecordTemplate, g_feBoardRecords, g_feBoardTexts, g_feBoardCells };
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { ASM_OPAQUE(); g_ssSink[1] = 1; }
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell) { g_ssSink[2] = 2; }
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { ASM_OPAQUE(); g_ssSink[3] = 3; }
void FeGetCellTextSizeA(CVec2 *out, int unused, CFeStyledCell *cell) { g_ssSink[4] = 4; }
// 0x8A2B0 (this unused, arg on the stack, ret 4).
void CB3OnlineCrashResultsPage::StoreRow(const SOnlineBoardRow *arg) { CONV_STACK(arg); g_ssSink[5] = (int)arg; g_ssClob(); }
// 0x759F0 LayoutResultCells is real source now (p458_fe); its stand-ins are in scoreboard.layout.cpp.
void CB3TableComponent::DoRelease() { ((CSsPinned *)this)->Touch(); g_ssSink[7] = 1; }
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
static void __fastcall P394Utf8Sink(int a, const char *src) { g_ssSink[9] += *src + a; }
PIN_FUNC(P394Utf8Sink);
static void *volatile g_p394Esc2[4];
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_p394Esc2[0] = dst;
    P394Utf8Sink(1, src);
    g_ssClob();
    g_ssSink[9] += size;
}
// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits and separator on the stack (caller pops).
#define INTTOWSTR_REAL_BODY
extern inline UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator);
#include "common/inttowstr_leaf.h"
// 0x243816 _snprintf (non-LTCG CRT): in scoreboard.crt.nogl.cpp (esc251, as decompdecomp: compiled
// without /GL, so the caller sees an opaque cdecl call).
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
// esc251: AddRow is a vtable slot in the game (address taken: plain thiscall, this=ECX, arg on the stack);
// without the pin LTCG gave the direct call this-on-stack / arg=EAX.
typedef void (CB3CrashResultsPage::*PFN_Slot2)(const SOnlineBoardRow *);
PIN_METHOD(CB3CrashResultsPage, AddRow, PFN_Slot2);

#include "common/align.h"
// Show's callers in the game (the flow states' OnMessage) reach it with an aligned stack: it keeps
// its CVec2's EBP frame without `and esp,-8`. A provider helper gives the driver's calls that entry
// (esc251, as decompdecomp's driver).
static __declspec(noinline) void CallShow(int n)
{
    ALIGN_PROVIDER();
    // Callers like 0x6D537: prompt=EAX, messageId=EBX, title and this pushed.
    if (n == 1)
        g_drvSink = g_screenMgr.m_error.Show(0x81, 0x44F, 2);
    else
        g_drvSink = g_screenMgr.m_error.Show(0x81, 0x63, 9);
}

extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    // 0x755E0: qsort(g_results, 8, 0x38, CompareResultEntries)
    qsort(g_results, 8, 0x38, CompareResultEntries);
    g_screenMgr.m_crashResults.AddRow((const SOnlineBoardRow *)n);
    CopyTextRecords();
    CallShow(n);
}
