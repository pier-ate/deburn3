// Stand-ins for src/frontend/widgets/scrolltext.cpp's 0xD0150 Setup: the font global, g_frontEndShared, the
// text-box set-up (0x1C2790, this=ESI, height=XMM6, ret 0x1C) and the real panel set-up (0xFAD30).
#include "frontend/scrolltext.h"
#include "frontend/screenmgr.h"
#include "frontend/barsprites.h"
#include "common/conv.h"
#include "common/xmmparam.h"
#include "common/align.h"

static void (*volatile g_s4Lib)();
static volatile int g_s4Sink[16];
static volatile float g_s4F, g_s4F2;
// esc567 (tools/escprune.py): &g_graphicsManager.m_fontSmall no longer escaped: 0xD0150 92 -> 90, no MATCH lost.
void *volatile g_s4Esc[] = { &g_frontEndShared };

// 0x1C2790 CFeSpriteDef::SetupTextBox (this=ESI, height=XMM6, seven stack arguments, ret 0x1C; aligned frame):
// esc677: the real body, from scrolltext.r2d5.cpp. The stand-in that was here ended in an opaque call
// (every XMM register clobbered), so Setup could not keep its float zero in XMM7 across the call.

#include "common/pin.h"
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_s4Sink[12] = (int)spr + (int)ctx; }
#include "../../../src/frontend/render/panelexsprite.cpp"
