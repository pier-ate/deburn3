// Harness driver for src/frontend/widgets/C_vt_003AB4F0.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_ALLOC
#include "widget_standins.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)

CB3BackgroundComponent g_widget;
#include "app/feloader.h"
#include "frontend/femisc.h"
#include "frontend/fesprite.h"
CB3FrontEnd g_frontEnd;
int g_fe_4D4244;
bool g_feFlag_55927D;
CFeCamera g_feCamera;
extern float g_fe_56FE18;  extern float g_fe_56FDCC;  extern float g_fe_56FDC4;  extern float g_fe_56FDA8;  extern float g_fe_56FD64;  extern float g_fe_56FD54;  extern float g_fe_56FD20;  extern float g_fe_56FD0C;
extern CVec2 g_fe_56FD70;  extern CVec2 g_fe_56FD68;
int g_fe_56FD98[4], g_fe_56FDB0[4], g_fe_56FD30[4], g_fe_56FE08[4];
// g_fe_56FD64 is NOT escaped: with FadeTo reading it between the first icon's two uv pair copies,
// the free load lands between the uv[2] load and store as in the game (MATCH). Escaped, it stayed
// pinned one slot early (212).
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56FDCC
// esc329: re-escaped g_feFlag_55927D (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc312: re-escaped g_fe_4D4244 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escape4F0b[] = { &g_frontEnd, &g_fe_56FD68, &g_fe_56FD70, g_fe_56FD98, g_fe_56FDB0, g_fe_56FD30, g_fe_56FE08, &g_fe_4D4244, &g_feFlag_55927D };
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { ASM_OPAQUE(); g_feSink[8] = (int)spr; }
void DrawFeQuadIcon90(CFeQuad *quad, void *ctx) { ASM_OPAQUE(); g_feSink[9] = (int)quad; }
// esc406: 0xBA1C0 stores DrawFeQuadIcon92 (0xF96A0); a distinct body so ICF keeps it apart from 0x90
void DrawFeQuadIcon92(CFeQuad *quad, void *ctx) { ASM_OPAQUE(); g_feSink[9] = (int)quad + 1; }
// 0x14FB0 LoadMovie (this on the stack, ret 4) and 0x151D0 StreamReady (this=ESI).
bool CB3FrontEnd::LoadMovie() { CONV_STACK_THIS(); g_feSink[14] = (int)this; g_feClob(); return g_feSink[10] != 0; }
bool CB3FrontEnd::StreamReady() { g_feSink[11] = (int)this; g_feClob(); g_feSink[13] = (int)this; return g_feSink[12] != 0; }
// 0x1C57C0 Setup: this=ESI, out=EAX, size=ECX, pivot=EDI, anchor/colour on the stack (ret 8).
// The real body (render2d_006, MATCH): a sink body gave regs[eax ecx] + 3 stack args (esc209 standinaudit).
void __stdcall FeCameraSetup(CFeSpriteDef *out, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot,
                             const CVec2 *size, const CFeCamera *camera)
{
    CONV_STACK(anchor);
    CONV_STACK(colour);
    const SFeViewport *vp = camera->m_fixed ? 0 : &camera->m_views[camera->m_cur];
    out->invSize = CVec2((float)vp->width, (float)vp->height) / CVec2((float)vp->width, (float)vp->height);
    *(const CFeCamera **)&out->m_30 = camera;
    *((unsigned char *)out + 0x34) = 0;
    out->pos = *anchor - *size * *pivot;
    out->size = *size;
    out->colour = *colour;
    out->draw = DrawFeCameraSprite;
}
extern float g_fe_56FDFC;  extern float g_fe_56FDEC;  extern float g_fe_56FDD8;  extern float g_fe_56FD78;  extern float g_fe_56FD1C;
CTexture *g_feArrowTexture[32];
CVec4 g_fe557970;
CVec4 g_fe_406670, g_fe_406680;
float g_fe_56FD58;  extern float g_fe_56FDE8;  extern float g_fe_56FDE4;  extern float g_fe_56FD48;
char g_feCameraTarget[16];
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56FDEC, g_fe_56FD78, g_fe_56FD1C, g_fe_56FDFC, g_fe_56FDD8, g_fe_56FDE8
void *volatile g_escape4F0[] = { &g_fe464660, &g_fe557970, &g_feTexDict.m_textureId, &g_fe_406680, &g_fe_56FD48, &g_fe_56FDE4, &g_feTexture464658, &g_feCameraTarget };

// 0x1C1930 Draw2DSprite and 0x1C19A0 CFeSprite::SetImage (the real body).
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_feSink[7] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"

// The game's callers hold 8-aligned locals (realign16 frames).
static __declspec(noinline) void AlignedCaller()
{
    FE_ALIGNED_FRAME();
    g_widget.Update();
    g_widget.Start(g_feSink[6]);
}
// Func_BA1C0's game callers pass t on the stack (-1.0f from the car-show screens).
static __declspec(noinline) void BA1C0Caller()
{
    FE_ALIGNED_FRAME();
    g_widget.Func_BA1C0((float)g_feSink[5]);
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    AlignedCaller();
    BA1C0Caller();
    CFeWidget *volatile vw = &g_widget;  // slot 0 is only called through the vtable
    vw->Slot0(g_feSink[6]);
    g_widget.FadeTo((float)g_feSink[7]);
    g_widget.Open(g_feSink[6]);          // 0xB9620 (p563)
    g_widgetMgr.m_w0000.Close();         // e.g. 0x787C0: this in EAX
}
