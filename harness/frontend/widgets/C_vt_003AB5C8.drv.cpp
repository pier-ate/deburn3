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
int           g_feNextLayer;
CFeWidget    *g_feWidgets;
void *volatile harness_escape_feHeapLayers = &g_feTexDict.m_layers;
CFeTexDict g_feTexDict;
// 0x1C68C0 FeFree out of line (mem=EAX, layer=ECX, this on the stack, ret 4).
void CFeTexDict::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    FreeInline(mem, layer);
}

static void (*volatile g_clob)();
static volatile int g_sk[16];
static volatile float g_skf, g_skf2;
#include "common/xmmparam.h"
#include "frontend/screenmgr.h"
#include "frontend/feicons.h"
#include "frontend/febar.h"
#include "hud/awardswidget.h"

CVec4 g_feWhite, g_feTextColour, g_feTextColour2;
CTextBank *g_textBank;
struct CTexture *g_feSettingsTexture;
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_sk[7] = (int)spr; }

// 0x1C6850: the real body; this=ECX, layer=EAX, parent on the stack (ret 4).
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
    g_sk[1] = *(const int *)&pivot->y;
    g_clob();
    this->pos = *pos;
    this->colour = *colour;
    this->colour.w = colour2->w + height + scale + maxWidth + flags;
}

// 0xD3060 is the real body in the source now (p472_fe). Its callees:
float g_fe_571174, g_fe_571164;                 // 0x571174, 0x571164
CVec4 g_feBarCentreA, g_feBarOuterA, g_feBarCentreB, g_feBarOuterB;     // 0x407D30, 0x407D40, 0x4A33F0, 0x407D50
CFont *g_font;                                  // 0x4D6180
HudDrawFn g_hudFontTextDraw;                    // 0x3A7B88
CFeFade g_feFade;                               // 0x557880
CVec4 g_feColourSelected;                       // 0x557890
// 0x1C1B20 CFeSpriteDef::SetupFontText: this=ESI, font=EAX, height=XMM2, five stack arguments, ret 0x14.
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour,
                                 const unsigned short *text, PFN_FeSpriteDraw draw, float height)
{
    CONV_STACK(anchor); CONV_STACK(pivot); CONV_STACK(colour); CONV_STACK(text); CONV_STACK(draw);
    g_sk[3] = (int)font;
    g_sk[4] = (int)anchor + (int)pivot + (int)colour + (int)text + (int)draw;
    g_skf = height;
    XmmBusy2();
    g_skf2 = height;
    g_clob();
    size.x = g_skf;
    size.y = g_skf2;
}
// 0xB52A0 CFeBarSprite::Setup: this=ESI, centre=EDI, five stack arguments, ret 0x14.
void CFeBarSprite::Setup(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *centre,
                         float fadeFrac, const CVec4 *outer)
{
    CONV_STACK(anchor); CONV_STACK(pivot); CONV_STACK(size); CONV_STACK(fadeFrac); CONV_STACK(outer);
    g_sk[5] = (int)centre;
    g_sk[6] = (int)anchor + (int)pivot + (int)size + (int)outer;
    g_clob();
    this->size = *size;
    this->colour.w = fadeFrac;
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
void *volatile harness_escape_tables[] = { g_settingsCol0, g_settingsCol12, &g_feTextHeap, &g_feTexDict.m_textureId,
                                           &g_feSettingsTexture, &g_textBank };     // inside g_carSlots (0x464018)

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
