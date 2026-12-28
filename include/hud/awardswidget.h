// Takedown counter widget (vtable 0x3AB344; src/hud/awards.cpp). Static instances at 0x3FDE70
// (player 0) and 0x3FEEE8 (player 1).
// Shows "TAKEDOWNS" and the racer's count (progress+0x68); with m_icons set (it never is) it also shows
// the next medal ("<medal> AWARDED AT <n>"), pulsing when a medal is reached.
// Also here: the empty widget at 0x3FE460 (vtable 0x3AB2FC).
#ifndef HUD_AWARDSWIDGET_H
#define HUD_AWARDSWIDGET_H

#include "hud/hudwidget.h"

// The award fields of CRaceProgress (game/racers.h).
struct CAwardProgress
{
    char  pad00[0x0C];
    float time;                         // 0x0C
    char  pad10[0x68 - 0x10];
    int   awards;                       // 0x68 takedowns
    char  pad6C[0x74 - 0x6C];
    int   level;                        // 0x74 the medal reached so far (EMedal: 0 bronze, 1 silver, 2 gold, 4 none)
    char  pad78[0x80 - 0x78];
    int  *thresholds;                   // 0x80 takedowns needed for each medal
};

class CB3HUDTakedowns : public CB3HUDComponent
{
public:
    virtual void Update(float dt);      // 0x00059F80

    bool Init(int player, int anchor, int flags, bool alt);    // 0x00059D20
    void Refresh();                     // 0x0005A010 (this on the stack, ret 4)

    CHudSprite     *m_label;            // 0x20
    CHudSprite     *m_count;            // 0x24
    CHudSprite     *m_next;             // 0x28 (m_icons only)
    CHudSprite     *m_nextCount;        // 0x2C (m_icons only)
    CHudSprite     *m_bar;              // 0x30
    CAwardProgress *m_progress;         // 0x34
    int             m_shownAwards;      // 0x38
    int            *m_shownThresholds;  // 0x3C
    float           m_pulse;            // 0x40
    wchar_t         m_countText[8];     // 0x44
    wchar_t         m_nextText[32];     // 0x54
    bool            m_icons;            // 0x94
    bool            m_alt;              // 0x95
    char            pad96[2];
    int             m_shownLevel;       // 0x98
};

// The empty widget at 0x3FE460 (vtable 0x3AB2FC: base Update, UpdateTransition, Slot2).
class CBlankWidget : public CB3HUDComponent
{
public:
    bool Init(int anchor, int flags, int player);   // 0x0005A390

    char  pad20[0x50 - 0x20];
    int   m_50;                         // 0x50 no reader found
    struct CTexture *m_texture;         // 0x54 g_lobbyIconsTexture
};

#include "frontend/fetextures.h"        // g_lobbyIconsTexture
extern const int g_awardNames[3];       // 0x00389B30 text ids of the medals (awards.cpp)
extern char  g_awardedAt[];             // 0x003AB3E8 " AWARDED AT " (.rdata)
void Draw2DTextOutlineB(CHudSprite *spr, void *ctx);   // 0x001C5330 (via 0x3A7B88)
extern HudDrawFn g_hudFontTextDraw;     // 0x003A7B88


#endif
