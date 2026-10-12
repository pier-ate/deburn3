// Named const float objects in the game's .rdata (p576, esc62 "literal vs const object").
//
// Where the game reads a float constant from one of these objects (`movss xmm0,[0x3A69C4]`) rather than from the
// LTCG float pool (0x3B1684-0x3B2354), our code references the object too. The names carry their address
// (g_k<hex>), so the final link aliases them to the original .rdata (mvplink.resolve: placeholder names);
// harness drivers define the ones they use (`extern const float g_k3A69C4 = 0.1f;`).
#ifndef CORE_RDATACONST_H
#define CORE_RDATACONST_H

extern const float g_k3A69C4;   // 0x003A69C4  0.1f
extern const float g_k3A2928;   // 0x003A2928  100.0f
extern const float g_k3A69B4;   // 0x003A69B4  0.2f
extern const float g_k3A7F34;   // 0x003A7F34  10.0f
extern const float g_k3A7950;   // 0x003A7950  20.0f
extern const float g_k3A7964;   // 0x003A7964  30.0f
extern const float g_k3A2808;   // 0x003A2808  500.0f
extern const float g_k3A7ED8;   // 0x003A7ED8  0.01f
extern const float g_k3A55F8;   // 0x003A55F8  0.75f
extern const float g_k3A5600;   // 0x003A5600  0.8f
extern const float g_k38994C;   // 0x0038994C  2.2369363f (m/s to mph)
extern const float g_k3A69BC;   // 0x003A69BC  0.05f
extern const float g_k3A69B8;  // 0x003A69B8  0.95f
extern const float g_k39B2B0;   // 0x0039B2B0  0.35f
extern const float g_k387C04;   // 0x00387C04  0.06f
extern const float g_k3B03EC;   // 0x003B03EC  1.8f

#endif
