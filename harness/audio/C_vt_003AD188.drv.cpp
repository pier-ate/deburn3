// Harness driver for src/audio/C_vt_003AD188.cpp (CSfxPlayer::Play and the cue tail).
#include "soundcore.standins.h"
#include "audio/sfxplayer.h"
#include "debug/entitymgr.h"

CSfxPlayer g_sfx;
float g_engineDuckTime, g_worldTime;
void *volatile harness_escape_ad188[] = {&g_sfx, &g_engineDuckTime, &g_worldTime};

volatile int g_sink;
volatile int g_level, g_medal;
volatile bool g_ding;

extern "C" __declspec(dllexport) void HarnessEntry(CgsID id, float vol, float pitch, int channel)
{
    g_sfx.Play(channel, id, vol, pitch, true, 0.0f);
    g_sfx.Play(g_sfx.m_channelA, id, vol, pitch, false, 0.5f);
    g_sfx.PlayCount();
    g_sfx.PlayTakedown(g_level);
    g_sfx.PlayTakedown(4);
    g_sfx.PlayMedal(g_medal, g_ding);
    g_sfx.PlayKbDelete();
    g_sfx.PlayKbMove();
    g_sfx.PlayKbSelect();
    g_sfx.Func_141400();
    g_sfx.Func_141440();
    g_sfx.Func_141480();
    g_sfx.PlayGTurn();
    g_sfx.PlayRoadshow();
    g_sfx.PlayGlobeHigh();
    g_sfx.PlayResolve();
    g_sfx.PlayIconHilite();
    g_sfx.PlayGSweep();
    g_sfx.PlayGameMade();
    g_sfx.PlayGameShut();
    g_sfx.PlayJoinedGame();
    g_sfx.PlayPlayerJoin();
    g_sfx.PlayPlayerLeft();
    g_sfx.PlayGameStart();
    g_sfx.PlayMulti();
    g_sfx.PlayNMulti();
    g_sfx.PlaySteal();
    g_sfx.PlayCashBonus();
    g_sfx.PlayHBreak();
    g_sfx.PlayCBreak();
    g_sfx.PlaySpeedUp();
    g_sink++;
}
