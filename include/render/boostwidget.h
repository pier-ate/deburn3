// The boost bar of the race display (vtable 0x003AB368, src/render/hudboostbar.cpp; one per player, at
// 0x003FD550 and 0x003FE6A0): up to four segments with a flame over them, and the messages that pop up above. Animate (0x4C390)
// takes the number of segments and the fill from the player's boost bar (CBoostBar in the race state +0x68C, level at +0xFC).
#ifndef RENDER_BOOSTWIDGET_H
#define RENDER_BOOSTWIDGET_H

#include "hud/hudwidget.h"
#include "core/random.h"

// One flame particle (0x20 bytes); time -9999 = unused.
struct CBoostFlameParticle
{
    float posVel[4];                       // +0x00 the place in bar sizes, then the speed (per second)
    float time;                         // +0x10 clock at its birth
    float spinScaleAlpha[3];                    // +0x14 turning speed (radians per second), scale, alpha
};

// CBoostFlames::m_barState[2]: which animation of the bar is running.
enum EBoostCue
{
    BOOSTCUE_LOST   = 1,                // a segment blinks, shatters and burns away
    BOOSTCUE_GAINED = 2                 // a segment slides in from the right and flashes
};

// The flame particles and animation state, embedded at CB3HUDBoostBar+0x20 (0x4BFC0 passes
// widget+0x20 as the flame sprite's draw context).
struct CBoostFlames
{
    CBoostFlameParticle front[20];      // +0x000
    CBoostFlameParticle back[20];       // +0x280
    float       m_clock;                // +0x500 runs on with every frame
    float       m_barLength;            // +0x504 a quarter for each segment
    float       m_fill;                 // +0x508 where the boost in the bar ends, on the same scale
    float       m_halo;                // +0x50C strength of the halo, 0..1 (rises while boost is earned)
    float       m_burnIn;                 // +0x510 how far the flame has burnt in, 0..1 (rises while boosting or while the fill runs up)
    float       m_cueTime;              // +0x514 time since the cue (m_barState[2]) began; starts at -0.5
    unsigned char m_barState[3];             // +0x518 [0] segments shown (0 in a crash event), [1] random byte, [2] EBoostCue
    bool        m_small;                // +0x51B half as wide
    float       m_lastEarned;                  // +0x51C CBoostBar::m_earned at the last update
    float       m_dueParticles;                 // +0x520 front particles that are due (16 a second)
    float       m_level;                // +0x524 only cleared
    int         m_frontIndex;                  // +0x528
    int         m_52c;                  // +0x52C written, never read

    void Reset();                       // 0x4BF10 (this=EAX)
};

// The widget's two sprite kinds: the flame strip (draw 0x4AE40), with the CBoostFlames as its draw context in CHudSprite +0x20,
// and a pop-up message (draw 0x4B4D0), with its SBoostMsg there.
struct CBoostSprite : CHudSprite
{
    void InitFlame(const CVec2 &pos, const CVec2 &pivot, const CVec4 &colour, CBoostFlames *flames);   // 0x48800 (this on the stack, pos=EDX, pivot=ECX, ret 0xC)
    void InitMessage(const CVec2 &pos, const CVec2 &pivot, CBoostFlames *flames);      // 0x4B1C0 (this=EAX, pos=EDX, pivot=ECX, flames=ESI)
};
void DrawBoostFlames(CHudSprite *spr, void *ctx);   // 0x4AE40
void DrawBoostMessage(CHudSprite *spr, void *ctx);     // 0x4B4D0
void DrawBoostSprite(const CHudSprite *spr, unsigned char shade, float alpha);   // 0x49E40 (spr=ESI, shade=AL, alpha on the stack)

