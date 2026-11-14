// The track environment object (g_environment, 0x0060E040; world/environment, 0x188750-0x189D50;
// loads "enviro.dat"). Placeholder names; only the fields the decompiled functions touch.
#ifndef WORLD_ENVIRONMENT_H
#define WORLD_ENVIRONMENT_H

#include "core/vec4.h"

// A time-of-day entry of the environment (0x40 bytes, array at +0xB0).
struct __declspec(align(16)) CEnvEntry
{
    CVec4 m_sunDir;                     // +0x00 xyz = the sun's direction (BlendEnvSun 0x189C40 writes cos az * cos el,
                                        // sin el, sin az * cos el; SetupFlareA 0x32DC0 projects it). esc656: was m_color
    char  m_pad10[0x30 - 0x10];
    float m_30;                         // +0x30
    char  m_pad34[0x40 - 0x34];
};

class CEnvironment
{
public:
    char       m_pad00[0x70];
    float      m_sunColour[3];          // +0x70 the sun flare's rgb (SetupFlareA scales it by 128). esc656: was m_sunDir
    char       m_pad7C[0x90 - 0x7C];
    float      m_90;                    // +0x90 the sun flare's size (SetupFlareA's last argument; esc230: float)
    char       m_pad94[0x98 - 0x94];
    int        m_98;                    // +0x98 (file offsets turned into pointers by FixupPointers)
    int        m_9C;                    // +0x9C
    int        m_A0;                    // +0xA0
    int        m_A4;                    // +0xA4
    char       m_padA8[0xB0 - 0xA8];
    CEnvEntry  m_entries[1];            // +0xB0 (0x40 bytes each; indexed by m_130)
    char       m_pad0F0[0x130 - 0xF0];
    int        m_130;                   // +0x130 current entry
    char       m_pad134[0x13C - 0x134];
    bool       m_13C;                   // +0x13C
    char       m_pad13D[0x14C - 0x13D];
    bool       m_14C;                   // +0x14C

    void FixupPointers();               // 0x00188880 (this=ESI)
    void SpawnSunFlare();               // 0x00189150 (this=EAX)
    void ResetLighting();               // 0x00188CF0 (this=EDI)
    void Update(float dt);              // 0x00188D70 (this=EBX, dt on the stack, ret 4)
    void SpawnFlareA();                 // 0x00188EE0 (this=EAX)
    void SpawnFlareB();                 // 0x00188F80 (this=EAX)
    void DrawEffect();                  // 0x00188E10 (this=EAX)
    void DrawEffectsAndFlare();         // 0x00189040 (this=ESI; placeholder name)
    void PrepareView();                 // 0x001891F0 (this=EAX; placeholder name): draws the sky-gradient picture for the view
    // 0x001888F0 (this=EBX): per-frame state machine that streams and installs "enviro.dat".
    bool LoadStep();
};
// A full-screen timed fade (0x00188750 Update; placeholder name; caller 0x17F7E0 passes a screen
// effect object). mode 1 = white pulse, mode 2 = fast-in cubic-out blue-white flash.
struct CScreenFade
{
    float m_time;                       // +0x00
    float m_duration;                   // +0x04
    int   m_mode;                       // +0x08 (0 = idle)
    void Update();                      // 0x00188750 (this=EAX)
};

extern CEnvironment g_environment;      // 0x0060E040

#endif
