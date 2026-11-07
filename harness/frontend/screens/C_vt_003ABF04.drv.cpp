// Harness driver for src/frontend/screens/C_vt_003ABF04.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#define SS_GLOBALS
#define SS_ALIGNED_CALLEE
#define SS_FADE
#define SS_PLAY
#define SS_POLL
#define SS_R7B
#define SS_SETTEXT
#define SS_REFRESH
#define SS_SETPROMPT
#define SS_PROMPTTEXTS
#include "screen_standins.h"
#include "p23_standins.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "hud/hudwidget.h"
#include "frontend/C_vt_003AC150.h"
#include "frontend/fetextrecord.h"
#include "game/racers.h"
#include "core/rdataconst.h"
extern const float g_k3925A4 = 1.4f;
extern const float g_k3A795C = 25.0f;
extern const float g_k3A1234 = 115.0f;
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
CSnapSession *g_session;
SOnlineBoardRow g_onlineBoard[8];
// [5]: the source reads g_onlinePlayers[4] (0x4AED44 = g_game.input.m_b38 in the game); without storage for it the
// read landed on whatever the harness linked next (g_timeStep after esc647's rename: a false address-map conflict)
COnlinePlayerInput g_onlinePlayers[5];
signed char g_onlineActivePlayer;
bool g_fe_5A3759, g_fe_5A375A;
unsigned short *g_feTextHeap;
// g_fe_56D810: defined in src/frontend/screens/C_vt_003ABF04.cpp (tools/datadefs.py)
char g_fe_467738[16];
// 0x8A0E0's tables (defined here: the layouts are in src/frontend/screens/C_vt_003ABF04.cpp).
struct SFeCell { float a; float b; bool c; };
// SFeStep: frontend/online/screens_C_vt_003ABF04.h (esc491)
struct SFeStyle { CVec4 colour; CVec2 a; CVec2 b; float size; CFont *f; int m28, m2c, m30; };
char g_fe_468678[64] = { 1 };
char g_gapB[64] = { 1 };
SFeCell g_fe_467980[14];
char g_gapA[64] = { 1 };
SFeStep g_fe_467760[9][5];
SFeStyle g_fe_56D660;
SFeStyle g_fe_56D870;
// 0x8B440 BoardRowText: the board records, the template, the row text ids and the two callbacks.
CFeTextRecord g_fe_56C850[9][5];
CFeTextRecord g_fe_56D850;
CVec4 g_feCaptionColour;
float g_fe_56DF94;
extern const int g_fe_3926E0[8];
const int g_fe_3926E0[8] = { 0x40a00000, 0x24b, 0x24c, 0x24d, 0x24e, 0x24f, 0x250, 0x251 };
CRaceState g_raceState;
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { g_ssSink[20] = 1; g_ssClob(); }
void FeDrawCellTextA(CVec2 *out, int unused, CFeStyledCell *cell) { g_ssSink[21] = 1; g_ssClob(); }
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56DF94
void *volatile g_bdEscape[] = { g_fe_56C850, &g_fe_56D850, &g_feCaptionColour, &g_raceState,
                                (void *)DrawFeCellFitA, (void *)FeDrawCellTextA };
char g_feCameraTarget[16];
CVec4 g_feColourSelected;
CFont *g_font;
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
bool CB3PromptsComponent::Func_D4700(unsigned __int64 ab, int c)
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
void CB3BackgroundComponent::Update()
{
    SS_NEED();
    g_ssClob();
    m_fade += m_fadeTime;
    m_fadeTime = 2.0f;
}
void __stdcall BoardShow(C_vt_003ABF04 *screen) { CONV_STACK(screen); CVec4 v16; g_bsAlign16 = &v16; g_ssSink[3] = (int)screen; g_ssClob(); }
void __stdcall BoardApply(SBoardFlag flag) { CONV_STACK(flag); SS_ALIGNED_FRAME(); g_ssSink[4] = *(int *)&flag; g_ssClob(); }
void MarkPlayersPending2() { g_ssClob(); }
// 0x2B100 / 0x2B220 (no arguments, call out), 0xCD190 (this=EAX, text=EDX).
void MarkPlayersPending() { g_ssClob(); g_ssSink[24] = 1; }
void MarkPlayersPending4() { g_ssClob(); g_ssSink[24] = 4; }
float g_timeStep;
static void __fastcall SsSinkText(int a, int b) { g_ssSink[28] = a + b; g_ssClob2(); }
PIN_FUNC(SsSinkText);
void C_vt_003AB5A0::Func_CD190(const unsigned short *text) { SsSinkText(*(int *)((char *)this + 0x84), (int)text); }

