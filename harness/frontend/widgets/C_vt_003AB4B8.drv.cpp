// Harness driver for src/frontend/widgets/C_vt_003AB4B8.cpp.
#include "frontend/C_vt_003AB4B8.h"
#include "frontend/fecommon.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "common/align.h"
#include "common/leafclob.h"
#include "core/textbank.h"
#include "score/scoremessage.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"

static void (*volatile g_clob)();
static volatile int g_sk[8];
static void *volatile g_ptrEsc;
static volatile float g_fl, g_fl2;
CTextBank *g_textBank;
CFont *g_font;
CFeTextBoxParams g_feTextBoxParams;
float g_fe_570394;
float g_fe_406E10, g_fe_406E14;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_570394
void *volatile g_escB[] = { &g_textBank, &g_font };

int           g_feNextLayer;
CFeWidget    *g_feWidgets;
CFeTexDict    g_feTexDict;
CB3Game      g_game;
void *volatile g_escape4B8[] = { &g_feTexDict.m_layers, &g_feNextLayer, &g_feWidgets, &g_feTexDict.m_textureId, &g_game };
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_sk[7] = (int)spr; }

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

// 0x17750 CInput::ActivePadsConnected: this=EDX; walks the active pads.
bool CInput::ActivePadsConnected()
{
    for (char i = 0; i < kNumPlayers; i++) {
        if (m_b3b[i] && pads[padOfPlayer[i]].device->port == -1)
            return false;
    }
    return true;
}

// FormatInt 0x589E0: value=EAX, dst/fmt on the stack, caller-pop.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_sk[2] = *value + 1;
    g_clob();
    g_ptrEsc = (void *)dst;
    g_ptrEsc = (void *)fmt;
}
// 0x1C2790 SetupTextBox: this=ESI, height=XMM6, seven stack arguments, ret 0x1C; aligned frame.
void CFeSpriteDef::SetupTextBox(float height, const CVec2 *pos, const CVec2 *pivot, const CFeFade *fade,
                                const unsigned short *text, const void *params, int a, int b)
{
    g_fl = height;
    XmmBusy6();
    g_fl2 = height;
    CONV_STACK(pos);
    CONV_STACK(pivot);
    CONV_STACK(fade);
    CONV_STACK(text);
    CONV_STACK(params);
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    char *p = (char *)this;
    // esc415: the game's SetupTextBox writes XMM0-5 only (xmmclobber; CreateEntry keeps its zero in XMM7
    // across the call): exact register clobbers plus a store through an escaped pointer, no opaque call.
    CLOB_XMM0(); CLOB_XMM1(); CLOB_XMM2(); CLOB_XMM3(); CLOB_XMM4(); CLOB_XMM5(); CLOB_ECX(); CLOB_EDX();
    __asm { xor eax, eax }
    *(int *)g_ptrEsc = p[11];
    g_sk[4] = p[8];
    g_sk[5] = p[10];
    g_sk[6] = p[9];
    g_ptrEsc = (void *)pos;
    g_ptrEsc = (void *)pivot;
    g_ptrEsc = (void *)fade;
    g_ptrEsc = (void *)text;
    g_ptrEsc = (void *)params;
    g_sk[0] = a + b;
}

void C_vt_003AB4B8::Release() {}
C_vt_003AB4B8 g_w4B8;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int arg)
{
    w->Slot0(arg);
    g_w4B8.Reset();                     // 0x77BA9: push 0x555D50
    g_w4B8.Init();                      // 0x60DAE: lea eax,[edi+0x5E20]; tail jmp
}
