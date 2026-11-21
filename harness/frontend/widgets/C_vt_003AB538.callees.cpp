// esc489: Func_D2020 0xD2020's callees with the game's conventions (they were opaque cdecl calls under
// /FORCE:UNRESOLVED in the drafts build, esc487 item 3) and the data it reads (was unresolved).
#include "frontend/widgetmgr.h"
#include "game/savegame.h"
#include "cg1/wstring.h"
#include "frontend/feheap.h"
#include "net/fesprites.h"
#include "core/conv.h"

static void (*volatile g_d20Clob)();
static volatile int g_d20Sink[4];

// 0x1B5BC0 CDateTime::FromSeconds (this=ESI, seconds on the stack, ret 4) and 0x1B5CE0 ToLocalTime (this=ESI):
// the real bodies (the XAPI time calls stay unresolved: non-LTCG, cdecl-opaque).
#include "../../../src/cg1/timer/timer_001.cpp"

// 0x1BE60 ApplyProfile: record=EAX, caller-pop, calls out.
// esc515: the game copies record EAX -> ESI because it passes it to 0x1CE70 in EDI (R3f); a noinline EDI-param
// callee here gives the stand-in the same EAX entry (it had taken record directly in ESI).
static __declspec(noinline) void ApEdiCallee(SProfileRecord *r) { int v = g_d20Sink[2]; g_d20Clob(); g_d20Sink[3] = *(int *)r + v; g_d20Clob(); g_d20Sink[2] = (int)r + v; }
void ApplyProfile(SProfileRecord *record)
{
    g_d20Sink[0] = *(int *)record;
    g_d20Clob();
    ApEdiCallee(record);
    g_d20Sink[1] = (int)record;
}

// 0xED6C0 CB3TableComponent::Func_ED6C0: this on the stack, ret 4, calls out.
void CB3TableComponent::Func_ED6C0()
{
    CONV_STACK_THIS();
    g_d20Sink[2] = m_flags;
    g_d20Clob();
    g_d20Sink[3] = (int)m_0c;
}

// 0x1C32C0 CFeSpriteDef::SetupAnchoredRect: this, data, anchor, colour on the stack, pivot/size in ECX/EAX
// (ret 0x10); calls out (FeSpriteFunc_1C4A60). (Not needed for 0xD2020's convention: without it, the same build.)
void CFeSpriteDef::SetupAnchoredRect(const void *data, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot, const CVec2 *size)
{
    CONV_STACK_THIS();
    CONV_STACK(data);
    CONV_STACK(anchor);
    CONV_STACK(colour);
    // t10: `g_d20Sink[0] = *(const int *)size << (int)pivot;` gives the game's pivot=ECX, size=EAX (conv SAME) but
    // 0xD2020 550 -> 611 (other orders 618 / 622): not kept.
    g_d20Sink[0] = *(const int *)size;
    g_d20Sink[1] = *(const int *)pivot;
    g_d20Clob();
    g_d20Sink[2] = (int)data + (int)anchor + (int)colour;
}

// 0xED090 CB3TableComponent::Func_ED090: the real body (copy of src/frontend/widgets/widgets_007.cpp, MATCH
// there). The game expands it, with CFeTexDict::Alloc and SetupPanelEx, inside 0xD2020 (0xD274C..0xD29AC);
// its inlined code is what frees EDI there (0xD2734 `mov edi,[g_feTexDict.m_layers]`), so `this` arrives in ECX.
extern CVec4 g_feListColour;
bool CB3TableComponent::Func_ED090(bool panel, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const void *data, bool panelBox)
{
    CONV_STACK(anchor);
    CONV_STACK(pivot);
    CONV_STACK(size);
    CONV_STACK(data);
    CONV_STACK(panelBox);
    CVec2 pad(1.0f, 2.0f);
    m_active = true;
    m_0B = false;
    int root = g_feTexDict.m_textureId;
    m_flags = 0;
    if (panel)
        m_flags = 1;
    if (panelBox)
        m_flags |= 2;
    Raw<int>(0x1C) = 0;
    CFeSpriteDef *text = g_feTexDict.Alloc(root, m_layer + 1);
    m_0c = text;
    text->SetupAnchoredRect(data, anchor, &g_feListColour, pivot, size);
    if (m_flags & 1) {
        CFeSpriteSetup *back = (CFeSpriteSetup *)g_feTexDict.Alloc(root, m_layer);
        m_10 = (int)back;
        if (m_flags & 2)
            back->SetupPanelEx(anchor, pivot, &((CFeSpriteDef *)m_0c)->size, 0x1F, 0);
        else
            back->SetupPanelEx(anchor, pivot, size, 0x1F, 0);
    }
    return true;
}
CVec4 g_feListColour = CVec4(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f));   // 0x00557980

// Data read by 0xD2020 (initialised data in the game; dynamic initialisers keep them unfolded).
CVec4 g_feColourSelected = CVec4(_mm_set_ps(1.0f, 1.0f, 1.0f, 1.0f));   // 0x00557890
CVec2 g_fe_407C80(0.0f, 0.5f);          // 0x00407C80
CVec2 g_fe_407C88(1.0f, 0.5f);          // 0x00407C88
int   g_44D15C;                         // 0x0044D15C
int   g_44D160;                         // 0x0044D160
int   g_44D1BC;                         // 0x0044D1BC
UTF16 g_thousandSep = ',';              // 0x003F7B00
UTF16 g_minusSign = '-';                // 0x003F7B0C
void *volatile g_d20Esc[] = { &g_feColourSelected, &g_44D15C, &g_44D160, &g_44D1BC };

// Draw callbacks stored by address into the stat cell records (0x1C3750 / 0x1C4750).
struct CFeIconXform;
struct CFeStyledCell;
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell)
{
    g_d20Sink[0] = (int)cell;
    g_d20Clob();
}
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell)
{
    g_d20Sink[1] = (int)cell;
    g_d20Clob();
}
