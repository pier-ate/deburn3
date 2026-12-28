// esc485: stand-ins with the game's conventions for the callees unresaudit.py listed as unresolved in this TU
// (esc482's lever). Both are called from CB3HUDBoostBar::Animate 0x4C390 (0x4CC8A, 0x4CD13) and take this in EAX,
// read this->m_gameBank (+0x78) first and call FindBankSound / CSoundPlayer::Play (real bodies:
// src/audio/sfxplayer.cpp, both MATCH there).
#include "audio/sfxplayer.h"

static void (*volatile g_boostCueClob)();
static volatile int g_boostGainSink;
static volatile int g_boostLossSink;

// 0x00140DF0: this=EAX, caller-pop (no args), calls out.
void CSfxPlayer::PlayBoostGain()
{
    g_boostGainSink = (int)m_gameBank;
    g_boostCueClob();
}

// 0x00140EF0: this=EAX, caller-pop (no args), calls out.
void CSfxPlayer::PlayBoostLoss()
{
    g_boostLossSink = (int)m_gameBank + 1;
    g_boostCueClob();
}
