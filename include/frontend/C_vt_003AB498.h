// Widget C_vt_003AB498 (g_widgetMgr+0x4A70, size 0x30): a scrolling text box. A clip node holds
// a text sprite taller than the box; up/down move a highlight bar line by line and scroll the
// text when the bar reaches an edge. Names are placeholders.
#ifndef FRONTEND_C_VT_003AB498_H
#define FRONTEND_C_VT_003AB498_H

#include "core/vec2.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

class C_vt_003AB498 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xD03D0

    bool ScrollDown();                  // 0xD0440 (this=EAX)
    bool ScrollUp();                    // 0xD0560 (this=ECX)
    void PlaceCursor();                 // 0xD0610 (this=EAX)
    // 0xD0150 (W4C: added; placeholder name): lays `text` out in a box at `pos` (this=EDI,
    // pos=EBX, size/text/mode on the stack, ret 0xC).
    void Setup(const struct CVec2f *pos, const struct CVec2f *size, const unsigned short *text, int mode);

    char          m_0C[4];
    CVec2         m_origin;             // +0x10 the text sprite's starting position
    CFeSpriteDef *m_text;               // +0x18
    CFeSpriteDef *m_clip;               // +0x1C clip/root node (freed with FeFreeRootSprite)
    CFeSpriteDef *m_frame;              // +0x20
    CFeSpriteDef *m_cursor;             // +0x24 highlight bar (allocated by PlaceCursor)
    float         m_cursorY;            // +0x28
    char          m_2C[4];
};

#endif
