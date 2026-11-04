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
void C_vt_003ABED4_Layout(C_vt_003ABED4 *screen);
volatile int g_drvSink;

C_vt_003ABED4 g_screen;
extern const int g_soundtrackModeTextIds[2];
const int g_soundtrackModeTextIds[2] = { 0x2800010a, 0x3000010a };
extern const int g_songChoiceTextIds[4];
const int g_songChoiceTextIds[4] = { 0x1c1, 0x1c2, 0x1c3, 0x1c4 };
UTF16 g_lineBreak[2] = { 10, 0 };
bool g_sfxAltMixer;
void *volatile g_actEsc[] = { g_lineBreak, /* esc284: g_sfxAltMixer unescaped (game W0 A0) */ &g_feCurrentScreen, &g_feScreenPhase,
                              &g_feFlag_55927F, &g_feScreenTimer,
                              &g_textBank /* esc411: 0x84570 re-reads it after every inline string copy */ };

// 0xB9D10 FadeTo: this=ESI, t on the stack, ret 4; an aligned (and esp,-16) frame.
void CB3BackgroundComponent::FadeTo(float target)
{
    CONV_STACK(target);
    CVec4 v;
    g_ssSink[22] = (int)&v;
    g_ssClob();
    m_fade = target;
    m_fadeTime = target;
}
// 0x837F0 the layout is real source now (src/frontend/screens/C_vt_003ABED4.cpp); its callees are
// harness/frontend/screens/C_vt_003ABED4.layout.cpp.
// The game calls Activate from a virtual OnMessage (reached through the vtable, so its frame
// isn't known aligned): call it from a function reached through a pointer, likewise.
// The screen lives in g_screenMgr in the game, whose address escapes: Activate's stores through
// `this` may alias the front-end globals, so pass a screen LTCG can't see through. (dds1, from ddc)
C_vt_003ABED4 *volatile g_activateScreen = &g_screen;
static __declspec(noinline) void ActivateCaller() { g_activateScreen->Activate(); }   // 0x696BB: this=EBX
void (*volatile g_activateCaller)() = ActivateCaller;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreenI12 *s = &g_screen;
    g_screen.C_vt_003ABED4::Slot0();
    s->Slot1();
    g_drvSink = SongFlagsToChoice(g_drvSink);
    g_drvSink = g_screen.SetSongChoice(g_drvSink, 1);
    g_activateCaller();
    C_vt_003ABED4_Layout(&g_screen);                    // second call site: keeps the single-caller layout out of line
    ALIGN_UNTRUSTED_CALL(NextSoundtrack(&g_screen));   // 0x84ba0: no direct callers
    Func_84570(&g_screen);                              // 0x837F0: push esi
    ApplySongOptions();
    ApplySoundtrackFlags(&g_screen);
    RestartSongPreview(&g_screen, g_screen.m_93C);
    SelectSoundtrack(((CMusicPreset *)g_screen.m_9BC)->m_50, &g_screen);
}
