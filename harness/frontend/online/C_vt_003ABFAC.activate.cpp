// Stand-ins for src/frontend/online/C_vt_003ABFAC.cpp's Activate (p513_fe; 0x90FC0): the text box and panel
// callees (as in C_vt_003ABE04.activate.cpp), the roster list widget's callees (as in
// C_vt_003ABF94.roster.cpp), CFeFade::Reset, Func_CD7F0 and the globals Activate touches.
#include "frontend/online/screens_C_vt_003ABFAC.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/C_vt_003AB5A8.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "frontend/screenmgr.h"
#include "net/fesprites.h"
#include "frontend/feheap.h"
#include "frontend/textpanel.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "common/align.h"

static void (*volatile g_actLib)(int);
static volatile int g_actSink[16];
static volatile float g_actF, g_actF2;
static void *volatile g_actEsc[4];

// 0x63670 CFeFade::Reset: this=EAX, calls out.
void CFeFade::Reset() { char *d = (char *)this; d[0] = 0; d[1] = 0; g_actLib(0); }

// 0x1C6850 CFeTexDict::Alloc: the real body, a leaf that clobbers EDX/ECX but no XMM register.
// (inline: the game expands it at every site of Activate)
inline CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
{
    CFeHeap *heap = m_layers[layer].blocks.heap;
    CFeBlockList *list = &m_layers[layer].blocks;
    CFeBlock *block = heap->freeList;
    if (block) {
        heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        if (list->used) {
            block->next = list->used;
            list->used->prev = block;
        } else {
            block->next = 0;
        }
        list->used = block;
    }
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->m_38 = parent;
    return spr;
}

typedef CFeSpriteDef *(CFeTexDict::*PFN_ActAlloc)(int, int);
PIN_METHOD(CFeTexDict, Alloc, PFN_ActAlloc);

// 0x1C2790 CFeSpriteDef::SetupTextBox: this=ESI, height=XMM6, seven stack arguments, ret 0x1C; aligned frame.
void CFeSpriteDef::SetupTextBox(float height, const CVec2 *pos, const CVec2 *pivot, const CFeFade *fade,
                                const unsigned short *text, const void *params, int a, int b)
{
    g_actF = height;
    XmmBusy6();
    g_actF2 = height;
    CONV_STACK(pos);
    CONV_STACK(pivot);
    CONV_STACK(fade);
    CONV_STACK(text);
    CONV_STACK(params);
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    g_actEsc[3] = (void *)pos;
    g_actEsc[2] = (void *)pivot;
    char *p = (char *)this;
    g_actSink[10] = p[8];
    g_actLib(8);
    g_actSink[14] = p[10];
    g_actSink[11] = p[9];
    g_actEsc[0] = (void *)fade;
    g_actEsc[1] = (void *)text;
    g_actEsc[2] = (void *)params;
    g_actSink[12] = a;
    g_actSink[13] = b;
}

CFont *g_font;
CFeTextBoxParams g_feTextBoxParams;
unsigned short *g_feTextHeap;
// esc312: re-escaped g_feTextHeap (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_actEscape[] = { &g_widgetMgr.m_w4A30.m_layer, &g_widgetMgr.m_w4A30.m_active, &g_widgetMgr.m_w4A30.Raw<void *>(0x30), &g_widgetMgr.m_w4A30.Raw<void *>(0x34),
                                 &g_font, &g_feTextBoxParams, &g_feTextHeap };
#include "textpanel_stubs.h"
CVec4 g_feWhite;
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_actSink[12] = (int)spr; }
#include "../../../src/net/net_004.cpp"
CFeTexDict g_feTexDict;
CVec2 g_fe_4A2ED0;
void *volatile g_actEscape2[] = { &g_feTexDict };

// 0xE3140 (this=EAX, row on the stack, ret 4).
void CB3ScrollVSelectComponent::Func_E3140(int row)
{
    CONV_STACK(row);
    g_actSink[6] = (int)this;
    g_actLib(0);
    g_actSink[7] = row;
}
// 0x1C1A60 Draw2DImage: the draw callback stored in the arrow sprites.
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { g_actEsc[0] = spr; g_actEsc[1] = ctx; g_actLib(0); }
void *volatile g_actPinDraw = (void *)&Draw2DImage;

// 0xFB810 CFeSpriteSetup::SetupBar: the real body gives the real convention.
float g_barHeight;
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { g_actEsc[2] = spr; }
#define B3_NET005_DRAWFEBAR_STANDIN 1
#include "../../../src/net/net_005.cpp"

CTexture *g_feArrowTexture;             // 0x00464654
CVec4 g_feColourHighlight;              // 0x005578A0
float g_fe_56E3E8;
float g_fe_571968;
float g_fe_571920;
float g_fe_5718A4;
float g_fe_5718AC;
float g_fe_57190C;
float g_fe_571950;
float g_fe_5718C8;
CFeUVRect g_feIconUVs[32];              // 0x005576B0

// 0xCD7F0: this=ECX (kept), calls out.
struct CActPinned { __declspec(noinline) void Touch() { g_actSink[13] = (int)this; g_actLib(0); } };
typedef void (CActPinned::*PFN_ActTouch)();
PIN_METHOD(CActPinned, Touch, PFN_ActTouch);
bool CB3OnScreenKeyboardComponent::Func_CD7F0() { ALIGN_NEED(); ((CActPinned *)this)->Touch(); g_actSink[14] = 1; return true; }
