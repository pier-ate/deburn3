// Harness driver for src/frontend/widgets/C_vt_003AB598.cpp.
#include "frontend/C_vt_003AB598.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)
#define FE_W3B_SET
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#define FE_WIDGETMGR
static volatile int g_slideSink;
#include "frontend/widgets/widget_standins.h"
#include "game/raceobj.h"
#include "frontend/fesprite.h"
#include "frontend/C_vt_003AB5D8.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "core/textbank.h"

CB3Game g_game;
char g_feCameraTarget[16];              // 0x00557990
int g_feScreenPhase;                    // 0x00557A64
float g_fe_557A60;                      // 0x00557A60
void *volatile g_escapeCam[] = { g_feCameraTarget, &g_feScreenPhase, &g_fe_557A60 };
void *volatile g_escapeRace = &g_game;          // the game takes its address
extern "C" char g_specialStorage[0x1C0];
char g_specialStorage[0x1C0];
#pragma comment(linker, "/alternatename:?g_special@@3VCLink@@A=_g_specialStorage")

#include "common/xmmparam.h"
#include "common/align.h"
// 0x1C1930 Draw2DSprite (callback address) and 0x1C19A0 SetImage (the real body).
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_slideSink = (int)spr; }
#include "frontend/widgets/fe_setimage.h"
// 0x1C51A0 Draw2DTextB (callback address)
void Draw2DTextB(CFeSpriteDef *spr, CFeTextCtx *ctx) { ASM_OPAQUE(); g_slideSink = (int)ctx; }
CVec4 g_feListColour;
extern float g_fe_571474;  extern float g_fe_571464;  extern float g_fe_571450;  extern float g_fe_571408;
CTexture *g_feArrowTexture[32];
CSnapSession *g_session;
CTextBank *g_textBank;
// esc303: g_fe_571474/571450/571408/571464 are not escaped: the game only loads/stores them directly
// (0xD5xxx and their .CRT$XCU initialisers), never takes their addresses.
void *volatile g_escape598[] = { &g_feTexDict.m_textureId, &g_feListColour,
                                 &g_feTexture46467C, &g_session, &g_game.crashSetup2P, &g_textBank, &g_font };
C_vt_003AB598 g_w598;

// The original caller (0x89DC0, realign16 frame) calls Func_D5DD0 with this=EBX.
__declspec(noinline) void SetupCaller()
{
    ALIGN_PROVIDER();
    g_widgetMgr.m_w5B3C.Func_D5DD0();
}

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Slot0(0);
    w->Release();
    SetupCaller();
}
