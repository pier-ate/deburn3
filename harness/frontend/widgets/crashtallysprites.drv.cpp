// Harness driver for src/frontend/widgets/crashtallysprites.cpp (the tally widget's helpers).
#include "core/inobject.h"
#include "frontend/fetally.h"
#include "frontend/feicons.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/leafclob.h"
#include "common/align.h"
#include "audio/sfxplayer.h"
#include "render/graphicsmgr.h"

static void (*volatile g_clob)();
static volatile int g_sk[16];
static CVec2 *volatile g_al;
#define ALIGNED_FRAME() CVec2 al_v(1.0f, 2.0f); g_al = &al_v


CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
#define g_audioTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
CB3HUDManager g_hudManager;
void *volatile g_escape002[] = { &g_frontEndShared.m_spritePool.m_layers, &g_graphicsManager.m_font, &g_hudManager.lightBlue, &g_audioTime };

// 0x1C68C0 FeFree out of line (mem=EAX, layer=ECX, this on the stack, ret 4).
// esc676: CFeSpritePool::Free = the real batch2d.cpp body (r2d6 case file).
// 0x1C6850: this=ECX, layer=EAX, parent on the stack (ret 4); a leaf like the real one.
// esc676: CFeSpritePool::Alloc = the real batch2d.cpp body (r2d6 case file).

// 0x5AA60 CHudSprite::SetPromptText: the real body (crashtallysprites.prompt.cpp, h8w: 0xB7E60 225 -> 210).

void *volatile g_escapeSfx002[] = { &g_sfx };
// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_sk[14] = (int)bank;
    g_clob();
    g_sk[14] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
// 0x141810 CSfxPlayer::PlayHBreak: this=ESI.
void CSfxPlayer::PlayHBreak()
{
    g_sk[15] = (int)this;
    g_clob();
    g_sk[15] = *(int *)this;
}

// DrawTallySprite 0xB6F90 is the real function now (src); its 2D-library callees:
// 0x1C69C0 Flush2D, D3D SetPalette, 0x1C7430 Draw2DRects (corners=EAX, colour=ECX, rest on the stack; an
// `and esp,-8` frame), 0x1C82E0 Set2DMode (mode=ESI), 0x2DDF0 CTexDict::Find (this=ESI, ret 4),
// 0x1B2EF0 IntToWStr (dst=EAX, value=ECX, two on the stack).
#include "cg1/wstring.h"
S2dScratch g_2dScratch;                 // 0x0049FAD0 corners[508], 0x004A0AB0 uvs[508]
C2DTexture *g_2dTexture, *g_2dBoundTexture;
unsigned int g_2dBatchCount;
void *volatile g_escape2d002[] = { g_2dCorners, g_2dUVs, &g_hudTextures };
// esc676: Flush2D = the real batch2d.cpp body (r2d6 case file).
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_sk[12] = (int)palette + stage;
    g_clob();
}
PIN_FUNC(D3DDevice_SetPalette);
// esc100: the game's order (corners stored first = EAX, colour pinned to ECX by a shift count).
int g_rectsColourShift;
// esc676: Draw2DRects = the real batch2d.cpp body (r2d6 case file).
// esc676: Set2DMode = the real batch2d.cpp body (r2d6 case file).
// esc363: the game shape (src/track/texdict.cpp: this kept across the per-entry calls, name re-read
// from the stack); the g_sk/g_clob() form took this in EAX, caller-pop.
// w48k: the real body (src/track/texdict.cpp) with a non-LTCG _stricmp (crashtallysprites.stricmp.nogl.cpp, as
// C_vt_003AB4C8's esc690): this=ESI as the game (the old stand-in had this=EDI: conv DIFF(regs)).
#include "../../../src/track/texdict.cpp"
// esc514: `extern inline` as in src (a COMDAT callee is clobber-all for its callers; replaces esc512's CLOB_XMM_ALL).
extern inline UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    // esc363: the matched src/cg1/string/wstring.cpp leaf body (the game's is a leaf; the opaque
    // g_clob() form had dst=ESI and value on the stack).
    UTF16 digits[16];
    int group  = 0;
    int count  = 0;
    int length = 0;
    do {
        unsigned rest = value / 10;
        digits[length] = (UTF16)(value - rest * 10 + '0');
        if (rest == 0) {
            count++;
            length++;
            break;
        }
        if (separator != 0 && ++group == 3) {
            group = 0;
            digits[++length] = separator;
        }
        count++;
        length++;
        value = rest;
    } while (count < 12);

    while (minDigits > count) {
        *dst++ = '0';
        count++;
    }
    while (length > 0)
        *dst++ = digits[--length];
    *dst = 0;
    return dst;
}
void *volatile g_pinTally = (void *)&DrawTallySprite;      // a draw callback: keeps the declared convention

