// CB3HelpBarComponent (g_widgetMgr+0x0D08, size 0x78): the bar with a help text for the selected entry, or with one or two
// amounts of money.
#ifndef FRONTEND_HELPBAR_H
#define FRONTEND_HELPBAR_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef
#include "frontend/felist.h"            // CFeListPos

// A one-entry pick list: the text and its cursor/count pair (0x46889C).
struct CFeHelpText
{
    const unsigned short *text;         // +0x0
    CFeListPos            list;         // +0x4
};

class CB3HelpBarComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0xCA8F0
    void Release();                     // 0xCAD90
    bool Prepare();                  // 0xC9F50 (this=ECX)
    void SetAmount(int amount, bool right);  // 0xCA700 (this on the stack, ret 0xC)
    // `atLeft`: the text begins at the left edge instead of coming in from the right; `gap`: the room before it repeats.
    void SetText(const unsigned short *text, bool restart, bool atLeft, float gap);     // 0xCAD00 (this EDI, gap XMM0, ret 0xC)
    // 0xCA090 (this=EAX, help=EBX, gap=XMM0, the other two on the stack, ret 8): opens the bar with help texts.
    bool SetHelp(const CFeHelpText *help, float gap, CFeListPos *list, bool atLeft);
    // 0xC9F10: a one-entry help (text=EAX, atLeft=CL, gap=XMM0, this on the stack, ret 4).
    void SetHelpOne(const unsigned short *text, bool atLeft, float gap);
    // 0xCAE20 (this=EAX): starts the slide in which the two amounts change places.
    void SwapAmounts();
    // 0xCA200 (this=ESI, text on the stack, ret 4): opens the bar with one plain line of text.
    bool AwardPrepare(const unsigned short *text);
    // 0xCA3A0 (this=EBX, two texts on the stack, ret 8): opens the bar with one label and an amount of money, or with two.
    bool CrashScorePrepare(const unsigned short *text, const unsigned short *text2);

    enum Mode
    {
        MODE_HELP = 0,                  // the help text of the selected entry, scrolling
        MODE_ONE_AMOUNT = 1,            // a label with an amount of money
        MODE_TWO_AMOUNTS = 2,           // the same on both sides
        MODE_LINE = 3                   // one plain line of text
    };

    CFeListPos   *m_list;               // +0x0C which entry is selected
    const unsigned short *const *m_texts;   // +0x10 the help text of each entry
    CFeSpriteDef *m_sprites[4];         // +0x14 the text, or left label, left amount, right amount, right label
    CFeSpriteDef *m_root;               // +0x24 the node that cuts the bar off (m_clipNode of its layer)
    CVec2         m_baseSize[2];        // +0x28 the two amounts' rest size
    CVec2         m_basePos[2];         // +0x38 and rest position
    unsigned short *m_amountTexts[2];   // +0x48
    float         m_gap;                // +0x50 the gap before a help text repeats
    float         m_pulseStart[2];      // +0x54 g_audioTime when the amount was set
    float         m_swapFrom[2];        // +0x5C the two amounts' x at the start of SwapAmounts' slide
    float         m_swapTo[2];          // +0x64 and at its end
    bool          m_swapping;           // +0x6C
    signed char   m_shown;              // +0x6D the entry whose text is shown, -1 = none yet
    unsigned char m_mode;               // +0x6E (Mode)
    bool          m_pulsing[2];         // +0x6F
    char          m_pad71[0x78 - 0x71];
};
typedef char CheckSize_CB3HelpBarComponent[sizeof(CB3HelpBarComponent) == 0x78 ? 1 : -1];


// The help box sprite's draw callback (0x000C9990) and what it uses.
// The draw context of the help box sprite (+0x20 of the sprite).
struct CFeHelpCtx
{
    const unsigned short *text;
    float                 scrollTime;       // +0x04 how far it has scrolled, in seconds (100 pixels each)
    float                 width;        // +0x08 of the text and the gap
    float                 gap;          // +0x0C between the end of the text and its repetition
};
// 0x000C9B00: lays out one word of the help text from `text` at `pos`, advancing
// both, and fills g_2dCorners/g_2dUVs; returns the point count. Five stack arguments, caller-pop.
int FeHelpLayoutLine(CVec2 *scale, CVec2 *pos, const unsigned short **text, CFeSpriteDef *spr, CFeHelpCtx *ctx);
void DrawHelpBox(CFeSpriteDef *spr, void *ctx);     // 0x000C9990

#endif
