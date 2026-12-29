// The crash combo display (vtable 0x3AB32C; src/hud/crashcombo.cpp: init 0x4EDC0, update 0x4EEE0): the
// line of reasons under CRASHED!, such as "Into The Wall + ...".
#ifndef HUD_CRASHCOMBO_H
#define HUD_CRASHCOMBO_H

#include "hud/hudwidget.h"
#include "cg1/unicode.h"

struct CScoreMessage;

// The bar sprite's draw context lives in the sprite at +0x20 (CHudSprite::u, v, pad28).
struct CPopupBarCtx
{
    float  timer;               // 0x00 seconds left of the newest message's entry
    struct SFxObj *owner;       // 0x04 the recorder of the racer's crash (fx/fxtypes.h)
    int    last;                // 0x08 its m_count last seen (-1 = none)
};

class CB3HUDCrashCombo : public CB3HUDComponent
{
public:
    bool Init(int player, int anchor, int flags);   // 0x0004EDC0 (this on the stack, ret 4)
    virtual void Update(float dt);      // 0x0004EEE0 (this=ECX, ret 4)
    virtual void UpdateTransition(float t, bool fadeIn, int state, int prevState);   // 0x0004EF50 (this=ECX, ret 0x10)

    CHudSprite    *m_spriteB;           // 0x20 the panel behind the line
    CHudSprite    *m_spriteA;           // 0x24 the line of text, the same as m_bar
    struct CRaceProgress *m_progress;   // 0x28
    CHudSprite    *m_bar;               // 0x2C the line, drawn by HudDrawCrashComboLine
};

// 0x0004ED40 (index=EAX, buf=ECX, size and msg on the stack, caller-pop): "[+ ]<message> ".
void FormatScoreLine(UTF16 *buf, int size, int index, const CScoreMessage *msg);

// 0x0004E450: the pop-up bar's draw callback (address taken by SetPopupBar).
void HudDrawCrashComboLine(CHudSprite *spr, void *ctx);

// 0x0004E960 (scale=EAX, offset=ECX, text and spr on the stack, caller-pop): lays the glyph quads of `text` (slanted
// to the sprite's bottom edge) into g_2dCorners/g_2dUVs, five vertices plus a connector per glyph; returns the count.
int LayoutSlantedText(const CVec2 *scale, const CVec2 *offset, const UTF16 *text, const CHudSprite *spr);

#endif
