// Stand-ins for src/frontend/online/joingame.cpp's 0x9CB60 (UpdateList, p505_fe): the list widget,
// scroll bar and font text callees (copies of gamebrowser.results.cpp's).
#include "frontend/online/joingame.h"
#include "frontend/textpanel.h"
#include "common/conv.h"
#define TP_FONTTEXT_REAL                // i8o: the game's convention (this=ESI font=EAX height=XMM2) and body
#include "textpanel_stubs.h"

static volatile int g_ulSink[8];
static const void *volatile g_ulEsc[8];
static void (*volatile g_ulClob)();

// 0xED090 CB3TableComponent::Prepare: this=EDI, panel=ECX (CL), five stack arguments (ret 0x14); calls out.
// esc357: the real body (recordlist.cpp, MATCH); the sink form had this and panel on the stack, ret 0x1C.
// 0x1C32C0: this on the stack, size=EAX, pivot=ECX, then data, anchor, colour on the stack (ret 0x10)
// (recordlist.drv.cpp's form).
void CFeSpriteDef::SetupAnchoredRect(const void *data, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot, const CVec2 *size)
{
    CONV_STACK_THIS();
    CONV_STACK(data);
    CONV_STACK(anchor);
    CONV_STACK(colour);
    g_ulSink[3] = (int)size;
    g_ulSink[4] = (int)pivot;
    g_ulClob();
    g_ulEsc[7] = data;
    g_ulSink[5] = (int)anchor + (int)colour + (int)this;
}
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
            back->SetupPanelEx(anchor, pivot, &((CFeSpriteDef *)m_text)->size, 0x1F, 0);
        else
            back->SetupPanelEx(anchor, pivot, size, 0x1F, 0);
    }
    return true;
}
// 0xED6C0 CB3TableComponent::FitToText: this on the stack (ret 4), calls out.
void CB3TableComponent::FitToText() { CONV_STACK_THIS(); g_ulSink[1] = 1; g_ulClob(); }
// 0xE2880 CB3ScrollBarComponent::Init: this and anchor on the stack, list=EAX, pivot=ECX, height=XMM0, ret 8.
bool CB3ScrollBarComponent::Init(const CVec2 *anchor, const CVec2 *pivot, const CFeListPos *list, float height)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    g_ulSink[4] = (int)list;
    g_ulSink[5] <<= (int)pivot;            // a shift count: pivot in ECX, as in the game (i7o)
    g_ulEsc[6] = anchor;
    g_ulSink[2] = (int)(height * height);   // esc352: a register use = XMM0 (cvttss2si [mem] kept it on the stack)
    g_ulClob();
    return true;
}
