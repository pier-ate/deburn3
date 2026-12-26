// Vectors with values in the file whose usual home cannot define them (b7x).
//
// CVec2 / CVec4 have constructors, so C++ gives them no constant initialiser: a definition with a value would be start-up code,
// and the game has plain .data bytes. The usual form is an SVecNInit behind a macro of the name (include/core/vec2init.h), but that
// changes the declaration for every file that names the vector, and most of these are named by many source files, or by harness
// drivers with definitions of their own. This file sees no project header: it declares the classes as plain aggregates of the same
// names, so the definitions below ARE `CVec4 g_x` for the linker, with their bytes in the file.
// It holds data only. In the game each object lies in the .data of the file that uses it.
#include <xmmintrin.h>

struct CVec2 { float x, y; };
struct CVec2f { float x, y; };
struct __declspec(align(16)) CVec4 { float x, y, z, w; };
struct __declspec(align(16)) CHullVec { float x, y, z, w; };
struct __declspec(align(16)) CMatrix { float m[4][4]; };

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const CVec2 g_trackPoints[36] = {                 // 0x0039F5C0
    { 505.0f, 769.0f }, { 505.0f, 769.0f }, { 1159.0f, 664.0f }, { 1159.0f, 664.0f }, { 84.0f, 566.0f },
    { 84.0f, 566.0f }, { 155.0f, 764.0f }, { 155.0f, 764.0f }, { 219.0f, 837.0f }, { 219.0f, 837.0f },
    { 217.0f, 870.0f }, { 217.0f, 870.0f }, { 69.0f, 652.0f }, { 69.0f, 652.0f }, { 364.0f, 666.0f },
    { 364.0f, 666.0f }, { 945.0f, 460.0f }, { 945.0f, 460.0f }, { 1119.0f, 765.0f }, { 1119.0f, 765.0f },
    { 152.0f, 754.0f }, { 152.0f, 754.0f }, { 874.0f, 661.0f }, { 874.0f, 661.0f }, { 164.0f, 821.0f },
    { 164.0f, 821.0f }, { 462.0f, 753.0f }, { 462.0f, 753.0f }, { 968.0f, 540.0f }, { 968.0f, 540.0f },
    { 983.0f, 884.0f }, { 983.0f, 884.0f }, { 230.0f, 903.0f }, { 230.0f, 903.0f }, { 330.0f, 890.0f },
    { 330.0f, 890.0f },
};
extern const CVec4 g_vecX = { 1.0f, 0.0f, 0.0f, 0.0f };  // 0x003F8110
extern const CVec4 g_vecY = { 0.0f, 1.0f, 0.0f, 0.0f };  // 0x003F8120
extern const CVec4 g_vecZ = { 0.0f, 0.0f, 1.0f, 0.0f };  // 0x003F8130
CVec2 g_boostGlowSize = { 210.0f, 26.0f };               // 0x003FCBE0
CVec2 g_hudAnchors[9] = {                                // 0x003FD410
    { 0.5f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.5f }, { 0.0f, 1.0f }, { 0.5f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 0.5f },
    { 1.0f, 0.0f }, { 0.0f, 0.0f },
};
CVec2 g_hudSlideDirs[9] = {                              // 0x003FD458
    { 0.0f, -1.0f }, { -1.0f, -1.0f }, { -1.0f, 0.0f }, { -1.0f, 1.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 0.0f },
    { 1.0f, -1.0f }, { 0.0f, 0.0f },
};
extern const CVec2 g_feListAnchor = { 600.0f, 112.0f };  // 0x00404DF0
extern const CVec2 g_feListPivot = { 0.5f, 0.0f };       // 0x00404DF8
CVec4 g_feRowColours[3] = {                              // 0x004054B0
    { 0.76862746f, 0.24705882f, 0.30588236f, 1.0f }, { 0.8235294f, 0.43137255f, 0.47058824f, 1.0f },
    { 0.5019608f, 0.14509805f, 0.18039216f, 1.0f },
};
CVec4 g_feColourOne = { 1.0f, 1.0f, 1.0f, 1.0f };        // 0x004064F0
CVec2 g_fe_406780 = { 544.0f, 272.0f };                  // 0x00406780
CVec2 g_fe_406788 = { 536.0f, 272.0f };                  // 0x00406788
CVec2 g_fe_406790 = { 48.0f, 112.0f };                   // 0x00406790
CVec2 g_fe_406900 = { 0.5f, 0.5f };                      // 0x00406900
CVec2 g_fe_406908 = { 96.0f, 97.0f };                    // 0x00406908
CVec2 g_fe_406910 = { 96.0f, 367.0f };                   // 0x00406910
CVec2 g_fe_406918 = { 24.0f, 12.0f };                    // 0x00406918
CVec2 g_fe_406920 = { 0.3125f, 0.0f };                   // 0x00406920
CVec2 g_fe_406928 = { 0.0f, 0.34375f };                  // 0x00406928
CVec2 g_fe_406930 = { 0.3125f, 0.34375f };               // 0x00406930
CVec2 g_fe_406938 = { 12.0f, 24.0f };                    // 0x00406938
CVec2 g_fe_406940 = { 0.3125f, 0.0f };                   // 0x00406940
CVec2 g_fe_406948 = { 0.5f, 0.0f };                      // 0x00406948
CVec2 g_fe_406950 = { 0.3125f, 0.65625f };               // 0x00406950
CVec2 g_fe_406958 = { 0.5f, 0.65625f };                  // 0x00406958
CVec2 g_fe_406C60 = { 48.0f, 192.0f };                   // 0x00406C60
CVec2 g_fe_406C80 = { 304.0f, 128.0f };                  // 0x00406C80
CVec2 g_fe_406C88 = { 305.0f, 241.0f };                  // 0x00406C88
CVec2 g_fePivotHalf = { 0.5f, 0.5f };                    // 0x004075D0
CVec2 g_feButtonSizes[11] = {                            // 0x00408BA0
    { 24.0f, 24.0f }, { 24.0f, 24.0f }, { 30.0f, 24.0f }, { 24.0f, 24.0f }, { 24.0f, 24.0f }, { 18.0f, 18.0f },
    { 24.0f, 24.0f }, { 24.0f, 24.0f }, { 24.0f, 24.0f }, { 24.0f, 24.0f }, { 24.0f, 24.0f },
};
CVec2 g_feGlyphSizeA[11] = {                             // 0x00408BF8
    { 28.0f, 28.0f }, { 28.0f, 28.0f }, { 43.0f, 31.0f }, { 28.0f, 28.0f }, { 28.0f, 28.0f }, { 28.0f, 28.0f },
    { 28.0f, 28.0f }, { 28.0f, 28.0f }, { 28.0f, 28.0f }, { 28.0f, 28.0f }, { 28.0f, 28.0f },
};
CVec2 g_feGlyphPosA[11] = {                              // 0x00408C50
    { 1.0f, 1.0f }, { 31.0f, 1.0f }, { 83.0f, 31.0f }, { 61.0f, 1.0f }, { 91.0f, 1.0f }, { 1.0f, 33.0f },
    { 61.0f, 1.0f }, { 61.0f, 1.0f }, { 91.0f, 1.0f }, { 91.0f, 1.0f }, { 61.0f, 1.0f },
};
CVec2 g_feGlyphSizeB[11] = {                             // 0x00408CA8
    { 28.0f, 28.0f }, { 28.0f, 28.0f }, { 43.0f, 31.0f }, { 28.0f, 28.0f }, { 28.0f, 28.0f }, { 28.0f, 28.0f },
    { 28.0f, 28.0f }, { 28.0f, 28.0f }, { 28.0f, 28.0f }, { 28.0f, 28.0f }, { 28.0f, 28.0f },
};
CVec2 g_feGlyphPosB[11] = {                              // 0x00408D00
    { 1.0f, 1.0f }, { 31.0f, 1.0f }, { 83.0f, 31.0f }, { 61.0f, 1.0f }, { 91.0f, 1.0f }, { 1.0f, 33.0f },
    { 61.0f, 1.0f }, { 61.0f, 1.0f }, { 91.0f, 1.0f }, { 91.0f, 1.0f }, { 61.0f, 1.0f },
};
CVec2 g_meterUV0[4] = {                                  // 0x00409590
    { 0.1875f, 0.734375f }, { 0.1875f, 0.5f }, { 0.1875f, 0.296875f }, { 0.1875f, 0.0625f },
};
CVec2 g_meterUV1[4] = {                                  // 0x004095B0
    { 0.8125f, 0.90625f }, { 0.8125f, 0.671875f }, { 0.8125f, 0.46875f }, { 0.8125f, 0.234375f },
};
CVec2 g_fePanelCorner[2] = { { 32.0f, 32.0f }, { 16.0f, 16.0f } }; // 0x00409800
CVec4 g_boxClipMin = { 1000.0f, 1000.0f, 1000.0f, 0.0f }; // 0x0040A5E0
CVec4 g_boxClipMax = { -1000.0f, -1000.0f, -1000.0f, 0.0f }; // 0x0040A5F0
CVec4 g_vecUp = { 0.0f, 1.0f, 0.0f, 0.0f };              // 0x0040A8C0
CVec4 g_40ADE0 = { 1.0f, 0.0f, 0.0f, 0.0f };             // 0x0040ADE0
CVec4 g_40ADF0 = { 0.0f, 1.0f, 0.0f, 0.0f };             // 0x0040ADF0
CVec4 g_debrisScaleA = { 1.0f, 4.0f, 1.0f, 0.0f };       // 0x0040AF40
CVec4 g_debrisScaleB = { 1.0f, 0.0f, 1.0f, 0.0f };       // 0x0040AF50
CVec4 g_partProbeAxis[4] = {                             // 0x0040AFA0
    { 1.0f, 0.0f, 0.5f, 0.0f }, { 1.0f, 1.0f, 0.5f, 0.0f }, { 0.0f, 0.0f, 0.5f, 0.0f }, { 0.0f, 1.0f, 0.5f, 0.0f },
};
CVec4 g_partProbeT[7] = {                                // 0x0040B050
    { 1.0f, 0.0f, 1.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 0.0f, 1.0f, 1.0f, 0.0f },
    { 1.0f, 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f },
};
CHullVec g_axisNegY = { 0.0f, -1.0f, 0.0f, 0.0f };       // 0x00413110
CVec4 g_camEyePts[12][3] = {                             // 0x00413D00
    { { -2.0f, 1.0f, 4.0f, 0.0f }, { 2.0f, 1.0f, 3.0f, 0.0f }, { -2.0f, 2.0f, 3.0f, 0.0f } },
    { { 2.0f, 1.0f, 4.0f, 0.0f }, { -2.0f, 1.0f, 3.0f, 0.0f }, { 2.0f, 2.0f, 3.0f, 0.0f } },
    { { 1.0f, 1.0f, 4.5f, 0.0f }, { 1.0f, 1.5f, 2.0f, 0.0f }, { 2.0f, 2.0f, -0.5f, 0.0f } },
    { { -1.0f, 1.0f, 4.5f, 0.0f }, { -1.0f, 1.5f, 2.0f, 0.0f }, { -2.0f, 2.0f, -0.5f, 0.0f } },
    { { 0.0f, 0.0f, 6.0f, 0.0f }, { 0.0f, 0.0f, 4.0f, 0.0f }, { -2.0f, 2.0f, 2.0f, 0.0f } },
    { { 0.0f, 0.0f, 6.0f, 0.0f }, { 0.0f, 0.0f, 4.0f, 0.0f }, { 2.0f, 2.0f, 2.0f, 0.0f } },
    { { 0.0f, 0.0f, 4.0f, 0.0f }, { 0.0f, 1.0f, 5.0f, 0.0f }, { -2.0f, 2.0f, 1.0f, 0.0f } },
    { { 0.0f, 0.0f, 4.0f, 0.0f }, { 0.0f, 1.0f, 5.0f, 0.0f }, { 2.0f, 2.0f, 1.0f, 0.0f } },
    { { 3.0f, 1.0f, -2.0f, 0.0f }, { 0.0f, 3.0f, -6.0f, 0.0f }, { -3.0f, 1.0f, -2.0f, 0.0f } },
    { { -3.0f, 1.0f, -2.0f, 0.0f }, { 0.0f, 3.0f, -6.0f, 0.0f }, { 3.0f, 1.0f, -2.0f, 0.0f } },
    { { 3.0f, 2.0f, 4.0f, 0.0f }, { -3.0f, 2.0f, 4.0f, 0.0f }, { -5.0f, 2.0f, 0.0f, 0.0f } },
    { { -3.0f, 2.0f, 4.0f, 0.0f }, { 3.0f, 2.0f, 4.0f, 0.0f }, { 5.0f, 2.0f, 0.0f, 0.0f } },
};
CVec4 g_camAimPts[12][3] = {                             // 0x00413F40
    { { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f } },
    { { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f } },
    { { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f } },
    { { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f } },
    { { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f } },
    { { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f } },
    { { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f } },
    { { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f } },
    { { 0.0f, 1.0f, 3.0f, 0.0f }, { 0.0f, 0.0f, 2.0f, 0.0f }, { 0.0f, 0.0f, 3.0f, 0.0f } },
    { { 0.0f, 1.0f, 3.0f, 0.0f }, { 0.0f, 0.0f, 2.0f, 0.0f }, { 0.0f, 0.0f, 3.0f, 0.0f } },
    { { 0.0f, 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 0.0f, 0.5f, 0.0f, 0.0f } },
    { { 0.0f, 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 0.0f, 0.5f, 0.0f, 0.0f } },
};
CVec4 g_camRight = { 1.0f, 0.0f, 0.0f, 0.0f };           // 0x00414AD0
CVec4 g_camUp = { 0.0f, 1.0f, 0.0f, 0.0f };              // 0x00414AE0
CVec4 g_splineBasis[8] = {                               // 0x00415BA0
    { -0.16666667f, 0.5f, -0.5f, 0.16666667f }, { 0.5f, -1.0f, 0.5f, 0.0f }, { -0.5f, 0.0f, 0.5f, 0.0f },
    { 0.16666667f, 0.6666667f, 0.16666667f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { -0.5f, 1.5f, -1.5f, 0.5f },
    { 1.0f, -2.0f, 1.0f, 0.0f }, { -0.5f, 0.0f, 0.5f, 0.0f },
};
CVec4 g_fxHitShift = { 0.0f, 0.5f, 0.0f, 0.0f };         // 0x00416190
CMatrix g_uiSplitLeft = {                                // 0x00417FE0
    { { 1.0f, 0.5f, 0.25f, 0.125f }, { 0.0f, 0.5f, 0.5f, 0.375f }, { 0.0f, 0.0f, 0.25f, 0.375f }, { 0.0f, 0.0f, 0.0f, 0.125f } },
};
CMatrix g_uiSplitRight = {                               // 0x00418020
    { { 0.125f, 0.0f, 0.0f, 0.0f }, { 0.375f, 0.25f, 0.0f, 0.0f }, { 0.375f, 0.5f, 0.5f, 0.0f }, { 0.125f, 0.25f, 0.5f, 1.0f } },
};
#include "core/startvalue.h"
CVec2f g_fe_407888 = { StartValue(480.0f), 32.0f };      // 0x00407888 (q3x: x is 640 * 0.75, stored at start-up by 0x2AAA30; it was 0)
// ==== end of data ====
