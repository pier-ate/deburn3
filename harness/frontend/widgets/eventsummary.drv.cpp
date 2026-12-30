// Harness driver for src/frontend/widgets/eventsummary.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "frontend/eventsummary.h"
#define FE_REAL_FREEROOT
#define FE_W3B_SET
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#include "frontend/widgets/widget_standins.h"
#include "frontend/screenmgr.h"
#include "game/racers.h"
#include "game/b3game.h"
#include "vehicle/snapshotbuffer.h"
#include "world/eventmarkers.h"
#include "app/racetask.h"

void *volatile g_escape480[] = { &g_frontEndShared.m_progress, &g_frontEndShared.m_phase };

CB3EventSummaryComponent g_w480;
struct CMgrStub { char pad[0x5AD0]; CB3EventSummaryComponent w; };
extern CMgrStub g_mgr480;
CMgrStub g_mgr480;

CVec2 g_summaryTextScale(1.2f, 1.2f);
float g_hudGridBottom, g_hudGridTop;
CFeUVRect g_iconRects[16];
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_hudGridBottom, g_hudGridTop
void *volatile g_escape480c[] = { &g_frontEndShared.m_caption, &g_frontEndShared.m_selected, &g_frontEndShared.m_white, g_feSharedIconTextures, g_iconRects, &g_textBank };

unsigned short g_txt480[64];
unsigned char g_byte480;
unsigned short *g_o480a, *g_o480b;
// esc312: re-escaped g_frontEndShared.m_strings.m_next (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escape480b[] = { g_txt480, &g_byte480, &g_frontEndShared.m_strings.m_next };

// Show's inputs: the session's rules object (g_session+0x1B8), the lap source, the race state and race object.
CB3Game g_game;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int dt)
{
    g_mgr480.w.Show(dt);                // 0x723EA: this=EAX, mode on the stack
    FeSplitTitleText(g_txt480, &g_o480a, &g_o480b);
    FeFormatByteText(&g_byte480, g_txt480, g_txt480 + 8);
    g_mgr480.w.Init();                  // 0x60A60: lea ecx,[edi+0x5AD0]; call
    g_mgr480.w.BuildRow(dt, g_txt480, g_txt480 + 8, dt != 0);   // 0xC4C22: this=EAX, 4 stack args
    w->UpdateFrame(dt);
    w->Release();
}
