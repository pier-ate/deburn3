// Harness driver for src/frontend/widgets/C_vt_003AB518.cpp.
#define FE_W3B_SET
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#define FE_WIDGETMGR
#include "core/textbank.h"
#include "frontend/C_vt_003AB5D8.h"
#include "widget_standins.h"
#include "cg1/fenode.h"
#include "common/align.h"

float g_fe_570418;
float g_fe_570410, g_fe_570414;
// 0x406EC0/4 are one CVec2 in the game (0xC3370 copies it whole): keep them adjacent.
float g_fe_406EC0 = 1.0f;                 // initialised: .data keeps the definition order
float g_fe_406EC4 = 1.0f;
struct SC518Entry { unsigned short id, style; };
SC518Entry g_c518Table[64];
float g_c518Heights[16];
unsigned int g_c518Clock;               // 0x4D4234
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_570418
void *volatile g_esc518[] = { &g_c518Clock, &g_feTexDict.m_textureId, g_c518Table, &g_fe_570410,
                              &g_fe_570414, &g_fe_406EC0, &g_fe_406EC4 };

// 0xC36F0 is the real function in src/ now (p480).
// 0xC3E90 (this=EBX, style=EAX, id on the stack, ret 4) is the real body in src (esc76; FeCentreNodes 0xC40C0
// keeps its `and esp,-8` since it stores CVec2 temporaries). Its data and callees (SetImage 0x1C19A0 is the real body):
int g_c518Colours[16];                  // 0x003963B4
CFeFade g_feFade;                       // 0x00557880
CTextBank *g_textBank;
CFeUVRect g_feIconUVs[9];               // 0x005576B0
CTexture *g_fe_46465C;                  // 0x0046465C
char g_feCameraTarget[16];
// esc284: unescaping g_c518Colours + g_fe_406EC0/406EC4 (never written in the game) loses 0xC3370's MATCH (22).
void *volatile g_esc518b[] = { g_c518Colours, &g_feFade, &g_textBank, g_feIconUVs, &g_fe_46465C, g_feCameraTarget };
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_feSink[12] = (int)spr + (int)ctx; }
#include "frontend/widgets/fe_setimage.h"
void CGt2dFrame::FreeChildren() { g_feSink[7] = (int)this; g_feClob(); }    // 0x1C1740: this=ECX
void FeCentreNodes(CGt2dFrame *a, CGt2dFrame *b);

typedef void (CGt2dFrame::*PFN_FreeKids)();
PIN_METHOD(CGt2dFrame, FreeChildren, PFN_FreeKids);

C_vt_003AB518 g_w518;

// The game's FlowStepA/B/C call 0xC3370 aligned with `xor al,al; mov ecx,0x5574b0`.
static __declspec(noinline) void ResetW518()
{
    g_feSink[0] = g_w518.Func_C3370(false);
    AlignNeedLeaf0();
}
// A provider for ResetW518 (NEED: it calls the W 0xC3370), so ResetW518 is AE and aligns its call.
static __declspec(noinline) void ResetW518Provider()
{
    ALIGN_PROVIDER();
    ResetW518();
}

extern "C" __declspec(dllexport) int HarnessEntry(int arg, CGt2dFrame *a, CGt2dFrame *b)
{
    CFeWidget *w = &g_w518;
    ResetW518Provider();
    // 0xC3D00 keeps its stdcall stack parameter in the game (0xC36F0 pushes w) and is entered aligned, so its
    // calls to 0xC3E90 (this=EBX) are aligned: its address is taken from an aligned helper (R7c), not in data.
    ALIGN_TAKE(g_alignTaken = (void *)&Func_C3D00);
    w->Slot0(arg);
    w->Release();
    g_w518.NextSprite();
    FeCentreNodes(a, b);
    return g_w518.IsDone();
}
