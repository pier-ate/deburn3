// CFeStreamBuffer: hands out pieces of one block of memory, one after the other, and can only give them all back at once.
#ifndef CG1_STREAMBUFFER_H
#define CG1_STREAMBUFFER_H

// The front end has one for the packets and pictures of its movies (CB3FrontEnd::m_buffer, +0x264).
// Must keep its constructor and destructor: 0x18CBC0 has one as a local, whose failure exits call Release twice (0x18CD57 by
// hand, 0x18CD5C the destructor); g_game's constructor 0x15790 stores the same three fields for the member
// (g_game + 0x2D0CC), and its exit function 0x2CC1F0 is the destructor of that member.
struct CFeStreamBuffer
{
    char     m_used;                    // +0x00 set when the buffer gets its memory, cleared by Release
    char     m_pad01[3];
    void    *m_buf;                     // +0x04 a block of its own, freed by Release
    unsigned m_base;                    // +0x08
    unsigned m_end;                     // +0x0C
    unsigned m_cur;                     // +0x10 where the next piece begins; it moves even when a request fails
    unsigned m_align;                   // +0x14 alignment of the last request
    unsigned m_result;                  // +0x18 the last piece handed out (0 = there was no room)

    CFeStreamBuffer() { m_buf = 0; m_used = 0; m_align = 4; }
    ~CFeStreamBuffer() { Release(); }
    void Release();                     // 0x001C9600 (this=ESI)
};

#endif
