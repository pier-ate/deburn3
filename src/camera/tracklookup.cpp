// Look-up functions for the tracks (their tables are in tracktables.cpp), and tables of the twenty signature takedowns.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "cg1/cgsid.h"
#include "camera/tracktables.h"

// The file's own constants, in the game's order: twenty of each, for the signature takedowns
// (two per place). No function of this file reads them; the readers are in the front end and in hud/letterbox.cpp.
extern const signed char g_signatureTracks[20] = {         // 0x0039E960 track of each, as g_headlineTracks; no reader found
    4, 4, 2, 2, 0, 0, 12, 12, 14, 14, 16, 16, 18, 18, 28, 28, 30, 30, 32, 32,
};
extern const int g_signatureTextIds[20] = {               // 0x0039E978 text id of its name, "GONE FISHIN'" .. (hud/letterbox.cpp, mainmenuupdate.cpp)
    1687, 1689, 1691, 1693, 1695, 1697, 1699, 1701, 1703, 1705, 1707, 1709, 1711, 1713, 1715, 1717, 1719, 1721, 1723, 1725,
};
extern const int g_signatureHelpTextIds[20] = {               // 0x0039E9C8 what to do for it: "TAKEDOWN OVER CLIFF BY .."
    1778, 1779, 1780, 1781, 1782, 1783, 1784, 1785, 1786, 1787, 1788, 1789, 1790, 1791, 1792, 1793, 1794, 1795, 1796,
    1797,
};
extern const int g_signatureShortTextIds[20] = {                   // 0x0039EA18 the same, shorter: "OVER CLIFF BY .."
    1688, 1690, 1692, 1694, 1696, 1698, 1700, 1702, 1704, 1706, 1708, 1710, 1712, 1714, 1716, 1718, 1720, 1722, 1724,
    1726,
};
extern const int g_feIconRemapTable[20] = {             // 0x0039EA68 icon of a kind 2 entry (GetFeIcon 0xF91D0)
    12, 13, 4, 5, 16, 17, 18, 19, 0, 1, 10, 11, 14, 15, 6, 7, 2, 3, 8, 9,
};
// frontend/feicons.h declares it `extern int g_feIconRemap[]`
#pragma comment(linker, "/alternatename:?g_feIconRemap@@3PAHA=?g_feIconRemapTable@@3QBHB")

// FUNCTION: 0x00158640
int FindTrackIndex(CgsID id)
{
    for (int i = 0; i < NUM_TRACKS; i++) {
        if (g_trackVariants[i] == id)
            return i;
    }
    return -1;
}

// FUNCTION: 0x00158680
// Must stay written through a pointer: it changes what the compiler does with the call in 0x81BB0.
int GetTrackNameId(int index)
{
    int id;
    int *result = &id;
    if (index > -1)
        *result = g_trackNameIds[index];
    else
        *result = 0x4EA;                // "UNKNOWN TRACK" (TEXT_UNKNOWN_TRACK_CAPITALS)
    return id;
}

// FUNCTION: 0x001586a0
// From the first letter of the track's id name.
int GetTrackRegion(int index)
{
    char name[16];
    CgsIDToString(g_trackVariants[index], name);
    switch (name[0]) {
    case 'A':
        return REGION_A;
    case 'E':
        return REGION_E;
    }
    return name[0] == 'U' ? REGION_U : REGION_OTHER;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// ==== end of data ====
