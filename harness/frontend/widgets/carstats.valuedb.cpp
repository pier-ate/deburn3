// Stand-ins for 0xC0080: the real CgsIDToString, and CValueRegistry::Register (0x1AEDB0) with the body
// of src/cg1/valuedb/valuedb.cpp, FindFreeSlot (0x1AED70) and ValueDBMakeKey (0x1AEEB0, name=EAX,
// group and cfg on the stack, as in audio_014.registry.cpp).
#include <stdio.h>
#include "core/valuedb.h"
#include "common/conv.h"
#include "../../../src/cg1/valuedb/valuedb_001.cpp"

static void (*volatile g_vrClob)();
static int volatile g_vrSink;
static int volatile g_vrSink2;

unsigned ValueDBMakeKey(const char *name, const char *group, const char *cfg)
{
    CONV_STACK(group);
    CONV_STACK(cfg);
    g_vrSink = (int)name;
    g_vrClob();
    g_vrSink2 = (int)group + (int)cfg;
    return g_vrSink2;
}

int CValueRegistry::FindFreeSlot()
{
    int i = m_cursor;
    while (m_entries[i].type != VALUE_FREE) {
        if (++i >= m_capacity)
            i = 0;
    }
    m_cursor = i;
    return i;
}

CValueEntry *CValueRegistry::Register(const char *name, const char *group, const char *cfg, int flags)
{
    char tag[16];
    unsigned hash = ValueDBMakeKey(name, group, cfg);
    int slot = FindFreeSlot();
    sprintf(tag, "GtCommVa%04d", slot);

    CValueEntry *e = &m_entries[slot];
    e->name  = name;
    e->group = group;
    e->cfg   = cfg;
    e->hash  = hash;
    e->flags = (unsigned char)flags;
    m_count++;
    return e;
}
