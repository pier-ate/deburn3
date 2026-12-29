// The score display (vtable 0x3AB380; src/hud/hudscore.cpp; instances 0x3FDC00 and 0x3FED50): the counter with its bar at
// the top and the message line below it. Its update first picks the message (0x57040), then redraws the counter (0x585B0).
#ifndef HUD_BARWIDGET_H
#define HUD_BARWIDGET_H

#include "hud/hudwidget.h"

class CB3HUDScore : public CB3HUDComponent
{
public:
    virtual void Update(float dt);              // 0x00058380

    void UpdateScoreObject(float dt);                     // 0x000585B0 (this=ESI, dt on the stack, ret 4)

    // 0x00056DB0 (ps2 name CB3HUDScore::Prepare): the widget's set-up. this=ESI, flags=EAX,
    // anchor=ECX, mask=EDX, player on the stack (ret 4).
    bool Prepare(int anchor, int flags, int player, int mask);

    int          m_scoreLabel, m_scoreText, m_scoreBar, m_messageText;    // +0x20
    struct CGt2dFrame *m_node;             // +0x30
    char         m_pad34[0xB4 - 0x34];
    float        m_messageUntil;                  // +0xB4
    char         m_padB8[0xC0 - 0xB8];
    int          m_c0;                  // +0xC0 no reader found
    short        m_messagePool;                  // +0xC4 the pool id
    char         m_padC6[2];
    struct CRacer *m_racer;             // +0xC8
    struct CRaceProgress *m_progress;   // +0xCC
    int          m_playerIdx;           // +0xD0 the local player (CB3HUDComponent::m_player is a char at +0x1C)
    int          m_shownTakedowns, m_lastSplit;            // +0xD4
    int          m_heldPoints[2];             // +0xDC two amounts that the counter does not show yet (SetHeldPoints)
    int          m_heldTotal;               // +0xE4 their sum
    wchar_t      m_scoreDigits[16];             // +0xE8 the counter as text
    int          m_shownPoints, m_targetPoints;          // +0x108
    float        m_scoreTimeLeft;                 // +0x110 seconds the counter stays on the screen, below 0 = hidden
    float        m_lastTakedownDelay;                 // +0x114
    float        m_finishCountdown;                 // +0x118
    bool         m_messageShown[5];              // +0x11C
    bool         m_bonus;               // +0x121 (bonus event)
    char         m_pad122[2];
    float        m_boostPromptDelay;                 // +0x124
    char         m_pad128[0x130 - 0x128];
    float        m_nextDistance;                 // +0x130
    int          m_racersLeft;                 // +0x134
    int          m_138;                 // +0x138 no reader found
    short        m_13c;                 // +0x13C no reader found
    bool         m_on;                  // +0x13E
    bool         m_13f;                 // +0x13F no reader found
    bool         m_showFinalLap;                 // +0x140
    bool         m_showGaps;                 // +0x141
    bool         m_142;                 // +0x142 no reader found
};

// The sprite holder of a bar gauge (0x583B0 reads its slide time at +0x8C and moves the sprite at +4).
struct CBarGauge
{
    int         text;                   // +0x00
    CHudSprite *sprite;                 // +0x04
    unsigned short string[0x40];        // +0x08 the message shown
    float       endTime;                // +0x88 race time at which it ends
    float       slide;                  // +0x8C
};

// A text bar entry kept by the HUD bar code (0x57FA0, this=EBX): the gauge with the first sprite word at +0x90 and the
// pool layer at +0x98. `text` is the text sprite (CHudSprite *) and `sprite` the root it hangs from.
struct CBarEntry : CBarGauge
{
    int   savedText;                         // +0x90 copy of the text sprite's first word
    int   pad94;                        // +0x94
    short layer;                        // +0x98 pool layer
};

// 0x00057FA0 (entry=EBX, text=EAX, owner/type/dt/hold on the stack, ret 0x10). `type` is an AWARDKIND_ (audio/sfxplayer.h): 1 plain
// text, 9 red and 10-12 gold prompt text, 24 one plain line, or a text box when the text is too long for `string`.
void __stdcall ShowBarEntry(const unsigned short *text, CBarEntry *e, class CB3HUDScore *owner, int type, float dt, bool hold);

// 0x000584F0: store a held-back amount in slot `idx` and keep the counter on the screen (value=ECX, idx=EDX,
// widget on the stack, ret 4).
void __fastcall SetHeldPoints(int idx, int value, CB3HUDScore *w);

// 0x000583B0: move the gauge's sprite to its slide position (gauge=EAX, widget=ECX).
void PlaceBarGauge(CBarGauge *g, CB3HUDScore *w);

// 0x00057040: the widget and dt on the stack (ret 8).
void __stdcall UpdateSmallMessage(CB3HUDScore *widget, float dt);

#endif
