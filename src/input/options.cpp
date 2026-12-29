// The player's options (CGameOptions): reset to defaults and apply to the video, audio and
// rumble settings. The object is CB3Game+0x7000 (0x004AE1A0); see include/input/options.h.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "input/options.h"
#include "game/b3game.h"
#include "core/rdataconst.h"

#include <string.h>
#include "render/graphicsmgr.h"

typedef unsigned long DWORD;
extern "C" DWORD __stdcall XGetVideoStandard();
extern "C" DWORD __stdcall XGetVideoFlags();
#define XC_VIDEO_STANDARD_PAL_I     3
#define XC_VIDEO_FLAGS_PAL_60Hz     0x00000040

// FUNCTION: 0x00020760
// The defaults, at the start of the program (CB3Game::Init); also finds out the console's picture standard and language. Changes
// nothing that can be seen or heard yet: that is Apply.
void CGameOptions::Reset()
{
    if (XGetVideoStandard() == XC_VIDEO_STANDARD_PAL_I)
        g_pal50Hz = !((unsigned char)XGetVideoFlags() & XC_VIDEO_FLAGS_PAL_60Hz);
    else
        g_pal50Hz = false;
    g_progressiveScan = 0;
    screenX = 0;
    screenY = 0;
    m_33 = 0;
    sfxVolume = 90;
    musicVolume = 90;
    unusedVolume = 90;
    songNumber = 0;
    m_38 = 0;
    djOn = true;
    playAtRandom = true;
    takedownCamera = true;
    autoImpactTime = 0;
    chaseView1 = true;
    chaseView2 = true;
    autosave = 0;
    g_language = 1;
    g_language = GetGameLanguage();
    UpdateNumberSeparators();
    memset(songFlags, 0x0F, sizeof(songFlags));
    for (int p = 0; p < 4; p++)
        rumble[p] = true;
}

// FUNCTION: 0x00020800
// The cameras, the place of the picture on the screen, and what ApplySound sets.
void CGameOptions::Apply()
{
    g_viewModePlayer1 = chaseView1 ? 2 : 5;           // CAMVIEW_BEHIND or CAMVIEW_BUMPER (race/playerflow.h)
    g_viewModePlayer2 = chaseView2 ? 2 : 5;
    float y = screenY * -0.0075f;
    float x = screenX * 0.0075f;
    g_graphicsManager.m_screenOffset.x = x;
    g_graphicsManager.m_screenOffset.y = y;
    ApplySound();
}

// FUNCTION: 0x00020860
// The volumes, the rumble switches and the DJ: without him the songs follow each other without a break (the bits 2 SONGF_GO_ON and
// 8 MUSICF_GO_ON; which of the two depends on the way the player reads its songs).
void CGameOptions::ApplySound()
{
    g_soundMgr.SetSfxVolume(sfxVolume * kHundredth);
    g_musicPlayerVolume = musicVolume * kHundredth;
    g_musicStreamVolume = g_musicPlayerVolume;
    g_djLineVolume = g_djVolumeScale * g_musicPlayerVolume;
    g_identVolume = g_identVolumeScale * g_musicPlayerVolume;
    if (djOn) {
        g_djOff = false;
        if (g_musicUsesStreamObj)
            g_musicSongFlags &= ~2;
        else
            g_musicStreamFlags &= ~8;
    } else {
        g_djOff = true;
        if (g_musicUsesStreamObj)
            g_musicSongFlags |= 2;
        else
            g_musicStreamFlags |= 8;
    }
    // The loop must count down.
    int n = 4;
    for (int i = 0; n; n--, i++)
        g_game.input.rumbleOn[i] = rumble[i] != 0;
}

// ==== data this file owns (values and order from the XBE) ====
char g_progressiveScan;                                           // 0x0045B9B8
// ==== end of data ====
