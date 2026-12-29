// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/soundtrack.cpp (the music-player stand-ins are
// training.music.cpp's).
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
#include "render/graphicsmgr.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };

int SongFlagsToChoice(unsigned flags);
void RestoreSongOptions();
void __stdcall RestartSongPreview(CB3MyBurnoutSettingsEATraxPage *screen, int song);
void __stdcall SelectSoundtrack(int index, CB3MyBurnoutSettingsEATraxPage *screen);
void __stdcall SaveSongOptions(CB3MyBurnoutSettingsEATraxPage *screen);
void __stdcall NextSoundtrack(CB3MyBurnoutSettingsEATraxPage *screen);
void __stdcall FillSongRows(CB3MyBurnoutSettingsEATraxPage *screen);
void LayoutSongList(CB3MyBurnoutSettingsEATraxPage *screen);
volatile int g_drvSink;

CB3MyBurnoutSettingsEATraxPage g_screen;
extern const int g_soundtrackModeTextIds[2];
extern const int g_soundtrackModeTextIds[];
extern const int g_songChoiceTextIds[4];
extern const int g_songChoiceTextIds[];
extern UTF16 g_lineBreak[];
void *volatile g_actEsc[] = { g_lineBreak, /* esc284: g_musicUsesStreamObj unescaped (game W0 A0) */ &g_frontEndShared.m_screen, &g_frontEndShared.m_phase,
                              &g_frontEndShared.m_startFlag, &g_frontEndShared.m_timer,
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
// 0x837F0 the layout is real source now (src/frontend/screens/soundtrack.cpp); its callees are
// harness/frontend/screens/soundtrack.layout.cpp.
// The game calls Activate from a virtual OnMessage (reached through the vtable, so its frame
// isn't known aligned): call it from a function reached through a pointer, likewise.
// The screen lives in g_screenMgr in the game, whose address escapes: Activate's stores through
// `this` may alias the front-end globals, so pass a screen LTCG can't see through. (dds1, from ddc)
CB3MyBurnoutSettingsEATraxPage *volatile g_activateScreen = &g_screen;
static __declspec(noinline) void ActivateCaller() { g_activateScreen->Activate(); }   // 0x696BB: this=EBX
void (*volatile g_activateCaller)() = ActivateCaller;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreenPlain *s = &g_screen;
    g_screen.CB3MyBurnoutSettingsEATraxPage::Update();
    s->Release();
    g_drvSink = SongFlagsToChoice(g_drvSink);
    g_drvSink = g_screen.SetSongChoice(g_drvSink, 1);
    g_activateCaller();
    LayoutSongList(&g_screen);                    // second call site: keeps the single-caller layout out of line
    ALIGN_UNTRUSTED_CALL(NextSoundtrack(&g_screen));   // 0x84ba0: no direct callers
    FillSongRows(&g_screen);                              // 0x837F0: push esi
    RestoreSongOptions();
    SaveSongOptions(&g_screen);
    RestartSongPreview(&g_screen, g_screen.m_soundtrack);
    SelectSoundtrack(((CMusicPreset *)g_screen.m_preset)->index, &g_screen);
}
