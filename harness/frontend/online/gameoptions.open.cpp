// Callee stand-ins of OpenOnlineGameOptions (0x995F0, src/frontend/online/gameoptions.cpp): the caption widget's
// SetText (0xC9240), the header widget's Open (0xB9620), the cursor widget's Refresh (0xD3AF0), CFrontEndShared::Reset
// (0x63670) and the track table lookups (0x158640, 0x1586A0). Shapes of messagereply.state1.cpp.
#include "frontend/online/gameoptions.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "camera/tracktables.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_openClob)();
static volatile int g_openSink[12];

// 0xC9240: this=ECX, style=EAX, text on the stack, ret 4.
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    ALIGN_NEED();
    CONV_STACK(text);
    g_openSink[0] = style;
    g_openSink[1] = (int)this;
    g_openClob();
    g_openSink[2] = (int)text;
    return true;
}
// 0xB9620 Open: this and mode on the stack, ret 8.
bool CB3BackgroundComponent::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_openClob();
    g_openSink[3] = mode;
    return true;
}
// 0xD3AF0: this=EDI.
bool CB3PromptBarComponent::Refresh()
{
    ALIGN_NEED();
    volatile int *p = &g_openSink[g_openSink[4]];
    g_openClob();
    p[0] = (int)m_upperPanel;
    g_openClob();
    p[1] = (int)m_upperPanelCopy;
    return true;
}
// 0x63670 CFrontEndShared::Reset: this=EAX.
void CFrontEndShared::Reset() { g_openSink[5] = (int)this; g_openClob(); }
// 0x158640 FindTrackIndex: cdecl, id on the stack. 0x1586A0 GetTrackRegion: index=EAX.
int FindTrackIndex(CgsID id) { g_openSink[6] = (int)id + (int)(id >> 32); g_openClob(); return g_openSink[7]; }
int GetTrackRegion(int index) { g_openSink[8] = index; g_openClob(); return g_openSink[9]; }
