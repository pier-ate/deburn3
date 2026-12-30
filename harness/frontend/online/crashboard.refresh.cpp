// Stand-ins for 0x97520 (CB3OnlineCrashResultsPage::Refresh, p444_mix): the callees it calls and the
// globals it reads (all owned by other TUs).
#define OWN_g_textBank            // (b6x) config/inobject_keep.txt
#include "frontend/online/crashboard.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/fecommon.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/boardinput.h"
#include "frontend/fetextrecord.h"
#include "gamemodes/onlinemodeglobals.h"
#include "gamemodes/modetext.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "hud/hudwidget.h"
#include "common/conv.h"
#include "common/pin.h"
#include <float.h>

static void (*volatile g_rfClob)();
static volatile int g_rfSink[32];
static void *volatile g_rfEsc[8];

void *volatile g_rfEscape[] = { &g_frontEndShared.m_spritePool.m_layers, &g_frontEndShared.m_nextLayer, &g_frontEndShared.m_widgets };

extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
// 0x1C6850 CFeSpritePool::Alloc: this=ECX, layer=EAX, parent on the stack (ret 4); the real body.
CFeSpriteDef *CFeSpritePool::Alloc(int parent, int layer)
{
    CFeBlockList *list = &m_layers[layer].blocks;
    CFeBlock *b = list->heap->freeList;
    if (b) {
        list->heap->freeList = b->next;
        if (b->next)
            b->next->prev = 0;
        b->next = list->used;
        if (list->used)
            list->used->prev = b;
        list->used = b;
    }
    CFeSpriteDef *s = (CFeSpriteDef *)(b + 1);
    *(int *)((char *)s + 0x38) = parent;
    return s;
}

CTextBank *g_textBank;
UTF16 g_minusSign = '-';
UTF16 g_thousandSep = ',';
CFeTextRecord g_feBoardRecordTemplate;
extern CFeTextRecord g_feBoardRecords[9][5];
extern UTF16 g_feBoardTexts[9][5][35];
struct SFeCellDraw { void *draw; void *xform; CFeTextRecord *record; } g_boardCaptionDraw;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_boardCaptionDraw
// esc312: re-escaped g_frontEndShared.m_strings.m_next (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_rfEscape2[] = { &g_feBoardRecordTemplate, &g_feBoardRecords[6][2], g_feBoardTexts[6][2],&g_localPlayerKey, &g_frontEndShared.m_caption,
                                 &g_widgetMgr.m_table.m_active, &g_widgetMgr.m_text.m_layer, &g_widgetMgr.m_text.Raw<void *>(0x30), &g_widgetMgr.m_text.Raw<void *>(0x34), &g_frontEndShared.m_strings.m_next };

struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellTextXformA(const CVec2 *pos, const CVec2 *offset, int unused, const CFeIconXform *xf, CFeStyledCell *cell) { g_rfSink[0] = 1; }
void FeGetCellTextSizeA(CVec2 *out, int unused, CFeStyledCell *cell) { g_rfSink[1] = 2; }

