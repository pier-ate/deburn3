// Stand-ins for 0xC8F10 (FeTitleSetStyle): globals, the icon textures, the event-text lookup and the
// text sprite set-up (non-LTCG-free, leaf shapes).
#include "core/inobject.h"
#include "frontend/scrollbar.h"
#include <wchar.h>
struct CTextSprite;
#include "core/textbank.h"
#include "core/vec2.h"
#include "common/conv.h"

static void (*volatile g_c8f10Clob)();
static volatile int g_c8f10Sink[8];
extern const float krBarTitleOutY; extern const float krBarTitleSlidePixels;
extern signed char g_feTitleIconIdx[];
#define g_textBank2 IN_OBJECT(g_game, 0x2e190, CTextBank **)  // 0x004D5330
CFeUVRect g_iconRects[2];
float g_fe_570808; float g_fe_5707CC; float g_fe_5707A4; float g_fe_57070C; 
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_5707A8, g_fe_5707BC, krBarTitleOutY, g_fe_5707F0, g_fe_570748, g_fe_57070C, g_fe_5707CC, g_fe_5707FC, g_fe_570808, g_fe_570798, krBarTitleSlidePixels, g_fe_5707A4
// esc312: re-escaped g_frontEndShared.m_progress (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_c8f10Esc[] = { &g_textBank2, g_feSharedIconTextures, g_iconRects,
                                // esc336: 0xC9460's globals escaped again (63; 76 without them). Not g_fe_570798:
                                // escaping it costs 0xC8F10 17 -> 25.
                                &g_frontEndShared.m_phase, &g_frontEndShared.m_progress, &g_fe_57070C, &g_fe_570808, &g_fe_5707CC, &g_fe_5707A4, (void *)&krBarTitleSlidePixels, (void *)&krBarTitleOutY };
// c1x: SetupTextSprite 0xF8590 is the real flarevertices.cpp body (heading.textsprite.cpp).
// 0x1C1930 Draw2DSprite and 0x1C19A0 CFeSprite::SetImage (the real body).
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_c8f10Sink[4] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"
