// The sky and the sun of a track (g_environment, 0x0060E040), loaded from "enviro.dat"; and the white flash over the whole
// screen (src/world/environment.cpp).
#ifndef WORLD_ENVIRONMENT_H
#define WORLD_ENVIRONMENT_H

#include "core/vec4.h"

// The sun and the light at one place of the track (0x40 bytes, array at +0xB0).
struct __declspec(align(16)) CEnvEntry
{
    CVec4 m_sunDir;                     // +0x00 xyz = the sun's direction (BlendEnvSun 0x189C40 writes cos az * cos el,
                                        // sin el, sin az * cos el; SetupFlareA 0x32DC0 projects it)
    char  m_pad10[0x30 - 0x10];
    float m_30;                         // +0x30
    char  m_pad34[0x40 - 0x34];
};

// The environment of the current track.
class CEnvironment
{
public:
    char       m_pad00[0x70];
    float      m_sunColour[3];          // +0x70 the sun flare's rgb (SetupFlareA scales it by 128)
    char       m_pad7C[0x90 - 0x7C];
    float      m_flareSize;                    // +0x90 the sun flare's size (SetupFlareA's last argument)
    char       m_pad94[0x98 - 0x94];
    int        m_sunTexA;                    // +0x98 (file offsets turned into pointers by FixupPointers)
    int        m_sunTexB;                    // +0x9C
    int        m_sunTexC;                    // +0xA0
    int        m_flareTex;                    // +0xA4
    char       m_padA8[0xB0 - 0xA8];
    CEnvEntry  m_entries[1];            // +0xB0 (0x40 bytes each; indexed by m_entry)
    char       m_pad0F0[0x130 - 0xF0];
    int        m_entry;                   // +0x130 current entry
    char       m_pad134[0x13C - 0x134];
    bool       m_hasFlare;                   // +0x13C
    char       m_pad13D[0x14C - 0x13D];
    bool       m_loaded;                   // +0x14C

    void FixupPointers();               // 0x00188880 (this=ESI)
    void SpawnSunFlare();               // 0x00189150 (this=EAX)
    void ResetLighting();               // 0x00188CF0 (this=EDI)
    void Update(float dt);              // 0x00188D70 (this=EBX, dt on the stack, ret 4)
    void SpawnFlareA();                 // 0x00188EE0 (this=EAX)
    void SpawnFlareB();                 // 0x00188F80 (this=EAX)
    void DrawEffect();                  // 0x00188E10 (this=EAX)
    void DrawEffectsAndFlare();         // 0x00189040 (this=ESI)
    void RenderBackdropTexture();                 // 0x001891F0 (this=EAX): draws the sky-gradient picture for the view
    // 0x001888F0 (this=EBX): per-frame state machine that streams and installs "enviro.dat".
    bool LoadStep();
};
// A full-screen timed fade (0x00188750 Update, called from 0x17F7E0). mode 1 = white pulse, mode 2 = fast-in cubic-out blue-white flash.
struct CScreenFade
{
    float m_time;                       // +0x00
    float m_duration;                   // +0x04
    int   m_mode;                       // +0x08 (0 = idle)
    void Update();                      // 0x00188750 (this=EAX)
};

extern CEnvironment g_environment;      // 0x0060E040

#endif
