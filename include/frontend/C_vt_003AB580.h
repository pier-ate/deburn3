// Widget C_vt_003AB580 (g_widgetMgr+0x6828, size 0x40): six sprites on the widget's own layer.
#ifndef FRONTEND_C_VT_003AB580_H
#define FRONTEND_C_VT_003AB580_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

struct CVec2f;

class C_vt_003AB580 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xCD560
    // 0xCD350 (this=ESI, a=ECX, b=EAX: the body stores ECX's pair at +0x28, EAX's at +0x30; esc244): lays the
    // six sprites out (a = origin, b = extent, CVec2 pairs).
    bool Setup(const CVec2f *a, const CVec2f *b);

    // 0xCD5E0 (this on the stack, ret 4; p243_fe, placeholder name): fills the two columns of tally text (player name above, number below).
    void LayoutTexts();
    CFeSpriteDef *m_sprites[6];         // +0x0C
    char          m_24[0x40 - 0x24];
};

#endif