static __declspec(noinline) void RebuildPairCaller(CFeTallyObj *t, int a, int b, int c)
{
    ALIGNED_FRAME();
    t->ShowIconPair(a, b, c);
}

static __declspec(noinline) void UpdateCaller(CFeTallyObj *t, float dt)
{
    ALIGNED_FRAME();
    ((CFeTally *)t)->Update(dt);
}

// 0xB5770 CB3AftermathComponent::Open: Init's one caller; it realigns for itself and gives Init no aligned entry
// (Init realigns with `and esp,-8`). Layers come from registers, not constants. HarnessEntry is a
// provider, so a direct caller would be AE: reach Init through a pointer instead (esc254 from ddc).
static CFeTallyObj *g_initTally;
// esc307: the pointer call sits in its own not-aligned helper; taken inside HarnessEntry (aligned) the address
// was an aligned edge (R7c), Init became AE and lost its `and esp,-8`.
static __declspec(noinline) void InitTallyCall()
{
    ALIGN_UNTRUSTED_CALL(g_initTally->Init(&g_frontEndShared.m_spritePool, g_initTally->m_root + 1, g_initTally->m_root));
}

// TallyStartRow 0xB5D80 is declared in frontend/crashtally.h.
// 0x73042 in CB3CrashAftermathPage::StartNextRow: the row queue's columns (kind +0x04, arg +0x78, value +0xEC)
// indexed by the row: push value; ecx = arg; eax = kind; edx = &g_widgetMgr.m_w6468 (0x556398), so the
// widget is raw storage at a link-time constant address like the original's (esc255 from ddc).
static char g_tallyWidgetStorage[sizeof(CB3AftermathComponent)];
void *volatile g_escapeTallyWidget[] = { g_tallyWidgetStorage };
// 0x72FE0 is entered aligned and pads its call (`push ecx`), so TallyStartRow, FeTallySetMode and their
// callees run aligned (FeTallySetMode's `sub esp,0x18`); reached from a provider. FeTallySetMode's only
// callers are TallyStartRow's nine calls, so the driver does not call it.
static __declspec(noinline) void StartRowCaller(char *queue, int i)
{
    ALIGN_NEED();
    TallyStartRow(((int *)(queue + 4))[i], (CB3AftermathComponent *)g_tallyWidgetStorage, ((int *)(queue + 0x78))[i],
                  ((int *)(queue + 0xEC))[i]);
}
static __declspec(noinline) void StartRowProvider(char *queue, int i)
{
    ALIGN_PROVIDER();
    StartRowCaller(queue, i);
}

extern "C" __declspec(dllexport) void HarnessEntry(CB3AftermathComponent *w, int parent, const wchar_t *text,
                                                   int mode, int idx)
{
    CFeTallyObj *t = (CFeTallyObj *)&w->m_tally;
    FeTallyAwardRows(mode, idx, w);     // 0xB5E0B
    w->ResetTally();
    w->FreeRows();
    g_sk[0] = w->BonusTexture(mode);
    g_sk[1] = FeTallyPoints(mode);
    g_sk[2] = w->AddPoints(mode, idx);
    g_initTally = t;
    InitTallyCall();
    t->FreeTexts();
    t->ShowCentre(parent, false, text);
    t->ShowLeft(parent, false, text);
    t->ShowRight(parent, false, text);
    // esc88: no direct AddTallyRow (0xB6D00) calls here; the game's only callers are the two in 0xB6BB0.
    t->ShowIcon(parent, idx);
    RebuildPairCaller(t, idx, parent, mode);
    t->FreeTexts();
    UpdateCaller(t, g_audioTime);
    StartRowProvider((char *)text, idx);        // 0x73042: type=EAX, arg=ECX, tally=EDX, extra pushed
}
