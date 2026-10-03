// In-game effects, first half (config/tu_split.csv tu 479, 0x17A8B0-0x17C0F0). Only the small
// helpers are decompiled so far. Placeholder names.
#include "fx/fxtypes.h"
#include "score/scoremessage.h"
#include "cg1/wstring.h"
#include "hud/strikeout.h"
#include "core/conv.h"

// FUNCTION: 0x0017ab50
void FxListAdd(CFxList *l, int v)
{
    if (l->m_enabled) {
        int n = l->m_count;
        if (n != 0x40) {
            for (int i = 0; i < l->m_count; i++) {
                if (l->m_items[i] == v)
                    return;
            }
            l->m_items[n] = v;
            l->m_count++;
            l->m_total++;
        }
    }
}

// FUNCTION: 0x0017ae50
void *CFxSlot::NextEntry()
{
    if (!m_100)
        return 0;
    int cur = m_22c;
    char *entry = (char *)this + cur * 16;
    int next;
    if (m_22e) {
        if (cur == (m_104 + 15) % 16)
            return 0;
        next = cur + 15;
    } else {
        if (cur == m_108)
            return 0;
        next = cur + 1;
    }
    m_22c = (short)(next % 16);
    return entry;
}

// FUNCTION: 0x0017bb60
void CFxSlot::Expire()
{
    if (m_198 && m_1d8 >= 2.0f) {
        int msg = g_fxMsgTable[m_198];
        CFxRecord *r = NewRecord();
        r->b = msg;
        r->a = 0;
        r->c = 0;
        r->d = 0.0f;
        m_114 = 0;
    }
    m_1d8 = 0.0f;
}

struct SFmtStr
{
    UTF16        buf[30];
    const UTF16 *ptr;
};

// FUNCTION: 0x0017c0a0 FormatStrUnit
void FormatStrUnit(const UTF16 **unit, const UTF16 *str, UTF16 *dst, const UTF16 *fmt)
{
    SFmtStr s, u;
    s.buf[0] = 0;
    s.ptr = str;
    u.buf[0] = 0;
    u.ptr = *unit;
    WStrFormat(dst, fmt, s.ptr ? s.ptr : s.buf, u.ptr ? u.ptr : u.buf, 0, 0);
}
