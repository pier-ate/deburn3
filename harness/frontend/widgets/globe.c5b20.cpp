// Callee stand-ins of CB3GlobeComponent::Prepare (0xC5B20): the real CgsID conversions (0x1AECC0, 0x1AEAA0),
// the real Utf8ToUnicodeChecked (0x1B2CE0), the real SetupFontText (0x1C1B20) and the globals it reads.
#include "core/inobject.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fe3d.h"
#include "game/savegame.h"
#include "game/b3game.h"
#include "common/conv.h"
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#define FE_FONTTEXT_TEXTSTACK   // esc352: text on the stack as in the game (ours had EBX, ret 0x10): 0xC5B20 1224 -> 1129
#include "widget_standins.h"
#include "../../assets/vehiclelist.cgsid.cpp"
#define Utf8ToUnicode Utf8ToUnicode_Unused
#include "../../../src/cg1/string/unicode.cpp"
#include "common/utf8tables.h"
#include "frontend/screenmgr.h"
#include "frontend/fesprite.h"
#include "frontend/scrollbar.h"

CB3Game       g_game;
SProfileRecord *g_profile;
class CGtTexture;
#define g_completionIconsTexture IN_OBJECT(g_carSlots, 0x5b0, class CGtTexture **)  // 0x004645C8
class CGtTexture;
#define g_goldTickTexture IN_OBJECT(g_carSlots, 0x4ec, class CGtTexture **)  // 0x00464504
// esc312: re-escaped g_profile (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escapeC5B20[] = { &g_frontEndShared.m_white, &g_frontEndShared, &g_completionIconsTexture,
                                   &g_goldTickTexture, &g_profile };

void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { g_feSink[3] = (int)spr; }
void FeDrawListBar(CFeSpriteDef *spr, void *ctx) { g_feSink[4] = (int)spr; }