// One of the widget's pop-up messages (0x28 bytes, 7 at CB3HUDBoostBar+0x570; 0x4D130). The sprite's draw context is the message itself.
struct SBoostMsg
{
    CBoostSprite *spr;                  // +0x00 its sprite (0 = not shown)
    int           text;               // +0x04 the text (a wide string)
    float         timeLeft;             // +0x08 seconds until it is gone (set to 0.85 as long as the driver keeps at it)
    float         lastTimeLeft;         // +0x0C timeLeft as UpdateBoostMessage left it in this frame, so never less than now: the message never grows
    float         y;                    // +0x10 screen y
    SBoostMsg    *next;                 // +0x14 list of the live messages (widget +0x688)
    signed char   level;                // +0x18 highest level reached (-1 = none), the number of pips
    char          _pad19[3];
    float         pipScale;                 // +0x1C size of the last pip: 2 when it is new, then down to 1
    float         starAngle;                 // +0x20 radians
    float         starFade;                 // +0x24 the star's alpha, 0 = none
};
typedef char CheckSize_SBoostMsg[sizeof(SBoostMsg) == 0x28 ? 1 : -1];

// What 0x4D130 reads of the source record of one message: the start of a CThresholdTracker (score/scorestate.h).
struct SBoostMsgSrc
{
    float       value;                  // +0x00 the value so far (metres, seconds, near misses)
    float       time;                   // +0x04 race time when it was recorded
    float       lastValue;              // +0x08 the value of the time before
    int         _pad0C;
    bool        active;                 // +0x10 the driver is still at it
    signed char levelA;                 // +0x11 the highest threshold reached now,
    signed char levelB;                 // +0x12 and the time before
    signed char count;                  // +0x13 number of thresholds
};
struct CRaceProgress;                   // game/racers.h

// The boost bar of one player. It grows by a segment with each takedown and loses one when he crashes; the widget only shows what the
// race state says, and plays the segments' coming and going.
class CB3HUDBoostBar : public CB3HUDComponent
{
public:
    virtual void Update(float dt);                                  // 0x4D800
    virtual void UpdateTransition(float t, bool fadeIn, int a, int b);       // 0x4D830

    // 0x4BFC0 (this=EBX, flags=EAX, anchor=ECX, player/showMessages/small/partner on the stack, ret 0x10)
    bool Init(int anchor, int flags, int player, bool showMessages, bool small, CB3HUDComponent *partner);
    void Animate(float dt);             // 0x4C390 (this=ESI, dt on the stack, ret 4)
    void MessagesUpdate(float dt);          // 0x4D310 (this=EAX, dt on the stack, ret 4)
    bool UpdateBoostMessage(int idx, const SBoostMsgSrc *src, float least, float dt);   // 0x4D130 (this=EDI, idx=EAX, src=EDX, least on the stack, dt=XMM3, ret 4)
    void AttachToPartner();             // 0x4D8B0 (this=ESI)
    void AttachToSelf();                // 0x4D940 (this=ESI)

    CBoostFlames m_flames;              // +0x020
    CRandom      m_rng;                 // +0x550 (seeded 0xFD462907, 0x02B9D6F8 by Init)
    CVec2        m_flamePos;            // +0x558 copy of the flame sprite's position
    CHudSprite  *m_flame;               // +0x560 moved between this widget's and the partner's pools
    bool         m_564, m_565, m_566, m_567, m_568, m_569;   // +0x564 cleared by Init, never read
    bool         m_showMessages;                // +0x56A the pop-up messages are shown (Update)
    unsigned char m_lastLevel;                // +0x56B segment count last seen (0 = none yet; cleared by Init)
    float        m_baseY;               // +0x56C
    SBoostMsg    m_msgs[7];             // +0x570 pop-up messages
    SBoostMsg   *m_msgList;             // +0x688 live messages
    const CRaceProgress *m_ref;         // +0x68C the player's race state
    CB3HUDComponent  *m_partner;             // +0x690
    float        m_slideTime;           // +0x694 (<0: no slide)
    int          m_flamePool;           // +0x698 pool the flame sprite is in
    CHudSprite  *m_partnerRoot;         // +0x69C
    CVec2        m_slidePos;            // +0x6A0
    bool         m_full;                // +0x6A8 faded fully in
};
typedef char CheckOffset_CBoostBarWidget3[offsetof(CB3HUDBoostBar, m_flame) == 0x560 && offsetof(CB3HUDBoostBar, m_baseY) == 0x56C ? 1 : -1];
typedef char CheckOffset_CBoostBarWidget2[offsetof(CB3HUDBoostBar, m_partner) == 0x690 ? 1 : -1];
typedef char CheckOffset_CBoostBarWidget[offsetof(CB3HUDBoostBar, m_full) == 0x6A8 ? 1 : -1];

#endif
