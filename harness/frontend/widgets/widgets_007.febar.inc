// The matched copy of 0xB52A0 (CFeBarSprite::Setup: this=ESI, outer=EDI, the rest on the stack, ret 0x14), the callee of
// FeListUpdate (0xEC2E0), included by widgets_007.drv.cpp. w52b: the real body replaces the old opaque stand-in (which
// left ESI/EDI alone and gave the callee's `edi` facts away): FeListUpdate 560 -> 400 with the source restructure
// (link order did not matter: drv-first and src-first scored the same).
#include "../../../src/frontend/widgets/widgets_001.cpp"

// The quad draws of the file's other functions (never called from this TU's targets).
static void (*volatile g_fbClob)();
void DrawFeColouredQuad(const CVec2 *, const CVec2 *, int, const CVec4 *) { g_fbClob(); }
void DrawFeSolidQuad(const CVec4 *, const CVec2 *, const CVec2 *, int) { g_fbClob(); }
