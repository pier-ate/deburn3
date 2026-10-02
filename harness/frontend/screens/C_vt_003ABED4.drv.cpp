// Harness driver for src/frontend/screens/C_vt_003ABED4.cpp (the music-player stand-ins are
// flow_013.music.cpp's).
#define SS_GLOBALS
#include "screen_standins.h"
#include "audio/musicplayer.h"
#include "audio/musicpreset.h"
#include "game/savegame.h"

SGameOptions g_options;
int SongFlagsToChoice(unsigned flags);
void ApplySongOptions();
volatile int g_drvSink;

void C_vt_003ABED4::Slot0() { g_ssClob(); }
C_vt_003ABED4 g_screen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreenI12 *s = &g_screen;
    s->Slot0();
    s->Slot1();
    g_drvSink = SongFlagsToChoice(g_drvSink);
    g_drvSink = g_screen.SetSongChoice(g_drvSink, 1);
    ApplySongOptions();
}
