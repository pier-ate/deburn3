// In-game effects, first half (config/tu_split.csv tu 479, 0x17A8B0-0x17C0F0). Only the small
// helpers are decompiled so far. Placeholder names.
#include "fx/fxtypes.h"
#include "score/scoremessage.h"
#include "cg1/wstring.h"
#include "hud/strikeout.h"
#include "core/conv.h"
#include "core/maths.h"
#include "ai/airoad.h"
#include "debug/entitymgr.h"

// FUNCTION: 0x0017aac0 (NONMATCHING array pointer biased to +4 (field b) instead of base, a->type reloaded for the 2nd check in the original, prologue mov order; tried: do-while ptr, index loop, e[2] array, field-pointer walk, local b reuse, n copy)
void FxContactsAddAll()
{
    if (g_fxContactCount > 0) {
        int n = g_fxContactCount;
        SFxContact *c = g_fxContacts;
        do {
            if (c->active) {
                SFxEnt *a = c->e[0];
                unsigned char ta = a->type;
                if (ta == 2 || ta == 0 || ta == 1 || ta == 4) {
                    SFxEnt *b = c->e[1];
                    unsigned char tb = b->type;
                    if (tb == 2 || tb == 0 || tb == 1 || tb == 4) {
                        char *oa = a->owner;
                        char *ob = b->owner;
                        if (a->type == 2)
                            FxListAdd((CFxList *)(*(char **)(oa + 0x13f4) + 0x2480), (int)ob);
                        if (c->e[1]->type == 2)
                            FxListAdd((CFxList *)(*(char **)(ob + 0x13f4) + 0x2480), (int)oa);
                    }
                }
            }
            c++;
            n--;
        } while (n != 0);
    }
}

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

// FUNCTION: 0x0017add0 ?NewRecord@CFxSlot@@QAEPAUCFxRecord@@XZ
CFxRecord *CFxSlot::NewRecord()
{
    SFxObj *o = (SFxObj *)this;
    CFxRecord *rec = (CFxRecord *)((char *)o + o->m_tail * 16);
    o->m_count++;
    o->m_tail = (o->m_tail + 1) % 16;
    if (o->m_tail == o->m_head)
        o->m_head = (o->m_head + 1) % 16;
    if (o->m_110 == rec)
        o->m_110 = 0;
    if (o->m_114 == rec)
        o->m_114 = 0;
    o->m_118 = true;
    o->m_last = rec;
    return rec;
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

// FUNCTION: 0x0017aec0
int SFxObj::ClassifyAxes()
{
    float a = AngleBetween(&g_vecUp, &m_axes[1]);
    if (a < 40.0f)
        return 1;
    if (a > 140.0f)
        return 2;
    a = AngleBetween(&g_vecUp, &m_axes[2]);
    if (a < 40.0f)
        return 3;
    if (a > 140.0f)
        return 4;
    a = AngleBetween(&g_vecUp, &m_axes[0]);
    if (a < 40.0f)
        return 6;
    if (a > 140.0f)
        return 5;
    return 0;
}

// FUNCTION: 0x0017b030 ?FlushItems@SFxObj@@QAEXXZ (NONMATCHING loop tail: original loads m_itemsLeft, dec in edx, copies to eax, cmp eax,edi, then stores; ours dec/jne on memory or reg; tried: --x while, local next/left, x=x-1, while(x))
void SFxObj::FlushItems()
{
    if (m_itemsLeft != 0) {
        do {
            SFxCar *car = m_items[m_itemCount - m_itemsLeft];
            CFxRecord *r = NewRecord();
            r->a = (int)car;
            r->b = 1;
            r->c = 0;
            if (*(int *)(*(char **)((char *)car + 0xcc4) + 0x1024) != 0) {
                r = NewRecord();
                r->a = 0;
                r->b = 0x18;
                r->c = 0;
                r->d = 0.0f;
            }
            m_itemsLeft = m_itemsLeft - 1;
        } while (m_itemsLeft != 0);
    }
}

// FUNCTION: 0x0017b8b0
void SFxObj::UpdateBoost()
{
    if (m_1be && m_1c0 > 0.2f) {
        if (!m_114 && m_last && m_last->b == 0x19)
            m_114 = m_last;
        if (m_114 && m_114->b == 0x19) {
            m_114->d = MaxF(m_1c0, m_114->d);
            return;
        }
        float v = m_1c0;
        CFxRecord *r = NewRecord();
        r->a = 0;
        r->b = 0x19;
        r->c = 0;
        r->d = v;
        m_114 = m_last;
    }
}

#pragma inline_depth(0)
// FUNCTION: 0x0017baa0
void SFxObj::UpdateTilt()
{
    if (m_1bd) {
        _mm_store_ps((float *)&m_1e0, m_car->m_vecs->v30.v);
        m_1f1 = false;
        m_1f2 = false;
        m_220 = m_198;
        return;
    }
    if (m_128 > g_worldTime)
        return;
    if (!m_1f1 && !(m_1c0 > 0.2f) && !m_119) {
        CVec4 v;
        v.v = m_car->m_b0.v;
        if (!m_car->m_20e) {
            if (!(v.Length() < 5.0f)) {
                m_1f2 = true;
                return;
            }
        }
    }
    m_1f1 = true;
}
#pragma inline_depth()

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
