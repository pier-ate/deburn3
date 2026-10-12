// Stand-ins for the ValueDB registry callees of CAmbientSlot::InitTuning (the real ones are in
// src/cg1/valuedb/valuedb.cpp; RegisterFloat's stand-in is in audio_014.standins.cpp).
#include "core/valuedb.h"
#include "common/conv.h"

static void (*volatile g_regFp)();
static volatile int g_regSink, g_regSink2;

// 0x1AEDB0 Register: this=EDI, cfg=EBX, name/group/flags on the stack (ret 0xC).
CValueEntry *CValueRegistry::Register(const char *name, const char *group, const char *cfg, int flags)
{
    CONV_STACK(name);
    CONV_STACK(group);
    CONV_STACK(flags);
    g_regFp();
    int slot = m_cursor + g_regSink2;
    g_regFp();
    CValueEntry *e = &m_entries[slot];
    e->name = name;
    e->group = group;
    e->cfg = cfg;
    e->hash = (unsigned)cfg + m_capacity;
    e->flags = (unsigned char)flags;
    m_count++;
    return e;
}
// 0x1AEEB0 ValueDBMakeKey: name=EAX, group and cfg on the stack, caller pops (the inlined registrations of 0x1434E0).
unsigned ValueDBMakeKey(const char *name, const char *group, const char *cfg)
{
    CONV_STACK(group);
    CONV_STACK(cfg);
    g_regSink = (int)name;
    g_regFp();
    g_regSink2 = (int)group + (int)cfg;
    return g_regSink2;
}
void CValueRegistry::Notify(CValueEntry *) {}
void CValueRegistry::Remove(CValueEntry *e) { g_regSink = (int)e; }
void CValueRegistry::Apply(CValueEntry *e) { g_regSink = (int)e; g_regFp(); }
bool CValueRegistry::IsFileEnabled(const char *cfg) { g_regSink = (int)cfg; g_regFp(); return g_regSink != 0; }
CValueDB g_valueDBObj;          // instantiates the registry's vtable
