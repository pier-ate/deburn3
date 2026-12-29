// esc489: ShowSaveSlot 0xD2020's callees with the game's conventions (they were opaque cdecl calls under
// /FORCE:UNRESOLVED in the drafts build, esc487 item 3) and the data it reads (was unresolved).
#include "frontend/widgetmgr.h"
#include "game/savegame.h"
#include "cg1/wstring.h"
#include "frontend/feheap.h"
#include "frontend/barsprites.h"
#include "core/conv.h"

static void (*volatile g_d20Clob)();
static volatile int g_d20Sink[4];

// 0x1B5BC0 CDateTime::FromSeconds (this=ESI, seconds on the stack, ret 4) and 0x1B5CE0 ToLocalTime (this=ESI):
// the real bodies (the XAPI time calls stay unresolved: non-LTCG, cdecl-opaque).
#include "../../../src/cg1/timer/raceclock.cpp"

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

// 0xED6C0 CB3TableComponent::FitToText: this on the stack, ret 4, calls out.
void CB3TableComponent::FitToText()
{
    CONV_STACK_THIS();
    g_d20Sink[2] = m_flags;
    g_d20Clob();
    g_d20Sink[3] = (int)m_text;
}

// 0x1C32C0 CFeSpriteDef::SetupAnchoredRect: the real body (profilemessagebox.r2d5.cpp, w49t); the clobber-set stand-in
// took pivot/size in EAX/EDX (the game ECX/EAX; t10's shift-count form got the registers but 0xD2020 550 -> 611).

// 0xED090 CB3TableComponent::Prepare: the real body (copy of src/frontend/widgets/recordlist.cpp, MATCH
// there). The game expands it, with CFeSpritePool::Alloc and SetupPanelEx, inside 0xD2020 (0xD274C..0xD29AC);
// its inlined code is what frees EDI there (0xD2734 `mov edi,[g_frontEndShared.m_spritePool.m_layers]`), so `this` arrives in ECX.
bool CB3TableComponent::Prepare(bool panel, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const void *data, bool panelBox)
{
    CONV_STACK(anchor);
    CONV_STACK(pivot);
    CONV_STACK(size);
    CONV_STACK(data);
    CONV_STACK(panelBox);
    CVec2 pad(1.0f, 2.0f);
    m_active = true;
    m_0B = false;
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    m_flags = 0;
    if (panel)
        m_flags = 1;
    if (panelBox)
        m_flags |= 2;
    m_headingPanel = 0;
    CFeSpriteDef *text = g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
    m_text = text;
    text->SetupAnchoredRect(data, anchor, &g_frontEndShared.m_black, pivot, size);
    if (m_flags & 1) {
        CFeSpriteSetup *back = (CFeSpriteSetup *)g_frontEndShared.m_spritePool.Alloc(root, m_layer);
        m_panel = back;
        if (m_flags & 2)
            back->SetupPanelEx(anchor, pivot, &m_text->size, 0x1F, 0);
        else
            back->SetupPanelEx(anchor, pivot, size, 0x1F, 0);
    }
    return true;
}

// Data read by 0xD2020 (initialised data in the game; dynamic initialisers keep them unfolded).
CVec2 g_fe_407C80(0.0f, 0.5f);          // 0x00407C80
CVec2 g_fe_407C88(1.0f, 0.5f);          // 0x00407C88
#include "profile/calculateddata.h"
CB3ProfileCalculatedData g_calculatedData;   // 0x0044CFC8 (o5x: its address is taken in the game: a store through a pointer may change it)
UTF16 g_thousandSep = ',';              // 0x003F7B00
UTF16 g_minusSign = '-';                // 0x003F7B0C
void *volatile g_d20Esc[] = { &g_frontEndShared.m_selected, &g_calculatedData };

// Draw callbacks stored by address into the stat cell records (0x1C3750 / 0x1C4750).
struct CFeIconXform;
struct CFeStyledCell;
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell)
{
    g_d20Sink[0] = (int)cell;
    g_d20Clob();
}
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell)
{
    g_d20Sink[1] = (int)cell;
    g_d20Clob();
}
