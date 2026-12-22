// Harness driver for src/frontend/widgets/C_vt_003AB480.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "frontend/C_vt_003AB480.h"
#define FE_REAL_FREEROOT
#define FE_W3B_SET
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#include "frontend/widgets/widget_standins.h"
#include "frontend/screenmgr.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "vehicle/netsnapshot.h"
#include "vehicle/vehiclemodelset.h"
#include "app/racetask.h"

float g_fe_557A60;
int   g_feScreenPhase;
void *volatile g_escape480[] = { &g_fe_557A60, &g_feScreenPhase };

CB3EventSummaryComponent g_w480;
struct CMgrStub { char pad[0x5AD0]; CB3EventSummaryComponent w; };
extern CMgrStub g_mgr480;
CMgrStub g_mgr480;

CVec4 g_feCaptionColour;
CVec2 g_fe_407010(1.2f, 1.2f);
CVec4 g_feColourSelected;
char g_feCameraTarget[16];
float g_hudGridRight, g_hudGridLeft;
struct CTexture *g_feArrowTexture[32];
CFeUVRect g_feIconUVs[16];
struct CTextBank *g_textBank;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_hudGridRight, g_hudGridLeft
void *volatile g_escape480c[] = { &g_feCaptionColour, &g_feColourSelected, g_feCameraTarget, g_feArrowTexture, g_feIconUVs, &g_textBank };

unsigned short *g_feTextHeap;
unsigned short g_txt480[64];
unsigned char g_byte480;
unsigned short *g_o480a, *g_o480b;
// esc312: re-escaped g_feTextHeap (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escape480b[] = { g_txt480, &g_byte480, &g_feTextHeap };

// Show's inputs: the session's rules object (g_session+0x1B8), the lap source, the race state and race object.
CB3Game g_game;
CRaceState g_raceState;
CSnapSession *g_session;
CLapSource *g_735524;
bool g_fe_5A3759;
unsigned char g_463C60;
CVehicleModelSet g_vehicleModelSet;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int dt)
{
    g_mgr480.w.Show(dt);                // 0x723EA: this=EAX, mode on the stack
    FeSplitTitleText(g_txt480, &g_o480a, &g_o480b);
    FeFormatByteText(&g_byte480, g_txt480, g_txt480 + 8);
    g_mgr480.w.Init();                  // 0x60A60: lea ecx,[edi+0x5AD0]; call
    g_mgr480.w.BuildRow(dt, g_txt480, g_txt480 + 8, dt != 0);   // 0xC4C22: this=EAX, 4 stack args
    w->Slot0(dt);
    w->Release();
}
