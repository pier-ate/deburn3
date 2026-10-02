// A bounded memory stream (placeholder name): reads and writes raw blocks at a cursor, padding
// each block to an alignment. Code at the head of the audio engine TU (0x1C9500/0x1C9580); users
// are a save/replay block at 0x0064B2E8 (0x118410) and 0x18FFB0.
#ifndef CG1_MEMSTREAM_H
#define CG1_MEMSTREAM_H

struct CMemStream
{
    int   m_error;                      // +0x00 set when a block didn't fit
    char *m_base;                       // +0x04
    char *m_cur;                        // +0x08
    char *m_high;                       // +0x0C high-water mark
    int   m_size;                       // +0x10
    int   m_align;                      // +0x14 block alignment (0 = none)

    int Write(const void *data, int size);  // 0x001C9500 (this=EBX, ret 8)
    int Read(void *data, int size);         // 0x001C9580 (this=EBX, ret 8)
};

#endif
