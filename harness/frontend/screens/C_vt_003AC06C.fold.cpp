// esc333: 0x871D0 Slot0's callees and globals were left undefined under /FORCE:UNRESOLVED (p559), so 15 callees
// and 7 globals shared one address (tools/foldaudit.py FOLD/CALL/unres + FOLD/DATA/unres). Definitions:
// - the music-player methods: harness/frontend/flow/flow_013.music.cpp (game-shaped, also defines g_musicPlayer,
//   g_musicFlag_40FBAE, g_sfxScaleC/D);
// - the other callees call out in the game, so opaque bodies with the game's `this` placement where it is a
//   stack one (LoadMovie 0x14FB0, Open 0xB9620);
// - the globals as plain definitions.
#include "core/conv.h"
#include "common/conv.h"
#include "common/pin.h"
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
// esc357: this used after the call (was before it: EAX).
bool CB3FrontEnd::StreamReady() { g_c6Op(); g_c6Sink[3] = (int)this; return pad[2] != 0; }
// 0x17790 / 0x179D0: this kept in ESI, call out (GetPads). esc357: player=EAX first (passed on to 0x17BB0),
// this=ESI after the call, caller-pop (C_vt_003ABEFC's esc355 form); ButtonAPressed edge=EBX.
bool CInput::MenuAccept(char player) { g_c6Sink[5] = player; g_c6Op(); g_c6Sink[13] = (int)this; return pads[0].index != 0; }
// esc431 tried gamemodes_007.v02 / C_vt_003ABF14's SAME form (m_b38 store, edge summed after the call): 0x871D0
// 137 -> 137, reverted.
bool CInput::ButtonAPressed(bool edge, char player) { g_c6Sink[6] = player; g_c6Op(); g_c6Sink[14] = (int)this + edge; return edge && pads[1].index != 0; }
// 0xB9620 Open: this on the stack, ret 8 (mode + this). esc357: mode pinned too (was this=ECX, ret 4).
bool CB3BackgroundComponent::Open(int mode) { CONV_STACK_THIS(); CONV_STACK(mode); g_c6Sink[7] = (int)this + mode; g_c6Op(); return g_c6Sink[8] != 0; }
// 0xBA990 Close (this=EAX), 0xB9D10 FadeTo (this=ESI, target on the stack): call out.
// esc357: no use of this after the call (the trailing m_active store made it ESI).
// w25d: 0xBA990 reads m_layer (+8) and writes +0x65..+0x67, never m_active.
void CB3BackgroundComponent::Close() { g_c6Sink[9] = m_layer; g_c6Op(); }
void CB3BackgroundComponent::FadeTo(float target) { g_c6Sink[10] = (int)this; g_c6Op(); m_fade = target; }
// 0xCB9D0 (this=ECX, virtual).
void C_vt_003AB5C0::Release() { g_c6Sink[11] = (int)this; g_c6Op(); }
// (PIN_METHOD on the virtual pins a vcall thunk: no effect.) A live instance emits the vtable.
static C_vt_003AB5C0 g_c6Release;
void *volatile g_c6ReleaseP = &g_c6Release;   // esc357: game this=ECX (ours was EAX)
// 0x141440 (this=EAX).
void CSfxPlayer::Func_141440() { g_c6Sink[12] = (int)this; g_c6Op(); }
// 0x20CD0, the shared empty function.
void C_vt_003AC06C::Slot1() {}
