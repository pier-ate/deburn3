// Harness driver for src/frontend/screens/C_vt_003ABED4.cpp (the music-player stand-ins are
// flow_013.music.cpp's).
#define SS_GLOBALS
#define SS_SETTEXT
#define SS_D4700
#define SS_D5AD0
#define SS_FADE
#define SS_REFRESH
#define SS_R7B
#include "screen_standins.h"
#define P23_FADERUPD
#include "p23_standins.h"
#include "audio/musicplayer.h"
#include "audio/musicpreset.h"
#include "game/savegame.h"
#include "core/vec4.h"

SGameOptions g_options;
int SongFlagsToChoice(unsigned flags);
void ApplySongOptions();
void __stdcall RestartSongPreview(C_vt_003ABED4 *screen, int song);
void __stdcall SelectSoundtrack(int index, C_vt_003ABED4 *screen);
void __stdcall ApplySoundtrackFlags(C_vt_003ABED4 *screen);
void __stdcall NextSoundtrack(C_vt_003ABED4 *screen);
void __stdcall Func_84570(C_vt_003ABED4 *screen);
volatile int g_drvSink;

void C_vt_003ABED4::Slot0() { g_ssClob(); }
C_vt_003ABED4 g_screen;
extern const int g_soundtrackModeTextIds[2];
const int g_soundtrackModeTextIds[2] = { 0x2800010a, 0x3000010a };
extern const int g_songChoiceTextIds[4];
const int g_songChoiceTextIds[4] = { 0x1c1, 0x1c2, 0x1c3, 0x1c4 };
UTF16 g_lineBreak[2] = { 10, 0 };
bool g_sfxAltMixer;
void *volatile g_actEsc[] = { (void *)g_soundtrackModeTextIds, (void *)g_songChoiceTextIds, g_lineBreak, &g_sfxAltMixer };

// 0xB9D10 FadeTo: this=ESI, t on the stack, ret 4; an aligned (and esp,-16) frame.
void C_vt_003AB4F0::FadeTo(float target)
{
    CONV_STACK(target);
    CVec4 v;
    g_ssSink[22] = (int)&v;
    g_ssClob();
    m_fade = target;
    m_fadeTime = target;
}
// 0x837F0 the layout: this=ESI, an aligned (and esp,-16) frame.
void Func_837F0(C_vt_003ABED4 *screen)
{
    CVec4 v;
    g_ssSink[23] = (int)&v;
    g_ssClob();
    g_ssSink[20] = (int)screen;
    g_ssClob();
    g_ssSink[21] = screen->m_938;
}
__declspec(noinline) void ActivateCaller() { g_screen.Activate(); }   // 0x696BB: this=EBX
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreenI12 *s = &g_screen;
    s->Slot0();
    s->Slot1();
    g_drvSink = SongFlagsToChoice(g_drvSink);
    g_drvSink = g_screen.SetSongChoice(g_drvSink, 1);
    g_screen.Activate();
    ALIGN_UNTRUSTED_CALL(NextSoundtrack(&g_screen));   // 0x84ba0: no direct callers
    Func_84570(&g_screen);                              // 0x837F0: push esi
    ApplySongOptions();
    ApplySoundtrackFlags(&g_screen);
    RestartSongPreview(&g_screen, g_screen.m_93C);
    SelectSoundtrack(((CMusicPreset *)g_screen.m_9BC)->m_50, &g_screen);
}
