#ifndef VEHICLE_SLOTTABLES_H
#define VEHICLE_SLOTTABLES_H

// The per-slot arrays that 0x1049A0 resets for the racer's slot (placeholder names; 0x478934-0x478A1C).
struct CSlotRecord                      // 0x1C bytes, array at 0x478950
{
    char  pad00[4];
    float m_04;                         // +0x04
    char  pad08[0x18 - 0x08];
    char  m_18;                         // +0x18
    char  pad19[3];
};
// The per-slot tables as one object at 0x478934 (six racer slots).
struct CSlotTables
{
    float       value[7];               // +0x00 (0x478934)
    CSlotRecord rec[6];                 // +0x1C (0x478950)
    int         flagA[6];               // +0xC4 (0x4789F8)
    int         keyLo;                  // +0xDC (0x478A10) the 0xDEADF00D21520FF2 marker
    int         keyHi;                  // +0xE0 (0x478A14)
    int         flagB[6];               // +0xE4 (0x478A18)
};
extern CSlotTables g_slotTables;        // 0x00478934

#endif
