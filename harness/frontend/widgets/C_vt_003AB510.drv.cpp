// Harness driver for src/frontend/widgets/C_vt_003AB510.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
// esc250: Func_EE710's context from decompdecomp (the real AddChild, SetupFontText and SetImage bodies, its data
// escaped).
extern const float g_k39BF24 = 3.1415927f;  // 0x0039BF24 (rdataconst.h)
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FREEROOT
#define FE_ALLOC
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#include "core/inobject.h"
#include "widget_standins.h"
// 0x1C1930 Draw2DSprite and 0x1C19A0 CFeSprite::SetImage (the real body).
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_feSink[7] = (int)spr; }
// 0x1C2080 / 0x1C51A0: only their addresses are taken here (distinct bodies so they don't fold).
void Draw2DTextA(CFeSpriteDef *spr, CFeTextCtx *ctx) { g_feSink[8] = (int)spr; }
void Draw2DTextB(CFeSpriteDef *spr, CFeTextCtx *ctx) { g_feSink[9] = (int)ctx; }
#include "fe_setimage.h"
#include "core/textbank.h"
#include "cg1/fenode.h"

// 0x1C1530 CGt2dFrame::AddChild: the real body (the game inlines it into Func_EE710).
CGt2dFrame *CGt2dFrame::AddChild()
{
    CFeBlock *block = kids.heap->freeList;
    if (block) {
        kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        kids.used = block;
    }
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->parent = this;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}

// Func_EE710's data (the game's other writers make their addresses escape).
CFeFade    g_feFade;                    // 0x00557880
extern float g_fe_571F3C;  extern float g_fe_571F38;  extern float g_fe_571F34;  extern float g_fe_571F2C;  extern float g_fe_571F24;  extern float g_fe_571EC4;
CVec4      g_fe_4088D0;                 // 0x004088D0
#define g_feTitleLogo4645D0 IN_OBJECT(g_carSlots, 0x5b8, CTexture **)  // 0x004645D0
CVec2      g_feTitleLogoUV[2];          // 0x00557760
void *volatile g_escapeEE710[] = { &g_textBank, &g_feFade, &g_fe_571EC4, &g_fe_571F2C,
                                   &g_fe_571F24, &g_fe_571F38, &g_fe_4088D0, &g_feTitleLogo4645D0, g_feTitleLogoUV,
                                   &g_font };

C_vt_003AB510 g_widget;
extern float g_fe_571F40;  extern float g_fe_4088DC;
char g_feCameraTarget[16];              // 0x00557990
int g_feScreenPhase;                    // 0x00557A64
float g_fe_557A60;                      // 0x00557A60
#define g_audioTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200
void *volatile g_escape510[] = { &g_fe_571F40, g_feCameraTarget, &g_feScreenPhase, &g_fe_557A60, &g_audioTime };

// Func_EE710 from its own exported entry: with its real context it needs an 8-aligned frame, and LTCG then
// realigns the calling HarnessEntry instead, which (tracked through the frames) also drops Func_EEF50's own
// `and esp,-8`. Kept apart, HarnessEntry stays unaligned as before.
extern "C" __declspec(dllexport) void HarnessEntryEE710()
{
    g_widget.Func_EE710();              // 0x8D790: this=EBX
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    g_widget.Func_EEF50(g_fe_4088DC);
    w->Slot0(0);
}
