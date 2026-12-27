// CFeListPos: a menu list's {position, count} pair, embedded in screens and followed by the scroll
// bar widget (CB3ScrollBarComponent).
#ifndef FRONTEND_FELIST_H
#define FRONTEND_FELIST_H

struct CFeListPos
{
    unsigned short pos;                 // +0x0
    unsigned short count;               // +0x2

    // Both are in src/frontend/widgets/loadingstrip.cpp.
    bool Prev();                        // 0xCBDA0 (this in ECX): one up, unless at the top
    bool Next();                        // 0xCBDC0 (this in EAX): one down, unless at the end
};

// One entry of a vertical menu (built for CB3VSelectComponent::Setup). The two flags have the wrong way round in their
// names: `enabled` set shows the entry greyed, and `highlight` shows "NEW" beside it.
struct CMenuItem
{
    const unsigned short *text;         // +0x0
    bool                  enabled;      // +0x4
    bool                  highlight;    // +0x5
};

#endif
