// Award counter widget (vtable 0x3AB344, V073), src/hud/awards.cpp. Static instances at 0x3FDE70
// (player 0) and 0x3FEEE8 (player 1), set up by the HUD manager (0x52EB5, 0x53252, 0x532B4).
// Shows a label and the racer's award count (progress+0x68), pulsing when an award is added;
// with m_icons set it also shows the next award ("<name> AWARDED AT <n>").
// The same TU holds the set-up of the empty widget at 0x3FE460 (vtable 0x3AB2FC).
#ifndef HUD_AWARDSWIDGET_H
#define HUD_AWARDSWIDGET_H

#include "hud/hudwidget.h"

// The award fields of CRaceProgress (MERGE ITEM: include/game/racers.h, not owned).
struct CAwardProgress
{
    char  pad00[0x0C];
    float time;                         // 0x0C
    char  pad10[0x68 - 0x10];
    int   awards;                       // 0x68 award count shown
    char  pad6C[0x74 - 0x6C];
    int   level;                        // 0x74 award level (0..4; 2 and 4 are the last)
    char  pad78[0x80 - 0x78];
    int  *thresholds;                   // 0x80 award count needed per level
};

class CAwardsWidget : public CHudWidget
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

// The empty widget at 0x3FE460 (vtable 0x3AB2FC: base Update, SetFade, Slot2).
class CBlankWidget : public CHudWidget
{
public:
    bool Init(int anchor, int flags, int player);   // 0x0005A390

    char  pad20[0x50 - 0x20];
    int   m_50;                         // 0x50
    int   m_54;                         // 0x54 (copied from 0x46469C)
};

extern int   g_46469C;                  // 0x0046469C
extern bool  g_hudWideBar;              // 0x004D617F (bar 64 wide and label 0x7E6)
extern int   g_awardNames[];            // 0x00389B30 text ids of the award levels
extern char  g_awardedAt[];             // 0x003AB3E8 " AWARDED AT " (.rdata)
void HudDrawFontText(CHudSprite *spr, void *ctx);   // 0x001C5330 (via 0x3A7B88)
extern HudDrawFn g_hudFontTextDraw;     // 0x003A7B88

// cg1/wstring.h's WStrCpy (out-of-line copy 0x001B2DF0, dst=EAX, src=ECX) returns the end of the
// copy (0x5A225 writes the minus sign through it). cg1/wstring.h now returns UTF16* (esc4); this
// alias stays until awards.cpp 0x5A010 is reworked against the real WStrCpy (its harness stand-in
// is hud_text_standins.h).
wchar_t *WStrCpyEnd(wchar_t *dst, const wchar_t *src);

#endif
