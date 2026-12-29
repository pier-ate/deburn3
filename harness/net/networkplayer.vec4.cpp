// Out-of-line CVec4/CMatrix/Max copies (0x115C0, 0x11640, 0x116E0, 0x11900, 0x11510) as real callees
// of 0xFF830 / 0x102810 (p269_net): the game calls them out of line.
#pragma inline_depth(0)
#define OWN_g_firstPlayerCar            // (b6x) config/inobject_keep.txt
#include "../../src/core/vec4.cpp"
