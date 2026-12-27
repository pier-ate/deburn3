// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/widgets/scrolltext.cpp.
#include "frontend/scrolltext.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"

void CB3PageTextComponent::UpdateFrame(int arg) {}
CB3PageTextComponent g_w498;
// esc399 probe: escape the text-box border so stores through sprite pointers may alias it.
extern CVec2 s_border;
void *volatile g_w498BorderEscape[] = { &s_border };

// The game's callers (0x8F580, 0xA59A0, ...) build 8-aligned frames, so LTCG knows the stack is
// aligned on entry and the targets need no `and esp,-8` of their own.
int AlignedCaller(CFeWidget *w, int n)
{
    FE_ALIGNED_FRAME();
    CB3PageTextComponent *box = (CB3PageTextComponent *)((char *)&g_w498 + n);
    w->Release();
    box->PlaceCursor();
    if (box->ScrollUp())                // ecx = box
        return 1;
    if (box->ScrollDown())
        return 2;
    return 0;
}
int AlignedCaller2(int n)
{
    FE_ALIGNED_FRAME();
    CB3PageTextComponent *box = (CB3PageTextComponent *)((char *)&g_w498 + n * 2);
    box->PlaceCursor();
    if (box->ScrollDown())
        return 3;
    if (box->ScrollUp())
        return 4;
    return 0;
}

// 0x8F580 style caller: this=EDI (g_widgetMgr+0x4A70), pos=EBX, size/text/mode on the stack.
CVec2f g_pos498, g_size498;
int AlignedCaller3(const unsigned short *text, int mode)
{
    g_w498.Setup(&g_pos498, &g_size498, text, mode);
    return 5;
}

extern "C" __declspec(dllexport) int HarnessEntry(CFeWidget *w, int n)
{
    return AlignedCaller(w, n) + AlignedCaller2(n) + AlignedCaller3((const unsigned short *)w, n);
}
