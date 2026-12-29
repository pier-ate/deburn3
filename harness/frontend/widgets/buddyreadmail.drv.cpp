// Harness driver for src/frontend/widgets/buddyreadmail.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FREEROOT
#define FE_ALLOC
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#define FE_REAL_TEXTDRAW
#include "widget_standins.h"
#include "frontend/online/terms.h"
#include "frontend/barsprites.h"
#include "cg1/unicode.h"
#include "core/textbank.h"
#include "common/xmmparam.h"
#include "common/align.h"
#include "render/graphicsmgr.h"

void CB3BuddyReadMailComponent::UpdateFrame(int arg) { g_feClob(); }   // elsewhere in the TU
CB3BuddyReadMailComponent g_widget;

CVec2 g_readMailPosition;

extern CFeTextBoxParams g_readMailTextParams;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56FF78, g_fe_56FF00
// esc312: re-escaped g_frontEndShared.m_strings.m_next (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escape508[] = { &g_frontEndShared.m_spritePool.m_rootNode, /* esc284: g_readMailPosition unescaped (game W0 A0) */ &g_readMailTextParams, &g_frontEndShared.m_selected, &g_frontEndShared.m_strings.m_next };
// esc690 (tools/escadd.py --each): g_textBank and g_graphicsManager.m_fontSmall escape as in the whole-program link (0xBC4F0
// 263 -> 247 / 261 alone); g_graphicsManager.m_font must stay unescaped here (313).
void *volatile g_esc508b[] = { &g_textBank, &g_graphicsManager.m_fontSmall, &g_graphicsManager.m_font };

// 0x1C2790 CFeSpriteDef::SetupTextBox: this=ESI, height=XMM6, seven stack arguments, ret 0x1C; aligned frame.
// esc677: the real body, from buddyreadmail.r2d5.cpp (harness/cg1/render2d/render2d005_real.h), instead of the
// esc418/esc609 stand-in (exact register clobbers in a noinline asm leaf + pointer-escaping stores).
CFeSpriteDef *volatile g_tbSprite;

// 0xFAD30 SetupPanelEx: the real body.
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_feSink[5] = (int)spr; }
#include "../../../src/frontend/render/panelexsprite.cpp"
// 0x1B2CE0 Utf8ToUnicodeChecked: the real body gives the real convention.
#define Utf8ToUnicode Utf8ToUnicode_Unused
#include "../../../src/cg1/string/unicode.cpp"

// The game's caller (0xAF7B0) holds an 8-aligned local.
static __declspec(noinline) void AlignedCaller(const char *a, const char *b, const char *c)
{
    FE_ALIGNED_FRAME();
    g_widget.Prepare(a, b, c);
}
const char *volatile g_msgA, *volatile g_msgB, *volatile g_msgC;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    AlignedCaller(g_msgA, g_msgB, g_msgC);
}
