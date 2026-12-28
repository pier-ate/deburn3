// Widget CB3AftermathComponent (g_widgetMgr+0x6468, size 0xe0): the tally at the end of a crash event. The
// bonuses of each player stand in a row of small icons and are counted up in the middle of the screen (m_tally).
#ifndef FRONTEND_CRASHTALLY_H
#define FRONTEND_CRASHTALLY_H

#include "frontend/feheap.h"
#include "frontend/scrollbar.h"         // CFeSprite

struct CGt2dFrame;
struct CTexture;

// The big texts and icons in the middle of the screen while a bonus is counted (CB3AftermathComponent+0x10). Its members are in
// CFeTallyObj (frontend/fetally.h).
struct CFeTally
{
    char m_data[0x60];
    void Update(float dt);              // 0xB7E60 (this=EAX, dt on the stack, ret 4)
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
    void AddTallyRow(bool first, int count, int points);   // 0xB6D00 (first=AL, this=ECX, ret 8)

    char          m_pad0C[4];
    CFeTally      m_tally;              // +0x10
    CGt2dFrame   *m_root;               // +0x70 the node of the big texts and icons (CFeTallyObj::m_root)
    CGt2dFrame   *m_rowNodes[2];        // +0x74 the node of each player's row of small icons
    CFeSprite    *m_rows[2][5];         // +0x7C
    CTexture     *m_textures[8];        // +0xA4 HUD_crash_*: bonuses 1 to 7, and the one of a stolen score
    int           m_numIcons[2];        // +0xC4 small icons in each player's row
    int           m_bonusPoints[2];     // +0xCC each player's points from the bonuses counted so far
    float         m_stepStart;          // +0xD4 when the current step began (g_audioTime)
    float         m_stepDuration;       // +0xD8
    int           m_countedIcon;        // +0xDC the small icon that was counted last, -1 = none
};

typedef char CheckSize_CB3AftermathComponent[sizeof(CB3AftermathComponent) == 0xe0 ? 1 : -1];

// 0xB5D80 (widgets/crashtallysprites): starts a tally row of type `type` on w (type=EAX, arg=ECX, w=EDX, extra
// on the stack, ret 4). The parameters must stay in this order.
void __stdcall TallyStartRow(int type, CB3AftermathComponent *w, int arg, int extra);

#endif
