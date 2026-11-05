// esc486: the three .data unit axes 0x1084E0 copies into box C (0x0040A5B0 (1,0,0,0), 0x0040A5C0 (0,1,0,0),
// 0x0040A5D0 (0,0,1,0); `movaps xmm,[0x40a5b0]` at 0x1085F8..). Compiled without /GL so LTCG cannot fold them.
#include <xmmintrin.h>
// extern "C": src declares it as CVec4[3] (a C++ name would differ by type).
extern "C" __declspec(align(16)) float g_satUnitAxes[3][4] = { { 1.0f, 0.0f, 0.0f, 0.0f },
                                                          { 0.0f, 1.0f, 0.0f, 0.0f },
                                                          { 0.0f, 0.0f, 1.0f, 0.0f } };
