// Harness driver for src/frontend/widgets/widgets_002.cpp (the tally widget's helpers).
#include "frontend/fetally.h"
#include "frontend/feicons.h"
#include "common/conv.h"
#include "common/pin.h"
#include "audio/sfxplayer.h"

static void (*volatile g_clob)();
static volatile int g_sk[16];
static CVec2 *volatile g_al;
#define ALIGNED_FRAME() CVec2 al_v(1.0f, 2.0f); g_al = &al_v


CFeHeapLayer *g_feHeapLayers;
CFeTexDict    g_feTexDict;
extern float g_fe_56FB98, g_fe_56FBC4, g_fe_56FBE8, g_fe_56FC40;
float         g_audioTime;              // 0x004AE200
CFont        *g_font;
CVec4         g_feColourOne;
CVec4         g_hudWhite;
void *volatile g_escape002[] = { &g_feHeapLayers, &g_font, &g_feColourOne, &g_hudWhite, &g_audioTime, &g_fe_56FB98, &g_fe_56FBC4, &g_fe_56FBE8, &g_fe_56FC40 };

// 0x1C68C0 FeFree out of line (mem=EAX, layer=ECX, this on the stack, ret 4).
void CFeTexDict::Free(void *mem, int layer)
{
    CONV_STACK_THIS();
    FreeInline(mem, layer);
}
// 0x1C6850: this=ECX, layer=EAX, parent on the stack (ret 4); a leaf like the real one.
CFeSpriteDef *CFeTexDict::Alloc(int layer, int parent)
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

void DrawTallySprite(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_sk[11] = (int)spr; }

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

static __declspec(noinline) void SetModeCaller(CFeTallyObj *t, const wchar_t *text, int parent, int mode, int a, int b)
{
    ALIGNED_FRAME();
    FeTallySetMode(text, t, parent, text, mode, a, b);
}

static __declspec(noinline) void InitCaller(CFeTallyObj *t)
{
    ALIGNED_FRAME();
    t->Init(&g_feTexDict, 5, 4);
}

static __declspec(noinline) void InitCaller2(CFeTallyObj *t)
{
    ALIGNED_FRAME();
    t->Init(&g_feTexDict, 6, 3);
    g_sk[12] = g_sk[13];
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
    g_sk[2] = w->AddPoints(idx, mode);
    InitCaller(t);
    InitCaller2(t);
    t->FreeSprites();
    t->ShowCentre(parent, false, text);
    t->ShowLeft(parent, false, text);
    t->ShowRight(parent, false, text);
    w->AddTallyRow(mode != 0, idx, parent);
    w->AddTallyRow(false, idx, mode);
    t->Rebuild(parent, idx);
    RebuildPairCaller(t, idx, parent, mode);
    t->FreeSprites();
    UpdateCaller(t, g_audioTime);
    SetModeCaller(t, text, parent, mode, idx, parent);
}
