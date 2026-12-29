// A bounded memory stream: reads and writes raw blocks at a cursor, padding each block to an alignment. Code:
// src/cg1/audio/memstream.cpp. The only one is part of the recording of a race from which the replay is made (g_snapshot + 0x60,
// vehicle/snapshotbuffer.h): the packets of the players' controls go through it (0x118410, CCarControls::Receive 0x18FFB0).
#ifndef CG1_MEMSTREAM_H
#define CG1_MEMSTREAM_H

// It writes into memory that somebody else owns. A block that does not fit is left out and sets m_error; nothing is cut off.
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
