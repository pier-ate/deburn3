// The widget of vtable 0x3AB3C8 (static instance at 0x3FDFF0, code 0x58AD0-0x59837, hud_013).
// Placeholder name; only Init (this=ESI, no arguments) is known from the HUD manager (0x52CE7).
#ifndef HUD_HUD013WIDGET_H
#define HUD_HUD013WIDGET_H

#include "hud/hudwidget.h"

class CB3HUDScoreList : public CB3HUDComponent
{
public:
    virtual void Update(float dt);
    void Init();                        // 0x00058AD0 (this=ESI)

    CHudSprite *m_sprites[12];          // 0x020 sprites of the first pool (the last one is the title text)
    int         m_50[5];                // 0x050 zeroed by Init
    CHudSprite *m_bars[127];            // 0x064 one bar per unfinished racer (+ the title bar)
    bool        m_ready;                // 0x260
    char        pad261[3];
    int         m_anchor0;              // 0x264 (static data, 0x3FDFF0 + 0x264)
    int         m_flags0;               // 0x268
    int         m_poolNext;             // 0x26C m_poolId + 1
    int         m_poolBase;             // 0x270 m_poolId
};
typedef char CheckSize_CHudWidget3AB3C8[sizeof(CB3HUDScoreList) == 0x274 ? 1 : -1];

#endif
