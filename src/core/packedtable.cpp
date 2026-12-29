// A table stored in one block with its data (CPackedTable): offsets to addresses.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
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
