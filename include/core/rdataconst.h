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
extern const float g_k3B172C;   // 0x003B172C  FLT_MAX (opaque to LTCG: SnapToGroundShort 0x1631E0 compares from memory, esc150)
// 0x003B168C 1.0f (LTCG pool). An incomplete array, not a scalar: SetupVehicleIcon 0xF9320 matches only with
// `g_k3B168C[0]` (a scalar const object or the literal 1.0f moves its pos.x store after a spill, score 8; esc240).
extern const float g_k3B168C[];
// 0x00386EF4 0.6666667f (.rdata). Incomplete array read as [0]: AllocTrailMemory 0x380D0 (esc245).
extern const float g_k386EF4[];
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
extern const float g_k3A2D54;   // 0x003A2D54  0.65f
extern const float g_k3895C8;   // 0x003895C8  0.33f
extern const float g_k3925A4;   // 0x003925A4  1.4f
extern const float g_k3A1234;   // 0x003A1234  115.0f
extern const float g_k389CB8;   // 0x00389CB8  47.0f
extern const float g_k389CB4;   // 0x00389CB4  56.0f
extern const float g_k385A00;   // 0x00385A00  4.8f
extern const float g_k395E88;   // 0x00395E88  2.8f
extern const float g_k3A5FF0;   // 0x003A5FF0  1800.0f
extern const float g_k388E90;   // 0x00388E90  112.0f
extern const float g_k3A340C;   // 0x003A340C  10000.0f
extern const float g_k3A3408;   // 0x003A3408  5000.0f
extern const float g_k3A35E4;   // 0x003A35E4  20000.0f
extern const float g_k3A292C;   // 0x003A292C  200.0f
extern const float g_k39C514;   // 0x0039C514  1360.0f
extern const float g_k39922C;   // 0x0039922C  0.875f
extern const float g_k3A69D0;   // 0x003A69D0  65535.0f
extern const float g_k3A3360;   // 0x003A3360  3.2f
extern const float g_k3A3364;   // 0x003A3364  2.55f
extern const float g_k39A34C;   // 0x0039A34C  10240.0f
extern const float g_k39BF24;   // 0x0039BF24  3.1415927f (pi)
extern const float g_k3A1A00;   // 0x003A1A00  120.0f
extern const float g_k398DE0;   // 0x00398DE0  68.0f
extern const float g_k3A2AB4;   // 0x003A2AB4  1.45f
extern const float g_k395D58;   // 0x00395D58  2500.0f
extern const float g_k3A5FF4;   // 0x003A5FF4  2400.0f
extern const float g_k3A1248;   // 0x003A1248  0.017453292f (pi/180)
extern const float g_k3895BC;   // 0x003895BC  1.25f
extern const float g_k3879E4;   // 0x003879E4  -3.0f
extern const float g_k3B1B54;   // 0x003B1B54  0.099999994f (LTCG pool; FxSub17FFF0 0x17FFF0, esc248)
extern const float g_k3B1684;   // 0x003B1684  0.5f (LTCG pool; FxSub17FFF0 0x17FFF0, esc248)
extern const float g_k3B16A4;   // 0x003B16A4  -0.5f (LTCG pool; CFeTally::Update 0xB7E60, esc255)
extern const float g_k3B16E0;   // 0x003B16E0  0.0f (LTCG pool; CB3SatNavComponent::Func_E1F10 0xE1F10, esc250)
extern const float g_k3B16E8;   // 0x003B16E8  0.4f (LTCG pool; CB3SatNavComponent::Func_E1F10 0xE1F10, esc250)
extern const float g_k3EC95C;   // 0x003EC95C  0.75f (.data, g_sfxScaleDefaults[9]; never written; CMusicPlayerImpl::Func_1544C0, dds1)
extern const float g_k3EC960;   // 0x003EC960  0.75f (.data, g_sfxScaleDefaults[10]; read as a scalar like g_k3EC95C; CMusicPlayerImpl::Func_154800, esc259)
extern const float g_k3B16C0;   // 0x003B16C0  -1.0f (LTCG pool; PackQuat 0x117240, esc259)
extern const float g_k3B16D0;   // 0x003B16D0  0.001f (LTCG pool; PackQuat 0x117240, esc259)
extern const float g_k3B1A48;   // 0x003B1A48  511.0f (LTCG pool; PackQuat 0x117240, esc259)
extern const float g_k3B1A4C[]; // 0x003B1A4C  0.63661975f (2/pi; LTCG pool; PackQuat 0x117240 reads it twice: an incomplete array, every [0] a reload, esc259)
extern const float g_k3B1EBC;   // 0x003B1EBC  1.5259022e-05f (1/65535; LTCG pool; DrawGlobe 0xF31E0 `x * 360 * k` unfolded, esc495)
extern const float g_k389DD0;   // 0x00389DD0  0.51f (DrawGradientQuads 0x5CA10, m3b)
extern const float g_k3B174C;   // 0x003B174C  60000.0f (LTCG pool; Func_122500 0x122500 loads it well in front of its stores, m8s)

#endif