// 0xED140 CB3TableComponent::DoRelease: this=ECX.
void CB3TableComponent::DoRelease() { g_rfSink[2] = 1 << (int)this; g_rfClob(); }
// 0xED6C0: this on the stack (ret 4), calls out; realigns the frame.
void CB3TableComponent::FitToText()
{
    CONV_STACK_THIS();
    CVec4 al;
    al.x = 1.0f;
    g_rfEsc[1] = &al;
    g_rfSink[3] = (int)m_panel;
    g_rfClob();
}
// 0x96FE0: stdcall (ret 4), realigns the frame; takes the row in EAX. (0x96BA0 is real source now.)
// 0x8A0E0 InitBoardLayout: no arguments, realigns the frame, calls out.
void InitBoardLayout()
{
    CVec4 al;
    al.x = 1.0f;
    g_rfEsc[2] = &al;
    g_rfClob();
}
// 0xECB60 PrepareRowBackgrounds: this and c, d, flag, e, f on the stack (ret 0x18), a=EAX, b=ECX; realigns the frame.
bool CB3TableComponent::PrepareRowBackgrounds(const CVec2 *c, const CVec2 *b, int a, const CVec2 *d, bool flag, const void *e, CFeSpriteDef **f)
{
    CONV_STACK_THIS(); CONV_STACK(c); CONV_STACK(d); CONV_STACK(flag); CONV_STACK(e); CONV_STACK(f);
    // a is stored first and the aligned local comes after the call, else a and b swap registers (h1l; not in the conv line)
    g_rfSink[11] = a;
    g_rfClob();
    CVec4 al;
    al.x = 1.0f;
    g_rfEsc[7] = &al;
    g_rfSink[12] = (int)b;
    g_rfSink[13] = (int)b + 1;
    g_rfSink[14] = (int)c + (int)d + flag + (int)e + (int)f;
    return true;
}
// 0x1C3A80 DrawFeCellFitA (callback; only its address is stored).
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { g_rfSink[15] = 3; }
// The board tables 0x96BA0 fills (owned by other TUs).
// SFeBoardTrack, SFeStyle, SFeBoardCell: frontend/online/boardinput.h (esc491)
SFeBoardCell g_feBoardCells[9][5];
CFeTextRecord g_feBoardRecords[9][5];
SFeGrid g_feBoardGrid;
CFeSpriteDef *g_feBoardBars[10];
static volatile float g_rfSeed = 3.0f;



void *volatile g_rfEscape3[] = { g_feBoardTracks, g_feBoardCells, g_feBoardRecords, g_feBoardGridBytes, &g_frontEndShared.m_selected };
// 0x96FE0 is real source now; its data and callees (p474_mix):
SBoardStyle g_feBoardStyles[5];
SFeStyle g_feBoardStyleTemplate;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_feBoardStyleTemplate
void *volatile g_rfEscape4[] = { g_feBoardTexts, g_feBoardStyles };
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
static void __fastcall RfUtf8Sink(int a, const char *src) { g_rfSink[16] += *src + a; }
PIN_FUNC(RfUtf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_rfEsc[3] = dst;
    RfUtf8Sink(1, src);
    g_rfClob();
    g_rfSink[16] += size;
}
// 0x75950 CFeTextRecord::operator= (this=EAX, o=ECX): the real body (src/frontend/screens/scoreboard.cpp), as a
// COMDAT (i6o: 0x96FE0 saves the EAX pointer over the call, so its caller treats EAX as clobbered).
extern inline __declspec(noinline) CFeTextRecord &CFeTextRecord::operator=(const CFeTextRecord &o)
{
    m_shadowColour = o.m_shadowColour;
    m_shadowOffset = o.m_shadowOffset;
    m_outlineSize = o.m_outlineSize;
    m_colour = o.m_colour;
    m_pivot = o.m_pivot;
    m_scale = o.m_scale;
    m_height = o.m_height;
    m_font = o.m_font;
    m_text = o.m_text;
    m_style = o.m_style;
    return *this;
}
// 0x8A340 / 0x8A610 (callbacks; only their addresses are stored).
struct SPromptOwner;
struct SPromptText;
void DrawPromptText(const CVec2 *, const CVec2 *, unsigned short *, const SPromptOwner *, const SPromptText *) { g_rfSink[17] = 4; }
void FeTextBoxSize(CVec2 *, int, SFeTextBox *) { g_rfSink[18] = 5; }
// 0x2C080 FormatWithText: name=ECX, dst and fmt on the stack, cdecl.
void FormatWithText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_rfSink[6] = 1 << (int)&name;
    g_rfEsc[4] = dst;
    g_rfEsc[5] = (void *)fmt;
    g_rfEsc[6] = (void *)name.text;
    g_rfClob();
}
// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits and separator on the stack (caller pops).
#include "common/inttowstr_comdat.h"
// 0x5AA60 CHudSprite::SetPromptText: the real body (m1l: 0x97520 9 -> 0).
#include "common/setprompttext_real.h"