// 0xCCC90 (this=ECX), 0xED140 (this=ECX), 0xED6C0 (this on the stack, ret 4), 0xECB60.
void C_vt_003AB5A0::Func_CCC90() { ((CSsPinned *)this)->Touch(); g_ssSink[5] = 1; }
void CB3TableComponent::Func_ED140() { SS_ALIGNED_FRAME(); ((CSsPinned *)this)->Touch(); g_ssSink[6] = 1; }
void CB3TableComponent::Func_ED6C0() { CONV_STACK_THIS(); SS_ALIGNED_FRAME(); g_ssSink[7] = m_10; g_ssClob(); }
bool CB3TableComponent::Func_ECB60(int a, void *c, void *b, void *d, bool flag, const void *e, const void *f)
{
    CONV_STACK_THIS(); CONV_STACK(c); CONV_STACK(d); CONV_STACK(flag); CONV_STACK(e); CONV_STACK(f);
    g_ssSink[8] = a;
    g_ssClob();
    g_ssSink[10] = (int)b;
    g_ssSink[11] = (int)b + 1;
    g_ssSink[9] = (int)c + (int)d + flag + (int)e + (int)f;
    return true;
}

// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
static void (*volatile g_promptClobber)();
static volatile int g_promptSink;
static volatile float g_promptSinkF;
// esc52: pointer params on the stack via `volatile`, not CONV_STACK (which escapes the caller's locals).
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *volatile pos, const CVec2 *volatile pivot,
                               const CVec4 *volatile colour, int a, int b, int c, float height, int d,
                               float maxWidth)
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
void UpdateOnlineScreen(COnlineScreen3ABF84 *screen, COnlinePlayerInput *player);

void C_vt_003ABF04::Slot0() {}
void C_vt_003ABF04::Slot1() {}
C_vt_003ABF04 g_screen;
void (*volatile g_keepSize)(CVec2 *, int, SFeTextBox *) = FeTextBoxSize;
void *volatile g_escape[] = { &g_onlineBoard, &g_widgetMgr.m_w49D0.m_active, g_netSessionStorage, &g_session, &g_feTextHeap,
                              g_fe_56D810, g_fe_467738, g_onlinePlayers, &g_fe_5A3759, &g_fe_5A375A, &g_textBank };

// Other callers of the aligned callees (the game's callers hold aligned frames too).
__declspec(noinline) void AlignedCallerA(C_vt_003ABF04 *s, int n)
{
    SS_ALIGNED_FRAME();
    BoardShow(s); BoardApply(SBoardFlag()); g_widgetMgr.m_w49D0.Func_ED140(); BoardShow2();
    g_ssSink[12] = n;
}
__declspec(noinline) void AlignedCallerB(C_vt_003ABF04 *s, int n)
{
    SS_ALIGNED_FRAME();
    g_widgetMgr.m_w49D0.Func_ED140(); BoardApply(SBoardFlag()); BoardShow(s);
    g_ssSink[13] = n;
}
__declspec(noinline) void CallBoardOpen(C_vt_003ABF04 *s, int n)
{
    Func_8B210(n, s);
}
// esc30: the aligned frame lives in its own helper so the ALIGN_UNTRUSTED_CALL below really is untrusted (esc29).
__declspec(noinline) void AlignedHelper(COnlineScreen3ABF84 *s, int n, float v, UTF16 *dst, const SOnlineBoardRow *row)
{
    SS_ALIGNED_FRAME();
    AlignedCallerA(&g_screen, n);
    AlignedCallerB(&g_screen, n);
    CScreenItemI14 *item = &g_screen;
    item->Slot2(n);
    item->Slot3((int)row);
    s->ApplyDecrease((int)row);
    s->Open(n);
    s->PollPrompts();
    s->PollPromptsReady();
    s->PollCountdown();
    s->Func_8B0B0();
    InitBoardLayout();
    BoardRowText();
    UpdateOnlineScreen(s, &g_onlinePlayers[g_onlineActivePlayer]);
    s->ResetDetail((const COnlinePlayerInput *)row);
    FormatTextNumber(dst, n, v);
    if (!AllPlayersReady())
        g_ssSink[10] = 1;
}
// 0x8A340: no direct callers (called through a pointer): address taken, args from globals.
struct SPromptOwner;
struct SPromptText;
void DrawPromptText(const CVec2 *anchor, const CVec2 *maxSize, unsigned short *buf,
                    const SPromptOwner *owner, const SPromptText *item);
void (*volatile g_keepDrawPrompt)(const CVec2 *, const CVec2 *, unsigned short *, const SPromptOwner *,
                                  const SPromptText *) = DrawPromptText;

extern "C" __declspec(dllexport) void HarnessEntry(COnlineScreen3ABF84 *s, int n, float v, UTF16 *dst, const SOnlineBoardRow *row)
{
    AlignedHelper(s, n, v, dst, row);
    ALIGN_UNTRUSTED_CALL(Func_8B210(g_ssSink[3], &g_screen));
}
