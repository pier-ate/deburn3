// A short flash of colour over the whole screen, for example when the crash is over and the aftermath screen opens. There is one,
// at the head of the effects manager (CB3EffectsManager::m_flash, physics/corona.h).
#ifndef FX_SCREENFLASH_H
#define FX_SCREENFLASH_H

struct CScreenFlash
{
    float m_time;                       // +0x00 seconds since it began
    float m_duration;                   // +0x04
    int   m_mode;                       // +0x08 0 = none, 1 = white, up and down again, 2 = bluish white, fading out
    void Update();                      // 0x00188750 (this=EAX; src/world/environment.cpp)
};

#endif
