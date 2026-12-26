// Game options (input_001, 0x20760-0x2092F): reset to defaults and apply to the video, audio and
// rumble settings. The object is CB3Game+0x7000 (0x004AE1A0); see include/input/options.h.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/oldnames.h"
#include "input/options.h"
#include "game/raceobj.h"
#include "core/rdataconst.h"            // g_k3A7ED8

#include <string.h>
#include "render/graphicsmgr.h"

typedef unsigned long DWORD;
extern "C" DWORD __stdcall XGetVideoStandard();
extern "C" DWORD __stdcall XGetVideoFlags();
#define XC_VIDEO_STANDARD_PAL_I     3
#define XC_VIDEO_FLAGS_PAL_60Hz     0x00000040

// FUNCTION: 0x00020760
void CGameOptions::Reset()
{
    if (XGetVideoStandard() == XC_VIDEO_STANDARD_PAL_I)
        g_pal50Hz = !((unsigned char)XGetVideoFlags() & XC_VIDEO_FLAGS_PAL_60Hz);
    else
        g_pal50Hz = false;
    g_45B9B8 = 0;
    screenX = 0;
    screenY = 0;
    m_33 = 0;
    musicVolume = 90;
    sfxVolume = 90;
    m_36 = 90;
    m_37 = 0;
    m_38 = 0;
    stereo = true;
    m_3a = true;
    m_3b = true;
    m_3c = 0;
    m_3d = true;
    m_3e = true;
    m_3f = 0;
    g_language = 1;
    g_language = GetGameLanguage();
    UpdateNumberSeparators();
    memset(m_00, 0x0F, sizeof(m_00));
    for (int p = 0; p < 4; p++)
        rumble[p] = true;
}

// FUNCTION: 0x00020800
void CGameOptions::Apply()
{
    g_viewModeA = m_3d ? 2 : 5;
    g_viewModeB = m_3e ? 2 : 5;
    float y = screenY * -0.0075f;
    float x = screenX * 0.0075f;
    g_graphicsManager.m_screenOffset.x = x;
    g_graphicsManager.m_screenOffset.y = y;
    ApplySound();
}

// FUNCTION: 0x00020860
void CGameOptions::ApplySound()
{
    g_soundMgr.SetSfxVolume(musicVolume * g_k3A7ED8);
    g_sfxVolume = sfxVolume * g_k3A7ED8;
    g_sfxVolume2 = g_sfxVolume;
    g_sfxLevelA = g_sfxScaleA * g_sfxVolume;
    g_sfxLevelB = g_sfxScaleB * g_sfxVolume;
    if (stereo) {
        g_soundMono = false;
        if (g_sfxAltMixer)
            g_sfxMixFlagsB &= ~2;
        else
            g_sfxMixFlagsA &= ~8;
    } else {
        g_soundMono = true;
        if (g_sfxAltMixer)
            g_sfxMixFlagsB |= 2;
        else
            g_sfxMixFlagsA |= 8;
    }
    // A down-counter loop: the game's copy is not unrolled (a plain `i < 4` loop is).
    int n = 4;
    for (int i = 0; n; n--, i++)
        g_game.input.rumbleOn[i] = rumble[i] != 0;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
char g_45B9B8;                                           // 0x0045B9B8
// ==== end of data ====
