// The big award messages of a race: the widget that picks the award to show (CB3HUDPrimaryMessage, vtable 0x3AB38C;
// src/hud/primarymessage.cpp), and the message itself, embedded in it at +0x40, with title, icon and points
// (CB3HUDPrimaryMessageHandler; src/hud/awardmessage.cpp). "Strike" and "pip" in the names below mean this title and its icon.
#ifndef HUD_AWARDMESSAGE_H
#define HUD_AWARDMESSAGE_H

#include "hud/hudwidget.h"
#include "frontend/feheap.h"
#include "score/combo.h"

// One row of the award table at 0x38915C (rows 1..0xCE of 4 bytes, indexed by row; row 0 unused): the award message id the row
// is for, the kind of award (hud/primarymessage.cpp lists them) and the id of its text.
struct SAwardRow
{
    unsigned char award;                // +0
    unsigned char kind;                 // +1 AWARDKIND_
    unsigned char textLow;
    unsigned char textHigh;
};
enum { NUM_AWARD_ROWS = 0xCE };
extern const SAwardRow g_awardRowTab[NUM_AWARD_ROWS];     // 0x00389160
#define g_awardRows (g_awardRowTab - 1)                 // the lookup counts from 1

// The sprite of the points: what AwardScoreDraw needs for the white copy that it adds over the digits.
struct CAwardText
{
    char  pad00[0x2C];
    float flash;                        // +0x2C strength of the white copy, 0 = none
    float scale;                        // +0x30 its size, 1 = that of the digits
};

// The fields of the title's and the icon's sprite (a node from CFeSpritePool::Alloc) that the award stages touch. For the title
// they lie over CPromptTextView, for the icon over CAwardIcon.
struct CAwardSprite
{
    CVec2        pos;                   // +0x00
    CVec2        size;                  // +0x08
    CVec4        colour;                // +0x10
    float        m_pad20, time, m_pad28;      // +0x20; time = the icon's CAwardIcon::time
    float        progress;                 // +0x2C the title's CPromptTextView::progress, the angle while it spins in, else 0 to 1
    char         m_pad30;                  // +0x30
    unsigned char type;                 // +0x31 the title's PROMPTTYPE_ (3 = dissolving)
    unsigned char whiteness;                 // +0x32 of the title: 0 its own colours, 255 white
    char         pad33[0x3C - 0x33];
    HudDrawFn    draw;                  // +0x3C
};
void PromptDrawDissolving(CHudSprite *spr, void *ctx);      // 0x0005C380 (draw callback, cdecl)

// The two draw callbacks of an award's icon. The names say nothing about distance:
void DrawAwardIconRow(CHudSprite *spr, void *ctx);     // 0x00055150 (cdecl) a row of icons
void DrawAwardIconTrail(CHudSprite *spr, void *ctx);      // 0x00054D90 (cdecl) one icon, which comes in with a trail
// Their ctx: the sprite's block from +0x20 on, the same fields as in CAwardIcon.
struct CAwardIconCtx
{
    class CGtTexture *tex;               // +0x00 (C2DTexture)
    float        time;                  // +0x04
    int          count;                 // +0x08
    bool         struckOut;                  // +0x0C (DrawAwardIconTrail: draw "HUD_Strikeout" over the icon)
};
// The sprite of an award's icon: `count` icons in a row, or with 0 one icon with a trail. `time` drives how it comes in. It is not in
// seconds: while the title spins in it goes from 0 to 1 in 1.5 s, and in a message that slides in it is 1 from the start.
struct CAwardIcon
{
    CVec2        pos;                   // +0x00
    CVec2        size;                  // +0x08
    CVec4        colour;                // +0x10
    class CGtTexture *texture;           // +0x20
    float        time;                  // +0x24
    int          count;                 // +0x28
    bool         struckOut;                  // +0x2C
    char         pad2d[0x3C - 0x2D];
    HudDrawFn    draw;                  // +0x3C

    // 0x00054CB0 (this=EAX, numIcons=ECX, origin=ESI, the others on the stack, ret 8): 72 x 72 pixels, centred on `origin`.
    void Setup(const CVec2 *origin, int numIcons, class CGtTexture *iconTexture, bool crossedOut);
};

// One award message on the screen: title, icon and points. It plays through three timed stages (in, stay, out), calling the
// stage callbacks stored at +0x158..+0x160 (each takes the message, cdecl, and returns true while still running).
struct CB3HUDPrimaryMessageHandler
{
    CFeSpritePool *dict;                   // +0x00
    int         textPool;                 // +0x04 the pool of the title and the points
    int         iconPool;                 // +0x08 the pool of the icon, drawn before them
    void       *titleSprite;                   // +0x0C the title's sprite
    void       *iconSprite;                   // +0x10 the icon's sprite (a CAwardIcon; iconPool), 0 for an award without one
    void       *pointsSprite;                   // +0x14 the points' sprite
    CVec2       base;                   // +0x18 the title's centre
    float       width;                  // +0x20 the title's full size
    float       height;                 // +0x24
    CVec2       center;                 // +0x28 the icon's centre
    CVec2       extent;                 // +0x30 the icon's full size
    int         score;                  // +0x38 (0 = none)
    wchar_t     title[0x80];            // +0x3C the title with its letter size codes
    wchar_t     text[8];                // +0x13C the score digits (CreateScoreObject)
    int         state;                  // +0x14C AWARDSTAGE_
    float       time;                   // +0x150 seconds since the start
    float       duration;               // +0x154 the time at which the last stage begins
    bool      (*stage[3])(CB3HUDPrimaryMessageHandler *);   // +0x158

