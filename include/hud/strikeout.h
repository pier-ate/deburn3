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
extern const SAwardRow g_awardRowTab[NUM_AWARD_ROWS];     // 0x00389160
#define g_awardRows (g_awardRowTab - 1)                 // b7x: the lookup counts from 1; 0x38915C itself is a float constant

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

// A font text sprite's draw context (+0x2C, +0x30), set by CB3HUDPrimaryMessageHandler::CreateScoreObject.
struct CStrikeText
{
    char  pad00[0x2C];
    float timer;                        // +0x2C
    float scale;                        // +0x30
};

// The fields of an award texture sprite (a node from CFeTexDict::Alloc) that the award stages touch.
struct CStrikeSprite
{
    CVec2        pos;                   // +0x00
    CVec2        size;                  // +0x08
    CVec4        colour;                // +0x10
    float        m_20, m_24, m_28;      // +0x20
    float        alpha;                 // +0x2C
    char         m_30;                  // +0x30
    unsigned char mode;                 // +0x31 (3 = fading out)
    unsigned char m_32;                 // +0x32
    char         pad33[0x3C - 0x33];
    HudDrawFn    draw;                  // +0x3C
};
void StrikeSpriteDraw(CHudSprite *spr, void *ctx);      // 0x0005C380 (draw callback, cdecl)

// A marker sprite of the award widget (node fields at +0x20..+0x2C are its draw callback's context).
void StrikePipDrawNear(CHudSprite *spr, void *ctx);     // 0x00055150 (cdecl)
void StrikePipDrawFar(CHudSprite *spr, void *ctx);      // 0x00054D90 (cdecl)
// The draw callbacks' ctx: the sprite's +0x20 block.
struct CStrikePipCtx
{
    struct CTexture *tex;               // +0x00 (C2DTexture)
    float        time;                  // +0x04
    int          count;                 // +0x08
    bool         flag;                  // +0x0C (StrikePipDrawFar: draw the finishing icon)
};
struct CStrikePip
{
    CVec2        pos;                   // +0x00
    CVec2        size;                  // +0x08
    CVec4        colour;                // +0x10
    int          m_20;                  // +0x20
    float        m_24;                  // +0x24
    int          count;                 // +0x28
    bool         flag;                  // +0x2C
    char         pad2d[0x3C - 0x2D];
    HudDrawFn    draw;                  // +0x3C

    // 0x00054CB0 (this=EAX, count=ECX, origin=ESI, the others on the stack, ret 8): a 72 x 72 white square
    // centred on `origin`; the callback depends on count > 0.
    void Setup(const CVec2 *origin, int count, int a, bool flag);
};

// A texture holder that plays through three timed stages, calling the stage callbacks stored at
// +0x158..+0x160 (each takes the holder, cdecl, and returns true while still running).
struct CB3HUDPrimaryMessageHandler
{
    CFeTexDict *dict;                   // +0x00
    int         layerA;                 // +0x04
    int         layerB;                 // +0x08
    void       *tex0;                   // +0x0C
    void       *tex2;                   // +0x10 (layerB)
    void       *tex1;                   // +0x14
    CVec2       base;                   // +0x18 the icon's origin
    float       width;                  // +0x20
    float       height;                 // +0x24
    CVec2       center;                 // +0x28 where the icon sits
    CVec2       extent;                 // +0x30 its full size
    int         score;                  // +0x38 (0 = none)
    char        pad03C[0x13C - 0x3C];
    wchar_t     text[8];                // +0x13C the score digits (CreateScoreObject)
    int         state;                  // +0x14C 0..2 stages, 3 = done
    float       time;                   // +0x150
    float       duration;               // +0x154
    bool      (*stage[3])(CB3HUDPrimaryMessageHandler *);   // +0x158

    // Inlined into CB3HUDPrimaryMessage::Init 0x54630 (no out-of-line copy). The arguments are
    // evaluated before the body, so the dict's m_owner load follows the caller's m_progress store and
    // the three argument stores come after the zero stores (esc605: 49 -> MATCH; open-coded stores
    // in either order scheduled differently).
    void Init(CFeTexDict *d, int a, int b)
    {
        tex0 = 0;
        tex2 = 0;
        tex1 = 0;
        stage[0] = 0;
        stage[1] = 0;
        stage[2] = 0;
        state = 3;
        dict = d;
        layerA = a;
        layerB = b;
    }
    int  IsDone();                      // 0x00054610 (this=EAX, returns int)
    void Free();                        // 0x000561A0 (this=ESI)
    // 0x00056200 (ps2 name CB3HUDPrimaryMessageHandler::CreateScoreObject; score=EAX, this on the stack, ret 4):
    // writes the score's digits to `text` and lays them out in a new text sprite right of the icon.
    void CreateScoreObject(int score);
    void Advance(float dt);             // 0x00056120 (this=EAX, dt=XMM0)
};
void StrikeScoreDraw(CHudSprite *spr, void *ctx);       // 0x00055400 (draw callback of the score text, cdecl)
bool StrikeIconSpinIn(CB3HUDPrimaryMessageHandler *icon);               // 0x00056300 (stage callback, cdecl)
bool StrikeIconBurstOut(CB3HUDPrimaryMessageHandler *icon);             // 0x000568A0 (stage callback, cdecl)
bool StrikeIconRunning(CB3HUDPrimaryMessageHandler *icon);              // 0x00056550 (stage callback, cdecl)
bool StrikeIconHold(CB3HUDPrimaryMessageHandler *icon);                  // 0x00056570 (stage callback, cdecl)
bool StrikeIconSlideIn(CB3HUDPrimaryMessageHandler *icon);              // 0x00056B30 (stage callback, cdecl)
bool StrikeIconFadeOut(CB3HUDPrimaryMessageHandler *icon);              // 0x00056CF0 (stage callback, cdecl)

// 0x00055C90 (mode=EAX, nine stack arguments, ret 0x24; not decompiled): starts the award icon `icon` of animation
// `mode` (0..16) at the normalised position *pos in `root`, with the award's text, bar slot and the two flags.
void __stdcall StrikeIconStart(int mode, CB3HUDPrimaryMessageHandler *icon, const CVec2 *pos, CHudSprite *root,
                               const unsigned short *text, int slot, int extra, bool flagB, bool zero, bool flagA);

class CB3HUDPrimaryMessage : public CB3HUDComponent
{
public:
    virtual void Update(float dt);                                          // 0x00054B20
    virtual void UpdateTransition(float t, bool fadeIn, int a, int b);               // 0x00054C30
    virtual void Slot2(bool on, int state, int prevState);                  // 0x00054C60

    void                Tick(float dt);             // 0x00054B50 (this=EAX, dt on the stack, ret 4)
    const SAwardRow    *FindAward();                // 0x00054BF0 (this=EAX)
    void                Refresh();                  // 0x00054700 (this=EDI, not decompiled)
    bool                Init(int player, int anchor, int flags, int arg);   // 0x00054630 (this=ESI, player=EDX, anchor=ECX, flags=EAX, arg on the stack, ret 4)

    int            m_player;            // +0x20
    CStrikeProgress *m_progress;        // +0x24
    int            m_arg;               // +0x28 (Init's last parameter)
    int            m_2c;                // +0x2C
    int            m_30;                // +0x30 (-1 until the first award)
    float          m_timer;             // +0x34
    int            m_award;             // +0x38 the award message last posted
    char           m_pad3C[0x40 - 0x3C];
    CB3HUDPrimaryMessageHandler    m_icon;              // +0x40
};

#endif
