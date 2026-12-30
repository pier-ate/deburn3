// Widget CB3AftermathComponent (g_widgetMgr+0x6468, size 0xe0): the tally at the end of a crash event. The
// bonuses of each player stand in a row of small icons and are counted up in the middle of the screen (m_tally).
#ifndef FRONTEND_CRASHTALLY_H
#define FRONTEND_CRASHTALLY_H

#include "frontend/feheap.h"
#include "frontend/scrollbar.h"         // CFeSprite

struct CGt2dFrame;
class CGtTexture;

// The big texts and icons in the middle of the screen while a bonus is counted (CB3AftermathComponent+0x10). Its members are in
// CFeTallyObj (frontend/fetally.h).
struct CFeTally
{
    char m_data[0x60];
    void Update(float dt);              // 0xB7E60 (this=EAX, dt on the stack, ret 4)
};

// The steps of the tally: TallyStartRow's `type`, and the kinds of rows that CB3CrashAftermathPage queues
// (screens/resulttally.cpp).
enum ETallyStep
{
    TALLYSTEP_CASH_BONUS     = 0,       // the banner "CASH BONUS"
    TALLYSTEP_PAUSE          = 1,       // nothing new, 0.4 s
    TALLYSTEP_LONG_PAUSE     = 2,       // 0.7 s
    TALLYSTEP_ADD_ICONS      = 3,       // a small icon in each player's row
    TALLYSTEP_COUNT_ONE      = 4,       // the points of a bonus, one player
    TALLYSTEP_COUNT_BOTH     = 5,       // two players
    TALLYSTEP_PAY_BONUSES    = 6,       // the points go into the money bar
    TALLYSTEP_MULTIPLIER     = 7,       // the banner "CASH MULTIPLIER"
    TALLYSTEP_HEARTBREAKER   = 8,       // the banner "HEARTBREAKER"
    TALLYSTEP_ICON           = 9,       // the big icon of a multiplier, one player
    TALLYSTEP_ICON_PAIR      = 10,      // two players
    TALLYSTEP_PAIR_MEETS     = 11,      // the two icons move to the middle
    TALLYSTEP_PAIR_RESULT    = 12,      // equal icons glow, others are struck out
    TALLYSTEP_PAY_MULTIPLIED = 13,      // the multiplied total goes into the money bar
    TALLYSTEP_STEALER        = 14,      // the banner and the icon of a score stealer
    TALLYSTEP_STEALER_DROPS  = 15,      // its icon moves down
    TALLYSTEP_SWAP_SCORES    = 16,      // the two amounts change places
    TALLYSTEP_MEDAL          = 17,
    TALLYSTEP_WINNER         = 18,
    TALLYSTEP_TOTAL          = 19,
    TALLYSTEP_COMBINED_TOTAL = 20,
    TALLYSTEP_NONE           = 21
};

// What a step is about, its `arg` and `extra`: 1 to 7 a player's bonus or multiplier, 8 to 10 the result of
// TALLYSTEP_WINNER, 11 to 13 the medal of TALLYSTEP_MEDAL.
enum ETallyAward
{
    TALLYAWARD_NONE         = 0,
    TALLYAWARD_5000         = 1,
    TALLYAWARD_10000        = 2,
    TALLYAWARD_20000        = 3,
    TALLYAWARD_CRASHBREAKER = 4,        // 5000 points too
    TALLYAWARD_DOUBLE       = 5,
    TALLYAWARD_FOUR_TIMES   = 6,
    TALLYAWARD_HEARTBREAKER = 7,        // half
    TALLYAWARD_PLAYER1_WINS = 8,
    TALLYAWARD_PLAYER2_WINS = 9,
    TALLYAWARD_DRAW         = 10,
    TALLYAWARD_BRONZE       = 11,
    TALLYAWARD_SILVER       = 12,
    TALLYAWARD_GOLD         = 13
};

class CB3AftermathComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0xB5A40 (the arg is a float frame time)
    void Release();
    bool Open();                        // 0xB5770 (this=EDI)
    void ResetTally();                  // 0xB69A0 (this=EAX)
    void FreeRows();                    // 0xB69E0 (this=EAX)
    int  BonusTexture(int mode);            // 0xB6DC0 (mode=EAX, this=ECX)
    int  AddPoints(int mode, int idx);  // 0xB6E70 (idx=EAX, this=ECX, mode=EDX; mode must stay first)
    void AddTallyRow(bool first, int texture, int number);  // 0xB6D00 (first=AL, this=ECX, ret 8)

    char          m_pad0C[4];
    CFeTally      m_tally;              // +0x10
    CGt2dFrame   *m_root;               // +0x70 the node of the big texts and icons (CFeTallyObj::m_root)
    CGt2dFrame   *m_rowNodes[2];        // +0x74 the node of each player's row of small icons
    CFeSprite    *m_rows[2][5];         // +0x7C
    CGtTexture     *m_textures[8];        // +0xA4 HUD_crash_*: bonuses 1 to 7, and the one of a stolen score
    int           m_numIcons[2];        // +0xC4 small icons in each player's row
    int           m_bonusPoints[2];     // +0xCC each player's points from the bonuses counted so far
    float         m_stepStart;          // +0xD4 when the current step began (g_audioTime)
    float         m_stepDuration;       // +0xD8
    int           m_countedIcon;        // +0xDC the small icon that was counted last, -1 = none
};

typedef char CheckSize_CB3AftermathComponent[sizeof(CB3AftermathComponent) == 0xe0 ? 1 : -1];

// 0xB5D80 (widgets/crashtally.cpp): starts step `type` (ETallyStep) on w; `arg` and `extra` are ETallyAward (type=EAX, arg=ECX, w=EDX,
// extra on the stack, ret 4). The parameters must stay in this order.
void __stdcall TallyStartRow(int type, CB3AftermathComponent *w, int arg, int extra);

#endif
