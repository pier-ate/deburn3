// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
// Harness driver for src/frontend/screens/groupboard.cpp.
#define SS_GLOBALS
#define SS_ALIGNED_CALLEE
#define SS_R7B
#define SS_FADE
#define SS_PLAY
#define SS_POLL
#define SS_SETTEXT
#define SS_REFRESH
#define SS_SETPROMPT
#define SS_PROMPTTEXTS
#include "screen_standins.h"
#include "frontend/online/boardinput.h"
#include "frontend/online/crashboard.h"
#include "cg1/wstring.h"
#include "frontend/fetext.h"
#include "frontend/fetextrecord.h"
#include "game/racers.h"
extern char g_feBoardBars[16];
// SFeBoardTrack, SFeStyle, SFeBoardCell:frontend/online/boardinput.h (esc491)
SFeBoardTrack g_feBoardTracks[14];
extern CFeTextRecord g_feBoardRecordTemplate;
extern CFeTextRecord g_feBoardRecords[9][5]; // q33x: boardinput.cpp's
extern char g_feBoardWorkText[];
char g_feBoardWorkText[72];                   // q33x: boardbase.cpp's
char g_fe_56C880[0x1000], g_fe_56C884[0x1000], g_fe_56C898[0x1000];
const char *g_fe_56C988, *g_fe_56C9D8;

void *volatile g_p30Escape[] = { g_feBoardGridBytes, g_feBoardTracks, g_feBoardCells, &g_feBoardRecordTemplate, g_feBoardRecords, &g_raceState,
                                 &g_textBank };
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { g_ssClob(); }
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { g_ssClob2(); g_ssSink[12] = 2; }
// BoardApply's data and callees.
struct CTexture;
SOnlineBoardRow g_onlineBoard[8];
UTF16 g_feBoardTexts[9][5][35];
int g_hudIconTextures[17];
UTF16 g_minusSign = '-';
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_strikePipTexture
void *volatile g_p30Escape2[] = { g_feBoardTexts, &g_feFade.m_caption,&g_feFade.m_selected };
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack.
// w49q: the real 0x1B2C60 body, plain (not COMDAT): LTCG then knows it writes only EAX/ECX/EDX and memory through dst,
// as the game's callers do (0x8BFF0 keeps the template colour in XMM0 across it).
static const UTF8 kTrail30[256] = {
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 3,3,3,3,3,3,3,3,4,4,4,4,5,5,5,5
};
static const unsigned long kOffs30[6] = { 0x00000000UL, 0x00003080UL, 0x000E2080UL, 0x03C82080UL, 0xFA082080UL, 0x82082080UL };
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    while (*src != 0 && size > 1) {
        unsigned long ch = 0;
        int extra = kTrail30[(UTF8)*src];
        switch (extra) {
        case 3: ch += (UTF8)*src++; ch <<= 6;
        case 2: ch += (UTF8)*src++; ch <<= 6;
        case 1: ch += (UTF8)*src++; ch <<= 6;
        case 0: ch += (UTF8)*src++;
        }
        *dst++ = (UTF16)(ch - kOffs30[extra]);
        size--;
    }
    *dst = 0;
}
// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits and separator on the stack (caller pops).
// w49q: IntToWStr / FormatTime / Min keep the opaque clobber stand-ins: with exact callee write sets (leafclob.h)
// the second and third loops hoist their CVec2 constants into XMM2-5, which the game's loops do not (622 vs 615).
#include "common/inttowstr_comdat.h"
// 0x114E0 Min (cdecl, both on the stack), called out of line by BoardApply. The real 0x114E0 is the
// out-of-line COMDAT copy of maths.h's asm Min, so callers assume the full clobber set (R8, esc172/esc174).
extern "C" int __cdecl Min_114E0(int a, int b) { g_ssSink[19] = a; g_ssClob(); return b; }
PIN_FUNC(Min_114E0);
// 0x63FD0 FormatTime: seconds=XMM0, out on the stack.
static volatile float g_ftF[2];
static __declspec(noinline) void XmmBusyHi()   // w49v: clobbers XMM1..XMM7 only, so a float held over it stays in XMM0
{
    __asm xorps xmm1, xmm1 __asm xorps xmm2, xmm2 __asm xorps xmm3, xmm3 __asm xorps xmm4, xmm4
    __asm xorps xmm5, xmm5 __asm xorps xmm6, xmm6 __asm xorps xmm7, xmm7
}
void FormatTime(UTF16 *out, float seconds)
{
    CONV_STACK(out);
    g_ftF[0] = seconds;            // esc352 had it on the stack (game XMM0); (int)(seconds * seconds) for XMM0 scored 0x8BFF0 741 -> 747
    XmmBusyHi();
    g_ftF[1] = seconds;
    g_ssClob();
    out[0] = 0;
}
void FeGetCellTextSizeA(CVec2 *out, int unused, CFeStyledCell *cell) { g_ssClob2(); }
// 0xED6C0 (this on the stack, ret 4), 0xECB60 (this and five arguments on the stack, a=EAX, b=ECX, ret 0x18).
void CB3TableComponent::FitToText() { CONV_STACK_THIS(); SS_ALIGNED_FRAME(); g_ssSink[7] = (int)m_panel; g_ssClob(); }
bool CB3TableComponent::PrepareRowBackgrounds(const CVec2 *c, const CVec2 *b, int a, const CVec2 *d, bool flag, const void *e, CFeSpriteDef **f)
{
    CONV_STACK_THIS(); CONV_STACK(c); CONV_STACK(d); CONV_STACK(flag); CONV_STACK(e); CONV_STACK(f);
    // a is stored first, the aligned local comes after the call: its address in EAX at entry swaps the registers of a and b
    // (h1l; the conv line does not show it).
    g_ssSink[8] = a;
    g_ssClob();
    SS_ALIGNED_FRAME();
    g_ssSink[10] = (int)b;
    g_ssSink[11] = (int)b + 1;
    g_ssSink[9] = (int)c + (int)d + flag + (int)e + (int)f;
    return true;
}
void CB3RoadRageResultsPage::Update() {}
void CB3RoadRageResultsPage::Release() {}
static CB3RoadRageResultsPage g_screen;

