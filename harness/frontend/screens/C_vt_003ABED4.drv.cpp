// Harness driver for src/frontend/screens/C_vt_003ABED4.cpp (the music-player stand-ins are
// flow_013.music.cpp's).
#define SS_GLOBALS
#define SS_SETTEXT
#define SS_D4700
#define SS_D5AD0
#include "screen_standins.h"
#include "audio/musicplayer.h"
#include "audio/musicpreset.h"
#include "game/savegame.h"

SGameOptions g_options;
int SongFlagsToChoice(unsigned flags);
void ApplySongOptions();
void __stdcall RestartSongPreview(C_vt_003ABED4 *screen, int song);
void __stdcall SelectSoundtrack(int index, C_vt_003ABED4 *screen);
void __stdcall ApplySoundtrackFlags(C_vt_003ABED4 *screen);
void __stdcall NextSoundtrack(C_vt_003ABED4 *screen);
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
    ALIGN_UNTRUSTED_CALL(NextSoundtrack(&g_screen));   // 0x84ba0: no direct callers
    ApplySongOptions();
    ApplySoundtrackFlags(&g_screen);
    RestartSongPreview(&g_screen, g_screen.m_93C);
    SelectSoundtrack(((CMusicPreset *)g_screen.m_9BC)->m_50, &g_screen);
}
