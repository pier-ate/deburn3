// Stand-ins for 0xC8F10 (FeTitleSetStyle): globals, the icon textures, the event-text lookup and the
// text sprite set-up (non-LTCG-free, leaf shapes).
#include "core/inobject.h"
#include "frontend/C_vt_003AB5D8.h"
#include <wchar.h>
struct CTextSprite;
#include "core/textbank.h"
#include "core/vec2.h"
#include "common/conv.h"

static void (*volatile g_c8f10Clob)();
static volatile int g_c8f10Sink[8];
extern float g_fe_5707FC;  extern float g_fe_5707EC;  extern float g_fe_5707BC;  extern float g_fe_5707B0;  extern float g_fe_5707A8;  extern float g_fe_570798;  extern float g_fe_570748;
extern signed char g_feTitleIconIdx[];
#define g_textBank2 IN_OBJECT(g_game, 0x2e190, CTextBank **)  // 0x004D5330
CFeUVRect g_feIconUVs[2];
int g_feScreenPhase;
float g_fe_557A60;  extern float g_fe_570808;  extern float g_fe_5707F0;  extern float g_fe_5707CC;  extern float g_fe_5707A4;  extern float g_fe_57070C;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_5707A8, g_fe_5707BC, g_fe_5707EC, g_fe_5707F0, g_fe_570748, g_fe_57070C, g_fe_5707CC, g_fe_5707FC, g_fe_570808, g_fe_570798, g_fe_5707B0, g_fe_5707A4
// esc312: re-escaped g_fe_557A60 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_c8f10Esc[] = { &g_textBank2, g_feArrowTexture, g_feIconUVs,
                                // esc336: 0xC9460's globals escaped again (63; 76 without them). Not g_fe_570798:
                                // escaping it costs 0xC8F10 17 -> 25.
                                &g_feScreenPhase, &g_fe_557A60, &g_fe_57070C, &g_fe_570808, &g_fe_5707CC, &g_fe_5707A4, &g_fe_5707B0, &g_fe_5707EC };
// c1x: SetupTextSprite 0xF8590 is the real render_005.cpp body (C_vt_003AB490.textsprite.cpp).
// 0x1C1930 Draw2DSprite and 0x1C19A0 CFeSprite::SetImage (the real body).
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_c8f10Sink[4] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"
