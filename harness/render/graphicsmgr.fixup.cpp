// Stand-in for CPackedTable::Fixup (0x1BEEF0, this=EAX; real body in src/cg1/online/online_010.cpp): the game calls
// it for the first resource image in Construct (0x3C8A0), so the call needs the real convention.
#include "cg1/spheretree.h"

void CPackedTable::Fixup()
{
    m_entries = (SPackedEntry *)((char *)m_entries + (int)this);
    for (int i = 0; i < m_count; i++)
        m_entries[i].m_data += (int)this;
}
