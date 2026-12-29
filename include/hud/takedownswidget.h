// Takedown counter widget (vtable 0x3AB344; src/hud/takedowns.cpp). Static instances at 0x3FDE70
// (player 0) and 0x3FEEE8 (player 1).
// Shows "TAKEDOWNS" and the racer's count (progress+0x68); with m_showNext set (it never is) it also shows
// the next medal ("<medal> AWARDED AT <n>"), pulsing when a medal is reached.
// Also here: the empty widget at 0x3FE460 (vtable 0x3AB2FC).
#ifndef HUD_TAKEDOWNSWIDGET_H
#define HUD_TAKEDOWNSWIDGET_H

#include "hud/hudwidget.h"

struct CRaceProgress;                   // game/racers.h

class CB3HUDTakedowns : public CB3HUDComponent
{
public:
    virtual void Update(float dt);      // 0x00059F80

    bool Init(int player, int anchor, int flags, bool alt);    // 0x00059D20
    void Refresh();                     // 0x0005A010 (this on the stack, ret 4)

    CHudSprite     *m_label;            // 0x20
    CHudSprite     *m_count;            // 0x24
    CHudSprite     *m_next;             // 0x28 (m_showNext only)
    CHudSprite     *m_nextCount;        // 0x2C (m_showNext only)
    CHudSprite     *m_bar;              // 0x30
    CRaceProgress  *m_progress;         // 0x34
    int             m_shownAwards;      // 0x38 the count on the screen
    const int      *m_shownThresholds;  // 0x3C the race's three medal targets (takedownTargets) as last seen, 0 = none
    float           m_pulse;            // 0x40 seconds left for the line of the next medal to shrink
    wchar_t         m_countText[8];     // 0x44
    wchar_t         m_nextText[32];     // 0x54
    bool            m_showNext;            // 0x94
    bool            m_alt;              // 0x95 no effect: both choices show the same count; all callers pass false
    char            pad96[2];
    int             m_shownLevel;       // 0x98 the medal reached (MEDAL_) as last seen, m_showNext only
};

// The empty widget at 0x3FE460 (vtable 0x3AB2FC: all three virtuals are those of CB3HUDComponent). The online layouts set it up in the
// lower right corner (hudmanager.cpp), but it makes no sprite, so nothing is seen of it.
class CBlankWidget : public CB3HUDComponent
{
public:
    bool Init(int anchor, int flags, int player);   // 0x0005A390

    char  pad20[0x50 - 0x20];
    int   m_50;                         // 0x50 no reader found
    struct CTexture *m_texture;         // 0x54 g_lobbyIconsTexture
};

#include "frontend/fetextures.h"        // g_lobbyIconsTexture
extern const int g_awardNames[3];       // 0x00389B30 text ids of the medals (takedowns.cpp)
extern char  g_awardedAt[];             // 0x003AB3E8 " AWARDED AT " (.rdata)
void Draw2DTextOutlineB(CHudSprite *spr, void *ctx);   // 0x001C5330 (via 0x3A7B88)
extern HudDrawFn g_hudFontTextDraw;     // 0x003A7B88


#endif
