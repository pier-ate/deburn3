// Stand-ins for 0x14B600 (src/audio/trackaudio.cpp, p571).
#include "common/conv.h"
#include "core/valuedb.h"

static volatile int g_p571Sink;

// 0x1AEF80 CValueRegistry::Find: this in EDI (arrives directly), var on the stack, ret 4.
CValueEntry *CValueRegistry::Find(void *var)
{
    CONV_STACK(var);
    int seen = 0;
    for (int i = 0; seen < m_count && i < m_capacity; i++) {
        CValueEntry *e = &m_entries[i];
        if (e->type) {
            if (e->var == var)
                return &m_entries[i];
            seen++;
        }
    }
    g_p571Sink = seen;
    return 0;
}
