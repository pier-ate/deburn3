// Globals and stand-in callees for StepBarWidget 0x57040 (src/hud/hud_012.cpp).
#include "game/raceobj.h"
#include "game/racers.h"
#include "game/eventrequest.h"
#include "gamemodes/gamemode.h"
#include "audio/sfxplayer.h"
#include "net/netsession_min.h"
#include "common/conv.h"

static void (*volatile g_stepFp)();
static volatile int g_stepSink;
static volatile int g_stepSink2;

CB3Game       g_game;
CRaceState     g_raceState;
CSfxPlayer     g_sfx;
// CNetSession holds a polymorphic CLobbyClient: raw storage under its name.
__declspec(align(16)) char g_netSessionStorage[sizeof(CNetSession)];
#pragma comment(linker, "/ALTERNATENAME:?g_netSession@@3UCNetSession@@A=?g_netSessionStorage@@3PADA")
int            g_language;
float          g_frameTime;
void *volatile g_escStepTime[] = { &g_frameTime };     // h11d: the game re-reads g_frameTime at each use
bool           g_fe_5A3759;
unsigned char  g_463C60;

#define RULES_STORAGE(name)     __declspec(align(16)) char name##Storage[0x80];     __pragma(comment(linker, "/ALTERNATENAME:?" #name "@@3VCB3GameMode@@A=?" #name "Storage@@3PADA"))
RULES_STORAGE(g_multiRules0)
RULES_STORAGE(g_multiRules2)
RULES_STORAGE(g_teamRules1)

// Out-of-line Max copy (0x11510): the game calls it out of line.
#pragma inline_depth(0)
#include "../../src/core/vec4.cpp"
#pragma inline_depth()

// 0x17310 (this=EAX, ret AL): CScoreCombo::Post's out-of-line copy asks it.
bool CB3Game::IsShowingReplay() { g_stepFp(); return g_stepSink != 0; }

// 0x194380 / 0x194430 (this=ECX, ret XMM0): leaves.
// esc356 tried: this=ECX via a shift count (SAME) as a sink write (0x57040 1948 -> 1963) or an index read
// (1951); the real bodies need RaceLength/LapProgress. Kept the EAX leaves.
// w32b: the real body's shape (this=ECX, calls nothing, clobbers EAX/EDX/XMM0-3; hud_standins.h's copy).
// w49r: the shared real body (lapdistance.standins.h: this=ECX, lap index at +0x350 like the game; the copy here
// had this=EDX and read `lap` (+0x14)).
#include "../score/lapdistance.standins.h"
// t10: `return lapStart + (float)(1 << (int)this)` gives this=ECX (conv SAME) but 0x57040 1029 stays 1029: not kept.
// w49r: the real body (score.cpp): this=ECX like the game.
float CRaceProgress::LapFraction()
{
    if (lapStart != -1.0f && numLaps > 0)
        return LapProgress() / RaceLength(numLaps);
    return 0.0f;
}

// 0x141010 (channel=EAX, ret 0x18); 0x141150 / 0x140D30 (this=ESI, level=EAX).
// esc431: fe_standins.h's FE_STANDIN_PLAY form (every stack param pinned; the sink form dropped the unused
// volume..fade and came out ret 8).
// (0x57040 1948 -> 1911; the old body was `g_stepSink = channel + (int)id; g_stepFp();`.)
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id);
    CONV_STACK(volume);
    CONV_STACK(pitch);
    CONV_STACK(loop);
    CONV_STACK(fade);
    g_stepSink = channel;
    g_stepFp();
    g_stepSink2 = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
void CSfxPlayer::PlayTakedown(int level)
{
    g_stepSink = level;
    g_stepFp();
    g_stepSink2 = (int)this;
    g_stepFp();
    g_stepSink2 += (int)this;
}
void CSfxPlayer::PlayTakedownHit(int level)
{
    g_stepSink = level + 1;
    g_stepFp();
    g_stepSink2 = (int)this;
    g_stepFp();
    g_stepSink2 -= (int)this;
}
