// Callee stand-ins of CB3GlobeComponent::Func_C5B20 (0xC5B20): the real CgsID conversions (0x1AECC0, 0x1AEAA0),
// the real Utf8ToUnicodeChecked (0x1B2CE0), the real SetupFontText (0x1C1B20) and the globals it reads.
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fe3d.h"
#include "game/savegame.h"
#include "game/raceobj.h"
#include "common/conv.h"
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#include "widget_standins.h"
#include "../../assets/assets_006.cgsid.cpp"
#define Utf8ToUnicode Utf8ToUnicode_Unused
#include "../../../src/cg1/string/unicode.cpp"
#include "frontend/screenmgr.h"
#include "frontend/fesprite.h"
#include "frontend/C_vt_003AB5D8.h"

CB3Game       g_game;
SProfileRecord *g_profile;
char           g_feCameraTarget[16];
CFeFade        g_feFade;
struct CTexture *g_feTexture4645C8;
struct CTexture *g_feTexture464504;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_profile
void *volatile g_escapeC5B20[] = { g_feCameraTarget, &g_feFade, &g_feTexture4645C8,
                                   &g_feTexture464504 };

void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { g_feSink[3] = (int)spr; }
void FeDrawListBar(CFeSpriteDef *spr, void *ctx) { g_feSink[4] = (int)spr; }