// 0x1C1930 Draw2DSprite (the draw callback SetImage stores), 0x1C19A0 SetImage (the real body).
void Draw2DSprite(CFeSprite *spr, void *ctx) { ASM_OPAQUE(); g_ssSink[26] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"
#include "p23_standins.h"
#include "hud/hudwidget.h"
#include "frontend/afterrace.h"
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"

struct SBoardIconCtx { char raw[0x50]; };       // the layouts are in the source file
extern SBoardIconCtx g_feBoardIconRows[8];            // q33x: groupboard.cpp's
void *volatile g_p30Escape3[] = { g_feBoardIconRows };
struct SBoardTint { char raw[0x40]; };
void __cdecl BoardIconStrip(const CVec2 *origin, const CVec2 *scale, int unused, const SBoardTint *tint,
                            const SBoardIconCtx *ctx);
void *volatile g_stripPin = (void *)&BoardIconStrip;      // a callback: keeps the declared convention
static CVec2 g_stripOrigin, g_stripScale;
static SBoardTint g_stripTint;
static SBoardIconCtx g_stripCtx;
void *volatile g_stripEscape[] = { &g_stripOrigin, &g_stripScale, &g_stripTint, &g_stripCtx };

extern "C" __declspec(dllexport) void HarnessEntry()
{
    ALIGN_PROVIDER();               // 0x8B210 realign16, 0x8B300 realign8
    BoardShow(&g_screen);
    BoardApply(g_ssSink[19] != 0);
    BoardIconStrip(&g_stripOrigin, &g_stripScale, 0, &g_stripTint, &g_stripCtx);
}

// ---- the driver of from boardinput.cpp (tools/filemerge.py --move) ----
extern const float g_k3A795C = 25.0f;
extern const float g_k3A1234;
extern const float g_k3A7950 = 20.0f;
void BoardRowText();                            // 0x8B440

extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")

CPromptButtons g_promptButtons[16];
int            g_buttonTextIds[10];
// esc284: g_promptButtons unescaped (game: R283 W0 A0): void *volatile g_p394Escape[] = { g_promptButtons };
// 0xFD660 CNetSession::IsGameOwner: this=ESI (kept), calls out.
bool CNetSession::IsGameOwner() { g_ssClob(); g_ssSink[24] = m_numPlayers; g_ssSink[25] = m_localPlayerId; return m_active; }
// g_feBoardGridBytes: defined in src/frontend/screens/boardinput.cpp (tools/datadefs.py)
extern char g_feBoardBars[];
// SFeBoardCell: frontend/online/boardinput.h (esc491)
extern char g_feBoardWorkText[];
char g_gapB[64] = { 1 };
char g_gapA[64] = { 1 };
extern SFeBoardCell g_feBoardCells[][5];
extern CFeTextRecord g_feBoardRecordTemplate;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56DF94
void *volatile g_bdEscape[] = { g_feBoardRecords, &g_feBoardRecordTemplate, &g_feFade.m_caption, &g_raceState,
                                (void *)DrawFeCellFitA, (void *)FeGetCellTextSizeA };
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
static void *volatile g_crtEsc[8];

// CRT qsort (0x2434C0, outside LTCG): cdecl, pointer arguments escape.
extern "C" void __cdecl qsort(void *base, size_t n, size_t size, int (__cdecl *cmp)(const void *, const void *))
{
    g_crtEsc[0] = base;
    g_ssSink[0] = n + size;
    g_ssSink[1] = cmp(base, (char *)base + size);
}
PIN_FUNC(qsort);

// 0x589E0: value=EAX, dst/fmt on the stack, caller-pop; calls out.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_ssSink[2] = *value + 1;
    g_ssClob();
    g_ssPtr = (float *)dst;
    g_ssPtr = (float *)fmt;
}

