// Harness driver for src/frontend/widgets/widgets_002.cpp (the tally widget's helpers).
#include "frontend/fetally.h"
#include "frontend/feicons.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/leafclob.h"
#include "common/align.h"
#include "audio/sfxplayer.h"

static void (*volatile g_clob)();
static volatile int g_sk[16];
static CVec2 *volatile g_al;
#define ALIGNED_FRAME() CVec2 al_v(1.0f, 2.0f); g_al = &al_v


CFeTexDict    g_feTexDict;
extern float g_fe_56FB98, g_fe_56FBC4, g_fe_56FBE8, g_fe_56FC40;
float         g_audioTime;              // 0x004AE200
CFont        *g_font;
CVec4         g_feColourOne;
CB3HUDManager g_hudManager;
// esc336: g_fe_56FB98/BC4/BE8/C40 escaped again (esc305 had removed them as DIRECT-RW; 0xB7E60 went 245 -> 278 without them).
// esc567 (tools/escprune.py): g_fe_56FBE8 un-escaped again: 0xB7E60 245 -> 225 (esc336's measurement predates later fixes).
void *volatile g_escape002[] = { &g_feTexDict.m_layers, &g_font, &g_feColourOne, &g_hudManager.white, &g_audioTime, &g_fe_56FB98, &g_fe_56FBC4, &g_fe_56FC40 };

// 0x1C68C0 FeFree out of line (mem=EAX, layer=ECX, this on the stack, ret 4).
void CFeTexDict::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    FreeInline(mem, layer);
}
// 0x1C6850: this=ECX, layer=EAX, parent on the stack (ret 4); a leaf like the real one.
CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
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

// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
static volatile float g_promptSinkF;
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float height, int d,
                               float maxWidth)
{
    CONV_STACK(pos); CONV_STACK(pivot); CONV_STACK(colour); CONV_STACK(a); CONV_STACK(b);
    CONV_STACK(c); CONV_STACK(height); CONV_STACK(d); CONV_STACK(maxWidth);
    g_sk[8] = *(int *)font;
    g_sk[8] += *text;
    g_clob();
    g_promptSinkF = *(float *)font;
    g_promptSinkF = *(float *)font + 1.0f;
    g_promptSinkF = *(float *)font + 2.0f;
    g_promptSinkF = *(float *)font + 3.0f;
    g_promptSinkF = *(float *)font + 4.0f;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_sk[8]; i++)
        g_clob();
}

CSfxPlayer g_sfx;                       // 0x00411560
void *volatile g_escapeSfx002[] = { &g_sfx };
// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_sk[14] = channel;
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
CVec2 g_2dCorners[508], g_2dUVs[508];
C2DTexture *g_2dTexture, *g_2dBoundTexture;
unsigned int g_2dBatchCount;
CTexDict *g_hudTextures;
void *volatile g_escape2d002[] = { g_2dCorners, g_2dUVs, &g_hudTextures };
void Flush2D() { g_clob(); }
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    g_sk[12] = (int)palette + stage;
    g_clob();
}
PIN_FUNC(D3DDevice_SetPalette);
// esc100: the game's order (corners stored first = EAX, colour pinned to ECX by a shift count).
int g_rectsColourShift;
void Draw2DRects(const C2DColour *colour, const CVec2 *origin, const CVec2 *corners, int count, const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    ALIGN_NEED();
    g_sk[13] = (int)corners;
    g_rectsColourShift <<= (int)colour;
    g_clob();
    g_sk[13] = (int)origin + count + (int)uvs;
}
void Set2DMode(int mode)
{
    g_sk[12] = mode;
    g_clob();
    g_sk[12] += mode;
}
// esc363: the game shape (src/track/track_006.cpp: this kept across the per-entry calls, name re-read
// from the stack); the g_sk/g_clob() form took this in EAX, caller-pop.
CTexture *CTexDict::Find(const char *name)
{
    CONV_STACK(name);
    for (int i = 0; i < count; i++) {
        CTexture *t = entries[i].tex;
        g_sk[11] = (int)t + (int)name;
        g_clob();
        if (g_sk[13] == 0)
            return t;
    }
    return 0;
}
// esc514: `extern inline` as in src (a COMDAT callee is clobber-all for its callers; replaces esc512's CLOB_XMM_ALL).
extern inline UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    // esc363: the matched src/cg1/string/string_001.cpp leaf body (the game's is a leaf; the opaque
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
    t->RebuildPair(a, b, c);
}

