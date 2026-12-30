// Widget CB3PageTextComponent (g_widgetMgr+0x4A70, size 0x30): a scrolling text box. A clip node holds
// a text sprite taller than the box; up/down move a highlight bar line by line and scroll the
// text when the bar reaches an edge.
#ifndef FRONTEND_SCROLLTEXT_H
#define FRONTEND_SCROLLTEXT_H

#include "core/vec2.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

class CB3PageTextComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xD03D0

    bool ScrollDown();                  // 0xD0440 (this=EAX)
    bool ScrollUp();                    // 0xD0560 (this=ECX)
    void PlaceCursor();                 // 0xD0610 (this=EAX)
    void RemoveBar();                   // 0xD06B0 (this=ESI, passcode.cpp): takes the bar away
    int  NumTextLines();                // 0xD06D0 (this=EAX, passcode.cpp): how many lines the text has, 27 pixels each
    // 0xD0150: lays `text` out in a box at `pos` (this=EDI,
    // pos=EBX, size/text/mode on the stack, ret 0xC). `text` is not copied; `mode` = the flags of CFeSpriteDef::SetupTextBox.
    bool Setup(const struct CVec2f *pos, const struct CVec2f *size, const unsigned short *text, int mode);

    char          m_pad0C[4];
    CVec2         m_origin;             // +0x10 the text sprite's starting position
    CFeSpriteDef *m_text;               // +0x18
    CFeSpriteDef *m_clip;               // +0x1C the node whose rectangle cuts the text off (freed with FeFreeNode)
    CFeSpriteDef *m_frame;              // +0x20 the box behind the text
    CFeSpriteDef *m_cursor;             // +0x24 highlight bar (allocated by PlaceCursor)
    float         m_cursorY;            // +0x28
    char          m_pad2C[4];
};

#endif
