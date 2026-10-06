// Harness driver for src/frontend/widgets/C_vt_003AB5C8.cpp.
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "frontend/feheap.h"
#include "frontend/C_vt_003AB5C8.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "cg1/wstring.h"
CFeHeapLayer *g_feHeapLayers;
int           g_feNextLayer;
CFeWidget    *g_feWidgets;
void *volatile harness_escape_feHeapLayers = &g_feHeapLayers;
CFeTexDict g_feTexDict;
// 0x1C68C0 FeFree out of line (mem=EAX, layer=ECX, this on the stack, ret 4).
void CFeTexDict::Free(void *mem, int layer)
{
    CONV_STACK_THIS();
    FreeInline(mem, layer);
}

static void (*volatile g_clob)();
static volatile int g_sk[16];

CVec4 g_feWhite, g_feTextColour, g_feTextColour2;
CTextBank *g_textBank;
struct CTexture *g_feSettingsTexture;
int g_feTextureId;
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_sk[7] = (int)spr; }

// 0x1C6850: the real body; this=ECX, layer=EAX, parent on the stack (ret 4).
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

#include "frontend/widgets/fe_setimage.h"
void CFeSprite::SetText(const CVec2 *pos, const CVec4 *colour, const CVec4 *colour2, float height,
                        float scale, unsigned char flags, float maxWidth, const CVec2 *pivot,
                        const unsigned short *text)
{
    CONV_STACK_THIS();
    CONV_STACK(pos);
    CONV_STACK(colour);
    CONV_STACK(colour2);
    CONV_STACK(height);
    CONV_STACK(scale);
    CONV_STACK(flags);
    CONV_STACK(maxWidth);
    g_sk[0] = (int)text;
    g_sk[1] = (int)pivot;
    g_clob();
    this->pos = *pos;
    this->colour = *colour;
    this->colour.w = colour2->w + height + scale + maxWidth + flags;
}

// 0xD3060 stand-in: this on the stack (ret 4).
void C_vt_003AB5C8::Layout()
{
    CONV_STACK_THIS();
    ALIGN_NEED();                       // 0xD3060 has an 8-aligned frame: SetValue pads for it (push ecx)
    g_sk[2] = m_current;
    g_clob();
}

void C_vt_003AB5C8::Slot0(int arg) {}

// Settings tables and meter positions (zero in the image, filled at run time).
struct CSettingCell { int a, b, c, d, e; };
CSettingCell g_settingsCol0[3];
CSettingCell g_settingsCol12[3][2];
float g_meterPosY[3];
float g_meterPosX[3];
unsigned short *g_feTextHeap;
unsigned short g_minusSign = '-';
void *volatile harness_escape_tables[] = { g_settingsCol0, g_settingsCol12, &g_feTextHeap, &g_feTextureId };

// 0x1B2EF0 IntToWStr stand-in: dst=EAX, value=ECX, minDigits/separator on the stack, cdecl; a leaf.
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    UTF16 digits[16];
    int length = 0;
    do {
        unsigned rest = value / 10;
        digits[length++] = (UTF16)(value - rest * 10 + '0');
        value = rest;
    } while (value != 0 && length < 12);
    for (int i = length; i < minDigits; i++)
        *dst++ = '0';
    while (length > 0)
        *dst++ = digits[--length] + separator;
    *dst = 0;
    return dst;
}
C_vt_003AB5C8 g_w5C8;

// The only caller of SetValue (0x804D0) realigns (`and esp,-8`), so SetValue has an aligned entry (R7b).
static int g_setValueArg;
static __declspec(noinline) void CallSetValueAligned()
{
    ALIGN_PROVIDER();
    g_w5C8.SetValue(g_setValueArg);     // 0x805E8: push 1; mov eax,0x556478
}

// 0xD3079: Layout (aligned, ebp frame) calls LayoutMeters.
static __declspec(noinline) void CallLayoutMeters()
{
    g_w5C8.LayoutMeters();
}

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int v)
{
    g_w5C8.Open(v);                     // 0x803FB: v=EAX, this pushed
    g_w5C8.BuildPanel();                // 0xD3840 (this=ESI)
    w->Release();
    g_setValueArg = v;
    CallSetValueAligned();
    CallLayoutMeters();
}
