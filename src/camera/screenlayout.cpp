// The places of the points and boxes on the map of the navigation screen (frontend/widgets/satnav.cpp draws it). The
// three functions also exist as inline functions in include/camera/screenlayout.h.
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
#include "core/defs.h"
#include "camera/screenlayout.h"

// The file's own constants, in the game's order. The 28 rows of each table are the places of the three regions, 9 + 12 + 7.
extern const int g_pickBgIcons[18] = {                  // 0x0039F7E8 textures of the map's background, six per region
    72, 73, 74, 75, 76, 77, 84, 85, 86, 87, 88, 89, 96, 97, 98, 99, 100, 101,
};
extern const int kPickerBackTex[6] = { 69, 70, 81, 82, 93, 94 }; // 0x0039F830 the pictures as the map opens, two per region, behind
extern const int kPickerFrontTex[6] = { 66, 67, 78, 79, 90, 91 }; // 0x0039F848 and in front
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
extern const int g_pickKindMode[6] = { 47, 47, 50, 48, 48, 51 };        // 0x0039F978 icons (FEICON_); only 0 (a race) and 2 (a crash junction) are used
extern const unsigned char g_pickKindIdx[28] = {        // 0x0039F990 what each place is: index into g_pickKindMode
    0, 2, 0, 0, 2, 0, 0, 2, 0, 0, 2, 0, 2, 0, 0, 0, 2, 0, 2, 0, 0, 0, 2, 0, 0, 2, 0, 2,
};
extern const int g_pickTitleText[28] = {                // 0x0039F9B0 text ids of the places' names
    1261, 1261, 1263, 1259, 1259, 1265, 1264, 1260, 1260, 1266, 1266, 1270, 1267, 1267, 1273, 1272, 1268, 1268, 1269,
    1271, 1269, 1276, 1276, 1277, 1274, 1274, 1275, 1275,
};
extern const unsigned char g_pickReverse[28] = {        // 0x0039FA20 1 = the panels at the place open to its left
    0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 1, 1, 1, 1,
};

// FUNCTION: 0x001587e0 ?GetLayoutPointAt@@
// The header's GetLayoutPoint as an ordinary function, which 0xE0080 needs. The byte offset worked out once must stay.
// `crashJunction` is not read.
CVec2 GetLayoutPointAt(int layout, int index, bool crashJunction)
{
    int off = (LayoutBase(layout) + index) << 2;
    CVec2 r;
    r.x = (float)*(const short *)((const char *)&g_layoutPoints[0].x + off);
    r.y = (float)*(const short *)((const char *)&g_layoutPoints[0].y + off);
    return r;
}

// FUNCTION: 0x00158840 ?GetLayoutBoxPosAt@@
// The header's GetLayoutBoxPos as an ordinary function, which 0xDAED0 and 0xDB4E0 need.
CVec2 GetLayoutBoxPosAt(int layout, int index)
{
    int i = LayoutBase(layout) + index;
    CVec2 r;
    r.x = (float)g_layoutBoxes[i].x;
    r.y = (float)g_layoutBoxes[i].y;
    return r;
}

// FUNCTION: 0x001588a0 ?GetLayoutBoxEndAt@@
// The header's GetLayoutBoxEnd as an ordinary function, for 0xE12D0. Must stay: the position first, the width read twice, and
// the position added to the size in place.
CVec2 GetLayoutBoxEndAt(int layout, int index)
{
    int i = LayoutBase(layout) + index;
    CVec2 pos((float)g_layoutBoxes[i].x, (float)g_layoutBoxes[i].y);
    float sw = (float)g_layoutBoxes[i].w * 400.0f;
    CVec2 r(sw * 0.00240384624f, (float)g_layoutBoxes[i].w);
    r += pos;
    return r;
}
