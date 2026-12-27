// 0xCA090 CB3HelpBarComponent::SetHelp for screens/noticechoice: this=EAX (kept in ESI), help=EBX, width=XMM0,
// list and b on the stack, ret 8 (shape of harness/frontend/online/reportplayer.drv.cpp's stand-in).
#include "frontend/widgetmgr.h"
#include "frontend/helpbar.h"
#include "common/conv.h"
#include "common/align.h"

static volatile float g_s23F[2];
static volatile int g_s23Sink[8];
static void (*volatile g_s23Clob)();

bool CB3HelpBarComponent::SetHelp(const CFeHelpText *help, float width, CFeListPos *list, bool b)
{
    ALIGN_NEED();
    CONV_STACK(list);
    CONV_STACK(b);
    g_s23F[0] = width;
    g_s23Sink[0] = (int)this + m_layer;
    int x = g_s23Sink[1] + 1;
    int y = g_s23Sink[1] + 2;
    g_s23Clob();
    g_s23Sink[2] = x + (int)list + b;
    g_s23Sink[3] = y + (int)help->text;
    g_s23Clob();
    g_s23Sink[4] = x + y + (int)help;
    return true;
}
