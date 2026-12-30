// HARNESS-LINK: /FORCE:UNRESOLVED
#define SS_GLOBALS
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_SETPROMPT
#define SS_PROMPTTEXTS
#define OWN_g_textBank            // (b6x) config/inobject_keep.txt
// Harness driver for src/frontend/screens/question.cpp.
#define HARNESS_SECOND                  // (q5x) the stand-in headers only declare what the other driver file defines
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "audio/sfxplayer.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#include "screen_standins.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)
#include "frontend/fetextrecord.h"
#include "frontend/online/boardinput.h"
#include "frontend/online/lobbypage.h"
#include "common/inttowstr_leaf.h"
#include "frontend/fetextrecord.h"
#include "common/align.h"

extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")

// 0xCD2A0 stand-in: this=EDI (kept), player and accept on the stack, ret 8; calls out.
int CB3MessageBoxComponent::Poll(char player, bool accept)
{
    CONV_STACK(player);
    CONV_STACK(accept);
    char *p = (char *)this;
    g_feClob1();
    for (int i = 0; i < 4; i++) {       // the loop takes ESI; bar gets EDI
        g_feClob1();
        g_feSink[5] += p[i];
    }
    if (p[10] && player)
        return p[11];
    return accept ? p[12] : 15;
}

// 0x141440 / 0x141480: this=EAX; call out.
void CSfxPlayer::PlaySelect() { g_feSink[3] = m_inGame; g_feClob2(); }
void CSfxPlayer::PlayBack() { g_feSink[4] = m_selectStarted; g_feClob2(); }

void CB3ErrorPage::Release() {}          // 0x20CD0, the shared empty function
CB3ErrorPage g_screenF0C;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreenPlain *s = &g_screenF0C;
    s->Update();
}

// ---- the driver of from scoreboard.cpp (tools/filemerge.py --move) ----
// CRT qsort stand-in (the harness links no CRT): lets the callback escape.
extern "C" void __cdecl qsort(void *base, unsigned n, unsigned size, int (__cdecl *cmp)(const void *, const void *))
{
    g_ssSink[30] = (int)base + n + size;
    g_ssSink[31] = cmp(base, (char *)base + size);
}
PIN_FUNC(qsort);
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
// 0x243816 _snprintf (non-LTCG CRT): in scoreboard.crt.nogl.cpp (esc251, as decompdecomp: compiled
// without /GL, so the caller sees an opaque cdecl call).
int CompareResultEntries(const void *pa, const void *pb);
char g_results[8][0x38];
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

extern "C" __declspec(dllexport) void HarnessEntry_screens_008_75DB0(int n)
{
    // 0x755E0: qsort(g_results, 8, 0x38, CompareResultEntries)
    qsort(g_results, 8, 0x38, CompareResultEntries);
    g_screenMgr.m_crashResults.AddRow((const SOnlineBoardRow *)n);
    CopyTextRecords();
    CallShow(n);
}
