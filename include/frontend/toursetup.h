// The tour setup globals (0x463B14-0x463C30) as one aggregate. esc49: the game treats them as one object:
// 0x6B380 reloads cars/rounds after every store into cls[]/tracks[] (a store through a separate global
// array would not force the reload, and the cls fill becomes rep stosd).
#ifndef FRONTEND_TOURSETUP_H
#define FRONTEND_TOURSETUP_H
#include "core/defs.h"

// 0x463B10-0x463C30. It starts at 0x463B10 at the latest: tracks (8-byte CgsIDs) at 0x463BE0 must sit
// at an 8-aligned offset. Where it really begins (0x463B00 g_fe_463B00? 0x463B08 g_fe_463B08?) is open;
// those, 0x463B28 (by 0x25AB0), 0x463B70/74 and 0x463BB0 are still separate globals elsewhere.
struct STourSetup
{
    int   m_00;                         // +0x00 0x463B10
    int   cars;                         // +0x04 0x463B14
    int   rounds;                       // +0x08 0x463B18 the number of rounds
    int   m_0c;                         // +0x0C 0x463B1C
    int   index;                        // +0x10 0x463B20 the cls[] slot being picked (0x6DE50)
    int   m_14;                         // +0x14 0x463B24
    int   m_18;                         // +0x18 0x463B28 (g_463B28 in symbols.csv: a handicap-ish scale read by 0x25AB0)
    int   cls[45];                      // +0x1C 0x463B2C
    CgsID tracks[10];                   // +0xD0 0x463BE0 the vehicle picked for each round
};
extern STourSetup g_tourSetup;          // 0x00463B10

#endif
