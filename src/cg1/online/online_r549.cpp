// online_r549. Part of online_010.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include <stddef.h>
#include "cg1/spheretree.h"
#include "core/rdataconst.h"

// FUNCTION: 0x001beef0
void CPackedTable::Fixup()
{
    m_entries = (SPackedEntry *)((char *)m_entries + (int)this);
    for (int i = 0; i < m_count; i++)
        m_entries[i].m_data += (int)this;
}
