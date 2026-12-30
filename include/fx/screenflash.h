// A short flash of colour over the whole screen, for example when the crash is over and the aftermath screen opens. There is one,
// at the head of the effects manager (CB3EffectsManager::m_flash, fx/effectsmanager.h).
#ifndef FX_SCREENFLASH_H
#define FX_SCREENFLASH_H

struct CScreenFlash
{
    float m_time;                       // +0x00 seconds since it began
    float m_duration;                   // +0x04
    int   m_mode;                       // +0x08 FLASH_
    enum { FLASH_NONE = 0, FLASH_WHITE = 1, FLASH_BLUISH = 2 };     // white goes up and down again, bluish white fades out
    void Update();                      // 0x00188750 (this=EAX; src/world/environment.cpp)
};

#endif