static __declspec(noinline) void UpdateCaller(CFeTallyObj *t, float dt)
{
    ALIGNED_FRAME();
    ((CFeTally *)t)->Update(dt);
}

// 0xB5770 C_vt_003AB488::Open: Init's one caller; it realigns for itself and gives Init no aligned entry
// (Init realigns with `and esp,-8`). Layers come from registers, not constants. HarnessEntry is a
// provider, so a direct caller would be AE: reach Init through a pointer instead (esc254 from ddc).
static CFeTallyObj *g_initTally;
// esc307: the pointer call sits in its own not-aligned helper; taken inside HarnessEntry (aligned) the address
// was an aligned edge (R7c), Init became AE and lost its `and esp,-8`.
static __declspec(noinline) void InitTallyCall()
{
    ALIGN_UNTRUSTED_CALL(g_initTally->Init(&g_feTexDict, g_initTally->m_layerW + 1, g_initTally->m_layerW));
}

// TallyStartRow 0xB5D80 is declared in frontend/C_vt_003AB488.h.
// 0x73042 in C_vt_003AC0A4::Func_72FE0: the row queue's columns (kind +0x04, arg +0x78, value +0xEC)
// indexed by the row: push value; ecx = arg; eax = kind; edx = &g_widgetMgr.m_w6468 (0x556398), so the
// widget is raw storage at a link-time constant address like the original's (esc255 from ddc).
static char g_tallyWidgetStorage[sizeof(C_vt_003AB488)];
void *volatile g_escapeTallyWidget[] = { g_tallyWidgetStorage };
// 0x72FE0 is entered aligned and pads its call (`push ecx`), so TallyStartRow, FeTallySetMode and their
// callees run aligned (FeTallySetMode's `sub esp,0x18`); reached from a provider. FeTallySetMode's only
// callers are TallyStartRow's nine calls, so the driver does not call it.
static __declspec(noinline) void StartRowCaller(char *queue, int i)
{
    ALIGN_NEED();
    TallyStartRow(((int *)(queue + 4))[i], (C_vt_003AB488 *)g_tallyWidgetStorage, ((int *)(queue + 0x78))[i],
                  ((int *)(queue + 0xEC))[i]);
}
static __declspec(noinline) void StartRowProvider(char *queue, int i)
{
    ALIGN_PROVIDER();
    StartRowCaller(queue, i);
}

extern "C" __declspec(dllexport) void HarnessEntry(C_vt_003AB488 *w, int parent, const wchar_t *text,
                                                   int mode, int idx)
{
    CFeTallyObj *t = (CFeTallyObj *)&w->m_tally;
    FeTallyAwardRows(mode, idx, w);     // 0xB5E0B
    w->ResetTally();
    w->FreeRows();
    g_sk[0] = w->GetCount(mode);
    g_sk[1] = FeTallyPoints(mode);
    g_sk[2] = w->AddPoints(mode, idx);
    g_initTally = t;
    InitTallyCall();
    t->FreeSprites();
    t->ShowCentre(parent, false, text);
    t->ShowLeft(parent, false, text);
    t->ShowRight(parent, false, text);
    // esc88: no direct AddTallyRow (0xB6D00) calls here; the game's only callers are the two in 0xB6BB0.
    t->Rebuild(parent, idx);
    RebuildPairCaller(t, idx, parent, mode);
    t->FreeSprites();
    UpdateCaller(t, g_audioTime);
    StartRowProvider((char *)text, idx);        // 0x73042: type=EAX, arg=ECX, tally=EDX, extra pushed
}