    // Used by CB3HUDPrimaryMessage::Init 0x54630. Must stay a function: written out there, the stores
    // come in another order.
    void Init(CFeSpritePool *d, int a, int b)
    {
        titleSprite = 0;
        iconSprite = 0;
        pointsSprite = 0;
        stage[0] = 0;
        stage[1] = 0;
        stage[2] = 0;
        state = 3;                      // AWARDSTAGE_DONE
        dict = d;
        textPool = a;
        iconPool = b;
    }
    int  IsDone();                      // 0x00054610 (this=EAX, returns int)
    void Free();                        // 0x000561A0 (this=ESI)
    // 0x00056200 (ps2 name CB3HUDPrimaryMessageHandler::CreateScoreObject; score=EAX, this on the stack, ret 4):
    // writes the score's digits to `text` and lays them out in a new text sprite right of the title.
    void CreateScoreObject(int score);
    void Advance(float dt);             // 0x00056120 (this=EAX, dt=XMM0)
};
void AwardScoreDraw(CHudSprite *spr, void *ctx);       // 0x00055400 (draw callback of the score text, cdecl)
bool AwardMessageSpinIn(CB3HUDPrimaryMessageHandler *icon);               // 0x00056300 (stage callback, cdecl)
bool AwardMessageBurstOut(CB3HUDPrimaryMessageHandler *icon);             // 0x000568A0 (stage callback, cdecl)
bool AwardMessageRunning(CB3HUDPrimaryMessageHandler *icon);              // 0x00056550 (stage callback, cdecl)
bool AwardMessageSquashOut(CB3HUDPrimaryMessageHandler *icon);                  // 0x00056570 (stage callback, cdecl)
bool AwardMessageSlideIn(CB3HUDPrimaryMessageHandler *icon);              // 0x00056B30 (stage callback, cdecl)
bool AwardMessageFadeOut(CB3HUDPrimaryMessageHandler *icon);              // 0x00056CF0 (stage callback, cdecl)

// AwardMessageStart's `mode`: the look of an award message (its row of g_awardMessageDefs: colours, icon, movement).
enum EAwardLook
{
    AWARDLOOK_GOOD_NEWS    = 0,
    AWARDLOOK_BAD_NEWS     = 1,
    AWARDLOOK_BOOST_SKILL  = 2,
    AWARDLOOK_GOLD_MEDAL   = 3,
    AWARDLOOK_SILVER_MEDAL = 4,
    AWARDLOOK_BRONZE_MEDAL = 5,
    AWARDLOOK_TAKEDOWN     = 6,
    AWARDLOOK_CRASHED      = 7,
    AWARDLOOK_BOOST        = 8,             // 8 to 16: the pick-ups of a crash event
    AWARDLOOK_CASH_1       = 9,
    AWARDLOOK_CASH_2       = 10,
    AWARDLOOK_CASH_3       = 11,
    AWARDLOOK_MULTIPLIER_1 = 12,
    AWARDLOOK_MULTIPLIER_2 = 13,
    AWARDLOOK_CRASHBREAKER = 14,
    AWARDLOOK_HEARTBREAKER = 15,
    AWARDLOOK_STEALER      = 16
};

// CB3HUDPrimaryMessageHandler::state.
enum EAwardStage
{
    AWARDSTAGE_IN   = 0,
    AWARDSTAGE_STAY = 1,
    AWARDSTAGE_OUT  = 2,
    AWARDSTAGE_DONE = 3
};

// 0x00055C90: starts the award message `icon` of the look `mode` (AWARDLOOK_) at *pos in `root`, with the award's text. points = its
// points (0 = none; only messages that spin in show them), extra = number of icons in a row (0 = one, with a trail), struckOut = the icon
// is crossed out (the one caller never asks for it), atLeftEdge = *pos is its left edge (medals),
// centred = centred on *pos also for the kinds that stand at the left edge (crashes, takedowns).
void __stdcall AwardMessageStart(int mode, CB3HUDPrimaryMessageHandler *icon, const CVec2 *pos, CHudSprite *root,
                               const unsigned short *text, int points, int extra, bool centred, bool struckOut, bool atLeftEdge);

// The message in the middle of the screen when the player earns an award: its icon, text and points (m_icon plays them).
class CB3HUDPrimaryMessage : public CB3HUDComponent
{
public:
    virtual void Update(float dt);                                          // 0x00054B20
    virtual void UpdateTransition(float t, bool fadeIn, int state, int prevState);   // 0x00054C30
    virtual void StartTransition(bool on, int state, int prevState);                  // 0x00054C60

    void                Tick(float dt);             // 0x00054B50 (this=EAX, dt on the stack, ret 4)
    const SAwardRow    *FindAward();                // 0x00054BF0 (this=EAX)
    void                Refresh();                  // 0x00054700 (this=EDI)
    bool                Init(int player, int anchor, int flags, class CB3HUDScore *scoreWidget);   // 0x00054630 (this=ESI, player=EDX, anchor=ECX, flags=EAX, scoreWidget on the stack, ret 4)

    int            m_player;            // +0x20 the same number as CB3HUDComponent::m_player, which it hides
    CRaceProgress   *m_progress;        // +0x24
    class CB3HUDScore *m_scoreWidget;   // +0x28 the player's score counter, or 0
    int            m_2c;                // +0x2C no reader found
    int            m_30;                // +0x30 (-1 until the first award) no reader found
    float          m_timer;             // +0x34 seconds left in a crash until Tick posts its message
    int            m_award;             // +0x38 the crash message that Tick has posted for this crash, 0 for none
    char           m_pad3C[0x40 - 0x3C];
    CB3HUDPrimaryMessageHandler    m_icon;              // +0x40
};

#endif
