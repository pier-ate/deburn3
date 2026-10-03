// The in-race award/"strike-out" widget (vtable 0x3AB38C, V079; src/hud/strikeout.cpp, 0x54610-0x57040)
// and the timed texture holder embedded in it at +0x40. Placeholder names.
#ifndef HUD_STRIKEOUT_H
#define HUD_STRIKEOUT_H

#include "hud/hudwidget.h"
#include "frontend/feheap.h"
#include "score/combo.h"

// One row of the award table at 0x38915C (rows 1..0xCE of 4 bytes, indexed by row; row 0 unused): the award message id the row
// is for, and the kind of award (3, 4, 0xA, 0xB, 0xC are the ones the widget shows).
struct SAwardRow
{
    unsigned char award;                // +0
    unsigned char kind;                 // +1
    unsigned char m_02;
    unsigned char m_03;
};
enum { NUM_AWARD_ROWS = 0xCE };
extern const SAwardRow g_awardRows[NUM_AWARD_ROWS + 1];   // 0x0038915C

struct CStrikeCar
{
    char pad000[0x18FA];
    bool m_18fa;                        // +0x18FA
};

// A racer's progress record seen through the offsets this widget reads (the CRaceProgress
// of include/game/racers.h; its scoring combo is at +0x124).
struct CStrikeProgress
{
    char        pad000[0xC8];
    CStrikeCar *car;                    // +0xC8
    char        pad0CC[0x124 - 0xCC];
    char        combo[0x506 - 0x124];   // +0x124 CScoreCombo (see Combo())
    bool        m_506;                  // +0x506
    char        pad507[0x5BF - 0x507];
    bool        m_5bf;                  // +0x5BF

    CScoreCombo *Combo() { return (CScoreCombo *)combo; }
};

// A texture holder that plays through three timed stages, calling the stage callbacks stored at
// +0x158..+0x160 (each takes the holder, cdecl, and returns true while still running).
struct CStrikeIcon
{
    CFeTexDict *dict;                   // +0x00
    int         layerA;                 // +0x04
    int         layerB;                 // +0x08
    void       *tex0;                   // +0x0C
    void       *tex2;                   // +0x10 (layerB)
    void       *tex1;                   // +0x14
    char        pad018[0x14C - 0x18];
    int         state;                  // +0x14C 0..2 stages, 3 = done
    float       time;                   // +0x150
    float       duration;               // +0x154
    bool      (*stage[3])(CStrikeIcon *);   // +0x158

    int  IsDone();                      // 0x00054610 (this=EAX, returns int)
    void Free();                        // 0x000561A0 (this=ESI)
    void Advance(float dt);             // 0x00056120 (this=EAX, dt=XMM0)
};
bool StrikeIconRunning(CStrikeIcon *icon);              // 0x00056550 (stage callback, cdecl)

class CStrikeWidget : public CHudWidget
{
public:
    virtual void Update(float dt);                                          // 0x00054B20
    virtual void SetFade(float t, bool fadeIn, int a, int b);               // 0x00054C30
    virtual void Slot2(bool on, int state, int prevState);                  // 0x00054C60

    void                Tick(float dt);             // 0x00054B50 (this=EAX, dt on the stack, ret 4)
    const SAwardRow    *FindAward();                // 0x00054BF0 (this=EAX)
    void                Refresh();                  // 0x00054700 (this=EDI, not decompiled)

    int            m_player;            // +0x20
    CStrikeProgress *m_progress;        // +0x24
    char           m_pad28[0x34 - 0x28];
    float          m_timer;             // +0x34
    int            m_award;             // +0x38 the award message last posted
    char           m_pad3C[0x40 - 0x3C];
    CStrikeIcon    m_icon;              // +0x40
};

#endif
