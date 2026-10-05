// Stand-ins for CMemStream::Read/Write (0x1C9580/0x1C9500, this=EBX): copies of the real bodies.
#include <string.h>
#include "cg1/memstream.h"

static __forceinline int AlignedSize(int size, int align)
{
    if (!align) return size;
    int rem = size % align;
    if (!rem) return size;
    return (align - rem) + size;
}
int CMemStream::Write(const void *data, int size)
{
    if (m_size + (m_base - m_cur) < size) { m_error = 1; return 0; }
    memcpy(m_cur, data, size);
    m_cur += AlignedSize(size, m_align);
    if (m_cur > m_high) m_high = m_cur;
    return 1;
}
int CMemStream::Read(void *data, int size)
{
    if (m_size + (m_base - m_cur) < size) { m_error = 1; return 0; }
    memcpy(data, m_cur, size);
    m_cur += AlignedSize(size, m_align);
    if (m_cur > m_high) m_high = m_cur;
    return 1;
}
