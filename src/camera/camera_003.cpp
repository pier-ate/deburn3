// Out-of-line copies of the split-screen layout helpers (config/tu_split.csv tu 432,
// 0x1587E0-0x158920). The helpers are header inlines (include/camera/screenlayout.h): the caller
// at 0xE1323 inlines GetLayoutBoxPos. So this "TU" is the head of the module whose own code
// starts at 0x158920.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/oldnames.h"
#include "core/defs.h"
#include "camera/screenlayout.h"

// The file's own constants, in the game's order (row 422 of config/xcu/header_profiles.csv; q7x): the navigation screen's boxes. The 28 rows
// of each table are the places of the three regions, 9 + 12 + 7 (frontend/widgets/C_vt_003AB4D0.cpp).
extern const int g_pickBgIcons[18] = {                  // 0x0039F7E8 textures of the map's background, six per region
    72, 73, 74, 75, 76, 77, 84, 85, 86, 87, 88, 89, 96, 97, 98, 99, 100, 101,
};
extern const int kPickerBackTex[6] = { 69, 70, 81, 82, 93, 94 }; // 0x0039F830
extern const int kPickerFrontTex[6] = { 66, 67, 78, 79, 90, 91 }; // 0x0039F848
extern const CLayoutPoint g_layoutPoints[28] = {        // 0x0039F860
    { 140, 493 }, { 225, 256 }, { 461, 445 }, { 539, 687 }, { 742, 530 }, { 910, 676 }, { 1035, 465 }, { 1320, 465 },
    { 1400, 600 }, { 140, 411 }, { 210, 645 }, { 318, 303 }, { 500, 610 }, { 675, 390 }, { 886, 503 }, { 935, 375 },
    { 980, 450 }, { 1020, 250 }, { 1152, 550 }, { 1310, 418 }, { 1365, 745 }, { 318, 565 }, { 505, 791 }, { 730, 484 },
    { 1100, 250 }, { 1148, 379 }, { 1207, 577 }, { 1353, 789 },
};
extern const CLayoutBox g_layoutBoxes[28] = {           // 0x0039F8D0
    { 0, 138, 519 }, { 0, 172, 462 }, { 0, 0, 980 }, { 453, 361, 504 }, { 453, 361, 504 }, { 41, -280, 1450 },
    { 41, -250, 1380 }, { 1107, 299, 447 }, { 1107, 299, 447 }, { 0, 255, 519 }, { 0, 320, 399 }, { 32, 0, 921 },
    { 324, 170, 605 }, { 276, 111, 699 }, { 300, -220, 1250 }, { 5, -250, 1350 }, { 894, 99, 400 }, { 846, 47, 519 },
    { 1109, 378, 397 }, { 749, 20, 830 }, { 1038, 370, 519 }, { 161, 460, 550 }, { 161, 452, 519 }, { 180, -80, 1190 },
    { 902, 103, 550 }, { 902, 103, 550 }, { 931, 463, 522 }, { 931, 463, 522 },
};
extern const int g_pickKindMode[6] = { 47, 47, 50, 48, 48, 51 };        // 0x0039F978
extern const unsigned char g_pickKindIdx[28] = {        // 0x0039F990
    0, 2, 0, 0, 2, 0, 0, 2, 0, 0, 2, 0, 2, 0, 0, 0, 2, 0, 2, 0, 0, 0, 2, 0, 0, 2, 0, 2,
};
extern const int g_pickTitleText[28] = {                // 0x0039F9B0 text ids
    1261, 1261, 1263, 1259, 1259, 1265, 1264, 1260, 1260, 1266, 1266, 1270, 1267, 1267, 1273, 1272, 1268, 1268, 1269,
    1271, 1269, 1276, 1276, 1277, 1274, 1274, 1275, 1275,
};
extern const unsigned char g_pickReverse[28] = {        // 0x0039FA20 the box opens to the other side
    0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 1, 1, 1, 1,
};

// FUNCTION: 0x001587e0 ?GetLayoutPointAt@@
// The plain twin of the header inline GetLayoutPoint (R6e: 0xE0080 keeps XMM1/XMM7 across the
// call, so this is not a COMDAT copy; esc41). The game computes the byte offset once (`shl ecx,2`)
// and loads [ecx+table], [ecx+table+2]: an explicit shifted byte offset added to the x and y
// field bases (indexing the struct array gives [ecx*4+table]). `vehicle` is not read here; 0xE0080
// passes its m_isVehicle (the address is stored at 0xE0136 and 0xE01C0).
CVec2 GetLayoutPointAt(int layout, int index, bool vehicle)
{
    int off = (LayoutBase(layout) + index) << 2;
    CVec2 r;
    r.x = (float)*(const short *)((const char *)&g_layoutPoints[0].x + off);
    r.y = (float)*(const short *)((const char *)&g_layoutPoints[0].y + off);
    return r;
}

// FUNCTION: 0x00158840 ?GetLayoutBoxPosAt@@
// The plain twin of the header inline GetLayoutBoxPos (R6e): 0xDB4E0 keeps XMM1 / XMM2 across the calls (i6w). All five
// out-of-line call sites (0xDAED0, 0xDB4E0) use it, so the link holds one copy (i8w).
CVec2 GetLayoutBoxPosAt(int layout, int index)
{
    int i = LayoutBase(layout) + index;
    CVec2 r;
    r.x = (float)g_layoutBoxes[i].x;
    r.y = (float)g_layoutBoxes[i].y;
    return r;
}

// FUNCTION: 0x001588a0 ?GetLayoutBoxEndAt@@
// The plain twin of the header inline GetLayoutBoxEnd (R6e): 0xE12D0 calls it out of line with
// layout=ECX, index=EDX, return slot=EAX (the driver calls it through an esc195 wrapper, R11).
// The schedule (x loaded first, the adds kept in the size registers) needs the position built
// first, the width read twice without a named local, and the size vector added to in place.
CVec2 GetLayoutBoxEndAt(int layout, int index)
{
    int i = LayoutBase(layout) + index;
    CVec2 pos((float)g_layoutBoxes[i].x, (float)g_layoutBoxes[i].y);
    float sw = (float)g_layoutBoxes[i].w * 400.0f;
    CVec2 r(sw * 0.00240384624f, (float)g_layoutBoxes[i].w);
    r += pos;
    return r;
}
