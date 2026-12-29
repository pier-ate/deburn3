// The team list of the online Road Rage: the cars of the blue team, up to five, with names and distances
// (vtable 0x3AB3C8, static instance at 0x3FDFF0, code 0x58AD0-0x59837, src/hud/scorelist.cpp).
#ifndef HUD_SCORELIST_H
#define HUD_SCORELIST_H

#include "hud/hudwidget.h"

class CB3HUDScoreList : public CB3HUDComponent
{
public:
    virtual void Update(float dt);
    void Init();                        // 0x00058AD0 (this=ESI)

    // One row per car of the blue team: name [2 * row], distance text [2 * row + 1] or, in its place, an icon (the other one is null).
    CHudSprite *m_sprites[12];          // 0x020 the texts; behind the last row the title
    CHudSprite *m_icons[5];             // 0x050 the skull of a car that is out, else 0
    CHudSprite *m_bars[7];              // 0x064 one bar per row, and at [number of racers] the title's
    UTF16       m_distances[5][32];     // 0x080
    UTF16       m_names[5][16];         // 0x1C0 shortened to fit left of the distance
    bool        m_ready;                // 0x260 Init has run (no reader found)
    char        pad261[3];
    int         m_anchor0;              // 0x264 for Init, which runs only when the teams are known: set by the HUD manager before
    int         m_flags0;               // 0x268
    int         m_poolNext;             // 0x26C m_poolId + 1: texts and icons, drawn over
    int         m_poolBase;             // 0x270 m_poolId: the bars
};
typedef char CheckSize_CHudWidget3AB3C8[sizeof(CB3HUDScoreList) == 0x274 ? 1 : -1];

#endif
