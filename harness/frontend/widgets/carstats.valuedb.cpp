// Stand-ins for 0xC0080: the real CgsIDToString and a Register shaped like 0x1AEDB0
// (this=EDI, cfg=EBX, name/group/flags on the stack, ret 0xC).
#include "core/valuedb.h"
#include "common/conv.h"
#include "../../../src/cg1/valuedb/valuedb_001.cpp"

static void (*volatile g_vrClob)();
static int volatile g_vrSlot;
CValueEntry *CValueRegistry::Register(const char *name, const char *group, const char *cfg, int flags)
{
    CONV_STACK(name);
    CONV_STACK(group);
    CONV_STACK(flags);
    g_vrClob();
    int slot = m_cursor + g_vrSlot;
    g_vrClob();
    CValueEntry *e = &m_entries[slot];
    e->name = name;
    e->group = group;
    e->cfg = cfg;
    e->hash = (unsigned)cfg + m_capacity;
    e->flags = (unsigned char)flags;
    m_count++;
    return e;
}
