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
extern const CVec4 g_vecX = { 1.0f, 0.0f, 0.0f, 0.0f };  // 0x003F8110
extern const CVec4 g_vecY = { 0.0f, 1.0f, 0.0f, 0.0f };  // 0x003F8120
extern const CVec4 g_vecZ = { 0.0f, 0.0f, 1.0f, 0.0f };  // 0x003F8130
CVec4 g_feRowColours[3] = {                              // 0x004054B0
    { 0.76862746f, 0.24705882f, 0.30588236f, 1.0f }, { 0.8235294f, 0.43137255f, 0.47058824f, 1.0f },
    { 0.5019608f, 0.14509805f, 0.18039216f, 1.0f },
};
// (q31x) The CVec2 ones went to the files that use them (hudsigns, C_vt_003AB560, C_vt_003AB4E0, render_001) as CVec2 x(..): two numbers
// need no __m128, so LTCG runs that constructor itself. The CVec4 ones below wait for CVec4F declarations in their headers.
CVec4 g_boxClipMin = { 1000.0f, 1000.0f, 1000.0f, 0.0f }; // 0x0040A5E0
CVec4 g_boxClipMax = { -1000.0f, -1000.0f, -1000.0f, 0.0f }; // 0x0040A5F0
CVec4 g_vecUp = { 0.0f, 1.0f, 0.0f, 0.0f };              // 0x0040A8C0
CVec4 g_debrisScaleA = { 1.0f, 4.0f, 1.0f, 0.0f };       // 0x0040AF40
CVec4 g_debrisScaleB = { 1.0f, 0.0f, 1.0f, 0.0f };       // 0x0040AF50
CVec4 g_partProbeAxis[4] = {                             // 0x0040AFA0
    { 1.0f, 0.0f, 0.5f, 0.0f }, { 1.0f, 1.0f, 0.5f, 0.0f }, { 0.0f, 0.0f, 0.5f, 0.0f }, { 0.0f, 1.0f, 0.5f, 0.0f },
};
CVec4 g_partProbeT[7] = {                                // 0x0040B050
    { 1.0f, 0.0f, 1.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 0.0f, 1.0f, 1.0f, 0.0f },
    { 1.0f, 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f },
};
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
// ==== end of data ====
