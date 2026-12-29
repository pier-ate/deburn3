// esc350: callees of 0x4E450 HudDrawCrashComboLine that were unresolved in this TU's link (tools/unresaudit.py MISSING).
// Both are leaves in the game, so the stand-ins are their real bodies (src/fx/crashrecorder.cpp 0x17AE50,
// src/cg1/render2d/sprites.cpp 0x1C0FE0), not opaque calls.
#include "fx/fxtypes.h"
#include "cg1/fenode.h"
#include "render/eatrax.h"             // CFont (as sprites.cpp)

// 0x17AE50: this=ECX, leaf.
CFxRecord *SFxObj::NextEntry()
{
    if (!m_count)
        return 0;
    int cur = m_readIndex;
    CFxRecord *entry = &m_records[cur];
    int next;
    if (m_readBackwards) {
        if (cur == (m_head + 15) % 16)
            return 0;
        next = cur + 15;
    } else {
        if (cur == m_tail)
            return 0;
        next = cur + 1;
    }
    m_readIndex = (short)(next % 16);
    return entry;
}

// 0x1C0FE0: font=EDI, text=EDX, leaf.
float MeasureFontAdvance(const CFont *font, const unsigned short *text)
{
    float w = font->Find(*text)->advance;
    for (text++; *text; text++)
        w = font->Find(*text)->advance + w;
    return font->texSize.x * w;
}
