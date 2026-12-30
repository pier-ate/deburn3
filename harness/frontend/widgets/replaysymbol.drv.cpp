// Harness driver for src/frontend/widgets/replaysymbol.cpp.
#include "frontend/replaysymbol.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)
#include "render/graphicsmgr.h"
#define FE_W3B_SET
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#define FE_WIDGETMGR
static volatile int g_slideSink;
#include "frontend/widgets/widget_standins.h"
#include "game/b3game.h"
#include "frontend/fesprite.h"
#include "frontend/scrollbar.h"
#include "vehicle/snapshotbuffer.h"
#include "game/eventrequest.h"
#include "core/textbank.h"

CB3Game g_game;
void *volatile g_escapeCam[] = { &g_frontEndShared.m_white, &g_frontEndShared.m_phase, &g_frontEndShared.m_progress };
void *volatile g_escapeRace = &g_game;          // the game takes its address
extern "C" char g_specialStorage[0x1C0];
char g_specialStorage[0x1C0];
#pragma comment(linker, "/alternatename:?g_splitScreenStage@@3VCStageBase@@A=_g_specialStorage")

#include "common/xmmparam.h"
#include "common/align.h"
// 0x1C1930 Draw2DSprite (callback address) and 0x1C19A0 SetImage (the real body).
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_slideSink = (int)spr; }
#include "frontend/widgets/fe_setimage.h"
// 0x1C51A0 Draw2DTextB (callback address)
void Draw2DTextB(CFeSpriteDef *spr, CFeTextCtx *ctx) { ASM_OPAQUE(); g_slideSink = (int)ctx; }

// esc303: g_fe_571474/571450/571408/571464 are not escaped: the game only loads/stores them directly
// (0xD5xxx and their .CRT$XCU initialisers), never takes their addresses.
void *volatile g_escape598[] = { &g_frontEndShared.m_spritePool.m_rootNode, &g_frontEndShared.m_black,
                                 &g_circleTexture, &g_session, &g_game.splitScreenStage, &g_textBank, &g_graphicsManager.m_font };
CB3ReplaySymbolComponent g_w598;

// The original caller (0x89DC0, realign16 frame) calls Prepare with this=EBX.
__declspec(noinline) void SetupCaller()
{
    ALIGN_PROVIDER();
    g_widgetMgr.m_replaySymbol.Prepare();
}

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->UpdateFrame(0);
    w->Release();
    SetupCaller();
}
