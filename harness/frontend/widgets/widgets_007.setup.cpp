// Stand-ins for src/frontend/widgets/widgets_007.cpp's Setup (0xE9DA0).
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/loadscreen.h"
#include "cg1/fenode.h"
#include "common/conv.h"
#include "common/xmmparam.h"

static void (*volatile g_suClob)();
static volatile int g_suSink[16];
static volatile float g_suFSink[4];
static void *volatile g_suEsc[8];

unsigned short *g_feTextHeap;
bool  g_fe_4A1D44;
float g_fe_571AFC;
CFrontEndRequest g_frontEndRequest;
extern const int g_fe_39FB50[4] = { 0x6da, 0x6db, 0x6dc, 0x6dd };
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_571AFC, g_fe_4A1D44
// esc312: re-escaped g_feTextHeap (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_suEscape[] = { &g_frontEndRequest, &g_feTextHeap };

// 0x1C1530 CGt2dFrame::AddChild: this=EDX, returns the child in EAX (0 children: calls out).
CGt2dFrame *CGt2dFrame::AddChild()
{
    g_suSink[1] = (int)this;
    g_suClob();
    return (CGt2dFrame *)g_suSink[2];
}
// 0x627B0 FindGoalSlot: req and cur on the stack, plain=AL, key=EDI (callee-pop, ret 8).
int __stdcall FindGoalSlot(CFrontEndRequest *req, int cur, bool plain, int key)
{
    // The real body (src/frontend/loadscreen.cpp): a leaf that touches no XMM register, so callers keep
    // constants in XMM across it (0xEA220).
    CONV_STACK(req);
    CONV_STACK(cur);
    if (plain) {
        for (int i = cur + 1; i < 20; i++)
            if (g_goalCarTable[i] == key || key == 4)
                return i;
    } else {
        int n = *(signed char *)((char *)req + 0x35C);
        int i = 0;
        if (i < n) {
            const int *p = (const int *)((char *)req + 0xE4);
            do {
                int v = *p;
                if (v != -1 && v > cur && (g_goalCarTable[v] == key || key == 4))
                    return ((const int *)((char *)req + 0xE4))[i];
                i++; p++;
            } while (i < n);
        }
    }
    return -1;
}
extern const int g_goalCarTable[20] = { 0 };
// 0x1C1B20 CFeSpriteDef::SetupFontText: this=ESI, font=EAX, height=XMM2, five stack arguments, ret 0x14.
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour,
                                 const unsigned short *text, PFN_FeSpriteDraw draw, float height)
{
    // esc127: this stand-in takes height on the stack (ret 0x18; the game: XMM2, ret 0x14) and is still the
    // best for this TU: the AB588 real-body form (convention SAME) scored 5471 -> 5563 (0xE9DA0 598 -> 705),
    // an XmmBusy2 form (XMM2) 5479.
    g_suFSink[0] = height;
    CONV_STACK(anchor);
    CONV_STACK(pivot);
    CONV_STACK(colour);
    CONV_STACK(text);
    CONV_STACK(draw);
    g_suEsc[1] = font;
    g_suEsc[2] = (void *)anchor;
    g_suEsc[3] = (void *)pivot;
    g_suEsc[4] = (void *)colour;
    g_suEsc[5] = (void *)text;
    g_suEsc[6] = (void *)draw;
    g_suClob();
    size = CVec2(height, height);
    g_suSink[6] = (int)this;
}
PFN_FeSpriteDraw const g_2dTextDraw[2] = { 0, 0 };
