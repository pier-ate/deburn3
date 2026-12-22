// Callee stand-ins of CB3EventSummaryComponent::BuildRow (0xC4690): CHudSprite::SetPromptText (0x5AA60), the bar draw callback
// (0x48430) and Draw2DImage (0x1C1A60). Own file: hudwidget.h's CFont clashes with eatrax.h in the driver.
#include "hud/hudwidget.h"
#include "frontend/fesprite.h"
#include "common/conv.h"

static volatile int g_c480Sink;

// 0x5AA60 CHudSprite::SetPromptText: the real body (C_vt_003AB480.prompt.cpp, h8w).
void DrawSplitBar(CHudSprite *spr, void *ctx) { g_c480Sink = (int)spr; }
#include "common/pin.h"
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { ASM_OPAQUE(); g_c480Sink = (int)spr; }
