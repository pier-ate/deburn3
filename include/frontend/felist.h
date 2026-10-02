// CFeListPos: a menu list's {position, count} pair, embedded in screens and followed by the scroll
// bar widget (C_vt_003AB5D8).
#ifndef FRONTEND_FELIST_H
#define FRONTEND_FELIST_H

struct CFeListPos
{
    unsigned short pos;                 // +0x0
    unsigned short count;               // +0x2

    // Both out of line in src/frontend/widgets/C_vt_003AB5C0.cpp.
    bool Prev();                        // 0xCBDA0 (this in ECX): one up, unless at the top
    bool Next();                        // 0xCBDC0 (this in EAX): one down, unless at the end
};

#endif
