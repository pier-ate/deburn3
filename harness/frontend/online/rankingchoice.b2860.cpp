// Callees of 0xB2860 (CB3OnlineSelectTrackPage::UpdateMenu).
#include "frontend/widgetmgr.h"
#include "frontend/felist.h"
#include "audio/sfxplayer.h"
#include "assets/events.h"
#include "cg1/cgsid.h"
#include "core/conv.h"

static void (*volatile g_b60Clob)();
static volatile int g_b60Sink[8];
static volatile CgsID g_b60Track;

// 0xCBDC0 CFeListPos::Next: this=EAX, leaf.
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}

// 0x141400 CSfxPlayer::PlayVertical: this=EAX, calls out.
void CSfxPlayer::PlayVertical() { g_b60Sink[0] = (int)this; g_b60Clob(); }

// 0xD5DA0 (this=ESI, three stack args, ret 0xC).
void CB3PromptsComponent::SetPrompts(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK(ab);
    CONV_STACK(c);
    g_b60Sink[1] = a + b + c;
    g_b60Clob();
    g_b60Sink[2] = ((volatile int *)this)[1];
    g_b60Sink[3] = ((volatile int *)this)[2];
}

// 0x1582D0 GetEventTrack: cdecl, id on the stack, returns EDX:EAX.
CgsID GetEventTrack(CgsID id) { g_b60Track = id; g_b60Clob(); return g_b60Track; }
