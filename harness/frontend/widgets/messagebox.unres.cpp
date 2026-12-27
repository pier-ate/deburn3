// esc350: callees of 0xD0890 / 0xD0D80 that were unresolved in this TU's link (tools/unresaudit.py MISSING).
#include "frontend/widgetmgr.h"
#include "audio/sfxplayer.h"

static void (*volatile g_u38Clob)();

// 0xFAD30 CFeSpriteSetup::SetupPanelEx (this=ESI, ECX/EDX + 3 stack, ret 0xC): the real body (as
// harness/frontend/widgets/onscreenkeyboard.drv.cpp).
#include "../../../src/frontend/render/panelexsprite.cpp"

// 0x141400: this=EAX (as harness/frontend/online/creategame.drv.cpp).
void CSfxPlayer::PlayVertical() { m_enabled = false; g_u38Clob(); }
