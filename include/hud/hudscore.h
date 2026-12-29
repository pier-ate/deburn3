// The score display (vtable 0x3AB380; src/hud/hudscore.cpp; instances 0x3FDC00 and 0x3FED50): the counter with its bar at
// the top and the message line below it. Its update first picks the message (0x57040), then redraws the counter (0x585B0).
#ifndef HUD_HUDSCORE_H
#define HUD_HUDSCORE_H

#include "hud/hudwidget.h"

class CB3HUDScore : public CB3HUDComponent
{
public:
    virtual void Update(float dt);              // 0x00058380

    void UpdateScoreObject(float dt);                     // 0x000585B0 (this=ESI, dt on the stack, ret 4)

    // 0x00056DB0 (ps2 name CB3HUDScore::Prepare): the widget's set-up. this=ESI, flags=EAX,
    // anchor=ECX, mask=EDX, player on the stack (ret 4).
    bool Prepare(int anchor, int flags, int player, int mask);

    int          m_scoreLabel, m_scoreText, m_scoreBar;    // +0x20 the counter's sprites (CHudSprite *), 0 while it is hidden
    // From here to m_messagePool the message line, one CBarEntry (below): UpdateSmallMessage hands &m_messageText on as such.
    int          m_messageText;            // +0x2C
    struct CGt2dFrame *m_node;             // +0x30
    char         m_pad34[0xB4 - 0x34];
    float        m_messageUntil;                  // +0xB4
    char         m_padB8[0xC0 - 0xB8];
    int          m_c0;                  // +0xC0 no reader found
    short        m_messagePool;                  // +0xC4
    char         m_padC6[2];
    struct CRacer *m_racer;             // +0xC8
    struct CRaceProgress *m_progress;   // +0xCC
    int          m_playerIdx;           // +0xD0 the local player (CB3HUDComponent::m_player is a char at +0x1C)
    int          m_shownTakedowns, m_lastSplit;            // +0xD4 the takedowns and the gates passed at the last look for a message
    int          m_heldPoints[2];             // +0xDC two amounts that the counter does not show yet (SetHeldPoints)
    int          m_heldTotal;               // +0xE4 their sum
    wchar_t      m_scoreDigits[16];             // +0xE8 the counter as text
    int          m_shownPoints, m_targetPoints;          // +0x108
    float        m_scoreTimeLeft;                 // +0x110 seconds the counter stays on the screen, below 0 = hidden
    float        m_lastTakedownDelay;                 // +0x114 split-screen Road Rage: seconds until "one more takedown to win", -1 = said
    float        m_finishCountdown;                 // +0x118 online: seconds until the way back to the lobby
    bool         m_messageShown[5];              // +0x11C [3] heavy damage, [4] how to boost; the others are only cleared
    bool         m_beginnerEvent;               // +0x121 the event is one for beginners (IsBeginnerEvent), not a bonus event
    char         m_pad122[2];
    float        m_boostPromptDelay;                 // +0x124 seconds until the player is told how to boost
    char         m_pad128[0x130 - 0x128];
    float        m_nextDistance;                 // +0x130 online Road Rage: the miles or km to go that are told next, -5 = not worked out yet
    int          m_racersLeft;                 // +0x134 online Road Rage: how many of the blue team are left
    int          m_138;                 // +0x138 no reader found
    short        m_13c;                 // +0x13C no reader found
    // From Prepare's `mask`: its bit 0x10 clears m_on, the bits 1, 2, 4 and 8 set the four behind it.
    bool         m_on;                  // +0x13E the counter may appear (SetHeldPoints); the message line then stands 55 lower
    bool         m_13f;                 // +0x13F no reader found
    bool         m_showFinalLap;                 // +0x140
    bool         m_showGaps;                 // +0x141 the seconds behind or ahead at a gate
    bool         m_142;                 // +0x142 no reader found
};

// The message line: its text and where it is on its way over the screen (PlaceBarGauge).
struct CBarGauge
{
    int         text;                   // +0x00 the text's sprite (CHudSprite *), 0 while there is none
    CHudSprite *sprite;                 // +0x04 the node that it hangs from, which is what moves
    unsigned short string[0x40];        // +0x08 the message shown
    float       endTime;                // +0x88 race time at which it ends
    float       slide;                  // +0x8C seconds left, from 5 down to 0
};

// The same with what is needed to make its sprite and give it back.
struct CBarEntry : CBarGauge
{
    int   savedText;                         // +0x90 copy of the text sprite's first word, no reader found
    int   pad94;                        // +0x94
    short layer;                        // +0x98 the pool that the text's sprite comes from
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
