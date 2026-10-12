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
extern const float g_k3A35C4;   // 0x003A35C4  24.0f
extern const float g_k388F08;   // 0x00388F08  22.0f
extern const float g_k395BE0;   // 0x00395BE0  128.0f
extern const float g_k395BF0;   // 0x00395BF0  232.0f
extern const float g_k3983BC;   // 0x003983BC  294.0f
extern const float g_k398CC0;   // 0x00398CC0  240.0f
extern const float g_k398378;   // 0x00398378  340.0f
extern const float g_k38875C;   // 0x0038875C  330.0f
extern const float g_k39697C;   // 0x0039697C  44.0f
extern const float g_k399654;   // 0x00399654  38.0f
extern const float g_k39CC00;   // 0x0039CC00  0.85f
extern const float g_k3A2D50;   // 0x003A2D50  2.5f
extern const float g_k39B264;   // 0x0039B264  -0.7f
extern const float g_k39B260;   // 0x0039B260  -0.9f
extern const float g_k39B258;   // 0x0039B258  -1.5f
extern const float g_k384208;   // 0x00384208  1.5258789e-05f (2^-16)
extern const float g_k3A795C;   // 0x003A795C  25.0f
extern const float g_k3A69C0;   // 0x003A69C0  0.9f
extern const float g_k39A25C;   // 0x0039A25C  1.5707964f (pi/2)
extern const float g_k395D78;   // 0x00395D78  57.29578f (RAD_TO_DEG)
extern const float g_k3A7F38;   // 0x003A7F38  0.375f
extern const float g_k3A5A58;   // 0x003A5A58  0.28f
extern const float g_k39D074;   // 0x0039D074  0.42f
extern const float g_k384A80;   // 0x00384A80  0.15f
extern const float g_k397EE0;   // 0x00397EE0  144.0f
extern const float g_k396EB0;   // 0x00396EB0  320.0f
extern const float g_k395D54;   // 0x00395D54  140.0f

#endif
