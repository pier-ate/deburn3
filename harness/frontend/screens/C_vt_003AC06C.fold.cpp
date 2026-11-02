// esc333: 0x871D0 Slot0's callees and globals were left undefined under /FORCE:UNRESOLVED (p559), so 15 callees
// and 7 globals shared one address (tools/foldaudit.py FOLD/CALL/unres + FOLD/DATA/unres). Definitions:
// - the music-player methods: harness/frontend/flow/flow_013.music.cpp (game-shaped, also defines g_musicPlayer,
//   g_musicFlag_40FBAE, g_sfxScaleC/D);
// - the other callees call out in the game, so opaque bodies with the game's `this` placement where it is a
//   stack one (LoadMovie 0x14FB0, Open 0xB9620);
// - the globals as plain definitions.
#include "core/conv.h"
#include "common/conv.h"
#include "frontend/fescreen.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/feicons.h"
#include "frontend/fecommon.h"
#include "app/feloader.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "frontend/flow/flow_013.music.cpp"

static void (*volatile g_c6Op)();
static volatile int g_c6Sink[16];

bool        g_fe_4D4239;
char        g_feCameraTarget[16];
float       g_fe_557A60;
signed char g_fe_4AED44;
CFeCamera   g_feCamera;
void DrawFeCameraSprite(CFeSpriteDef *spr, void *ctx) { g_c6Sink[0] = (int)spr + (int)ctx; }

// 0x14FB0: this on the stack, ret 4.
bool CB3FrontEnd::LoadMovie() { CONV_STACK_THIS(); g_c6Sink[1] = (int)this; g_c6Op(); return g_c6Sink[2] != 0; }
// 0x151D0: this=ESI, calls out.
bool CB3FrontEnd::StreamReady() { g_c6Sink[3] = (int)this; g_c6Op(); return g_c6Sink[4] != 0; }
// 0x17790 / 0x179D0: this kept in ESI, call out (GetPads).
bool CInput::MenuAccept(char player) { g_c6Sink[5] = player; g_c6Op(); return pads[1].index != 0; }
bool CInput::ButtonAPressed(bool edge, char player) { g_c6Sink[6] = player; g_c6Op(); return edge && pads[1].index != player; }
// 0xB9620 Open: this on the stack, ret 8 (mode + this).
bool CB3BackgroundComponent::Open(int mode) { CONV_STACK_THIS(); g_c6Sink[7] = (int)this + mode; g_c6Op(); return g_c6Sink[8] != 0; }
// 0xBA990 Close (this=EAX), 0xB9D10 FadeTo (this=ESI, target on the stack): call out.
void CB3BackgroundComponent::Close() { g_c6Sink[9] = (int)this; g_c6Op(); m_active = false; }
void CB3BackgroundComponent::FadeTo(float target) { g_c6Sink[10] = (int)this; g_c6Op(); m_fade = target; }
// 0xCB9D0 (this=ECX, virtual).
void C_vt_003AB5C0::Release() { g_c6Sink[11] = (int)this; g_c6Op(); }
// 0x141440 (this=EAX).
void CSfxPlayer::Func_141440() { g_c6Sink[12] = (int)this; g_c6Op(); }
// 0x20CD0, the shared empty function.
void C_vt_003AC06C::Slot1() {}