// 0xD4700: this, a, b on the stack, c=EDX (as SS_D4700), with an aligned local.
static void __fastcall SsSinkFast(int a, int b) { g_ssSink[8] = a + b; g_ssClob2(); }
PIN_FUNC(SsSinkFast);
bool CB3PromptsComponent::Prepare(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS(); CONV_STACK(ab);
    SS_ALIGNED_FRAME();
    SsSinkFast(0, c);
    g_ssSink[9] = a + b + (int)this;
    return true;
}
// 0xD5AD0 CB3PromptsComponent::Release: this=ECX, calls out (aligned callee).
void CB3PromptsComponent::Release() { SS_ALIGNED_FRAME(); ((CSsPinned *)this)->Touch(); g_ssSink[11] = 1; }
// 0x8BD20 / 0x8BFF0 / 0x8AFF0.
static CVec4 *volatile g_bsAlign16;
// 0xB9C30 / 0xBA100 CB3BackgroundComponent::Start / Update (this=ESI); Start holds a 16-aligned local.
void CB3BackgroundComponent::Start(int mode)
{
    CONV_STACK(mode);
    CVec4 v16; g_bsAlign16 = &v16;
    g_ssClob();
    m_style = (char)mode;
    m_fade = 1.0f;
}
void CB3BackgroundComponent::LayPattern()
{
    SS_NEED();
    g_ssClob();
    m_fade += m_fadeTime;
    m_fadeTime = 2.0f;
}
void MarkPlayersPending2() { g_ssClob(); }
// 0x2B100 / 0x2B220 (no arguments, call out), 0xCD190 (this=EAX, text=EDX).
void MarkPlayersPending() { g_ssClob(); g_ssSink[24] = 1; }
void MarkPlayersPending4() { g_ssClob(); g_ssSink[24] = 4; }
static void __fastcall SsSinkText(int a, int b) { g_ssSink[28] = a + b; g_ssClob2(); }
PIN_FUNC(SsSinkText);
void CB3MessageBoxComponent::SetText(const unsigned short *text) { SsSinkText(*(int *)((char *)this + 0x84), (int)text); }

// 0xCCC90 (this=ECX), 0xED140 (this=ECX), 0xED6C0 (this on the stack, ret 4), 0xECB60.
void CB3MessageBoxComponent::DoRelease() { ((CSsPinned *)this)->Touch(); g_ssSink[5] = 1; }
void CB3TableComponent::DoRelease() { SS_ALIGNED_FRAME(); ((CSsPinned *)this)->Touch(); g_ssSink[6] = 1; }

// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
static void (*volatile g_promptClobber)();
static volatile int g_promptSink;
static volatile float g_promptSinkF;
// esc52: pointer params on the stack via `volatile`, not CONV_STACK (which escapes the caller's locals).
void CHudSprite::SetPromptText(CFont *font, const CVec2 *volatile pos, const CVec2 *volatile pivot, const CVec4 *volatile colour, int a, int b, int c, float height, const wchar_t *text, int d, float maxWidth)
{
    CONV_STACK(a); CONV_STACK(b);
    CONV_STACK(c); CONV_STACK(height); CONV_STACK(d); CONV_STACK(maxWidth);
    g_promptSink = (int)font->baseline;
    g_promptSink += *text;
    g_promptSinkF = pos->x + pivot->y + colour->z;
    g_promptClobber();
    g_promptSinkF = font->baseline;
    g_promptSinkF = font->baseline + 1.0f;
    g_promptSinkF = font->baseline + 2.0f;
    g_promptSinkF = font->baseline + 3.0f;
    g_promptSinkF = font->baseline + 4.0f;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_promptSink; i++)
        g_promptClobber();
}

// 0x8AC70: this=EAX, player on the stack, ret 4; calls out.
void UpdateOnlineScreen(CB3OnlineCrashResultsPage *screen, CPad *player);
extern CB3RoadRageResultsPage g_screen;
void (*volatile g_keepSize)(CVec2 *, int, SFeTextBox *) = FeTextBoxSize;
void *volatile g_escape[] = { &g_onlineBoard, &g_widgetMgr.m_table.m_active, g_netSessionStorage, &g_session, &g_feFade.m_strings.m_next,
                              g_feBoardGridBytes, g_feBoardBars, g_onlinePlayers, &g_onlineStage, &g_onlineMenus, &g_textBank };

// Other callers of the aligned callees (the game's callers hold aligned frames too).
__declspec(noinline) void AlignedCallerA(CB3RoadRageResultsPage *s, int n)
{
    SS_ALIGNED_FRAME();
    BoardShow(s); BoardApply(g_ssSink[19] != 0); g_widgetMgr.m_table.DoRelease(); BoardLeave();
    g_ssSink[12] = n;
}
__declspec(noinline) void AlignedCallerB(CB3RoadRageResultsPage *s, int n)
{
    SS_ALIGNED_FRAME();
    g_widgetMgr.m_table.DoRelease(); BoardApply(g_ssSink[19] != 0); BoardShow(s);
    g_ssSink[13] = n;
}
__declspec(noinline) void CallBoardOpen(CB3RoadRageResultsPage *s, int n)
{
    PrepareRoadRageResultsPage(n, s);
}
// esc30: the aligned frame lives in its own helper so the ALIGN_UNTRUSTED_CALL below really is untrusted (esc29).
__declspec(noinline) void AlignedHelper(CB3OnlineCrashResultsPage *s, int n, float v, UTF16 *dst, const SOnlineBoardRow *row)
{
    SS_ALIGNED_FRAME();
    AlignedCallerA(&g_screen, n);
    AlignedCallerB(&g_screen, n);
    CScreenItemI14 *item = &g_screen;
    item->AddRow((const SOnlineBoardRow *)n);
    item->ReplaceRow(row);
    s->StoreRow(row);
    s->Open(n);
    s->PollQuitPrompt();
    s->PollLeaveEarlyPrompt();
    s->PollCountdown();
    s->UpdateAutoLeave();
    InitBoardLayout();
    BoardRowText();
    UpdateOnlineScreen(s, &g_onlinePlayers[g_onlineActivePlayer]);
    s->UpdateWaitOthers((const CPad *)row);
    FormatTextNumber(dst, n, v);
    if (!NobodyRacing())
        g_ssSink[10] = 1;
}
// 0x8A340: no direct callers (called through a pointer): address taken, args from globals.
struct SPromptOwner;
struct SPromptText;
void DrawPromptText(const CVec2 *anchor, const CVec2 *maxSize, unsigned short *buf,
                    const SPromptOwner *owner, const SPromptText *item);
void (*volatile g_keepDrawPrompt)(const CVec2 *, const CVec2 *, unsigned short *, const SPromptOwner *,
                                  const SPromptText *) = DrawPromptText;

extern "C" __declspec(dllexport) void HarnessEntry_C_vt_003ABF04_8B210(CB3OnlineCrashResultsPage *s, int n, float v, UTF16 *dst, const SOnlineBoardRow *row)
{
    AlignedHelper(s, n, v, dst, row);
    ALIGN_UNTRUSTED_CALL(PrepareRoadRageResultsPage(g_ssSink[3], &g_screen));
}
