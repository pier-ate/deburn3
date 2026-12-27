# Matching notes: include/core/rdataconst.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Named const float objects in the game's .rdata (p576, esc62 "literal vs const object").

Where the game reads a float constant from one of these objects (`movss xmm0,[0x3A69C4]`) rather than from the
LTCG float pool (0x3B1684-0x3B2354), our code references the object too. The names carry their address
(g_k<hex>), so the final link aliases them to the original .rdata (mvplink.resolve: placeholder names);
harness drivers define the ones they use (`extern const float g_k3A69C4 = 0.1f;`).

`extern const float g_k3B172C;`
0x003B172C  FLT_MAX (opaque to LTCG: SnapToGroundShort 0x1631E0 compares from memory, esc150)

0x003B168C 1.0f (LTCG pool). An incomplete array, not a scalar: SetupVehicleIcon 0xF9320 matches only with
`g_k3B168C[0]` (a scalar const object or the literal 1.0f moves its pos.x store after a spill, score 8; esc240).

0x00386EF4 0.6666667f (.rdata). Incomplete array read as [0]: AllocTrailMemory 0x380D0 (esc245).

`#define g_k3925A4 krBoardTextScale`
(q34x) one object: the name of the readers that have nothing to do with the board

`extern const float g_k3B1B54;`
0x003B1B54  0.099999994f (LTCG pool; FxSub17FFF0 0x17FFF0, esc248)

`extern const float g_k3B1684;`
0x003B1684  0.5f (LTCG pool; FxSub17FFF0 0x17FFF0, esc248)

`extern const float g_k3B16A4;`
0x003B16A4  -0.5f (LTCG pool; CFeTally::Update 0xB7E60, esc255)

`extern const float g_k3B16E0;`
0x003B16E0  0.0f (LTCG pool; CB3SatNavComponent::Func_E1F10 0xE1F10, esc250)

`extern const float g_k3B16E8;`
0x003B16E8  0.4f (LTCG pool; CB3SatNavComponent::Func_E1F10 0xE1F10, esc250)

`extern const float g_k3EC960;`
0x003EC960  0.75f (.data, g_sfxScaleDefaults[10]; read as a scalar like g_k3EC95C; CMusicPlayerImpl::Func_154800, esc259)

`extern const float g_k3B16C0;`
0x003B16C0  -1.0f (LTCG pool; PackQuat 0x117240, esc259)

`extern const float g_k3B16D0;`
0x003B16D0  0.001f (LTCG pool; PackQuat 0x117240, esc259)

`extern const float g_k3B1A4C[];`
0x003B1A4C  0.63661975f (2/pi; LTCG pool; PackQuat 0x117240 reads it twice: an incomplete array, every [0] a reload, esc259)

`extern const float g_k3B1EBC;`
0x003B1EBC  1.5259022e-05f (1/65535; LTCG pool; DrawGlobe 0xF31E0 `x * 360 * k` unfolded, esc495)

`extern const float g_k389DD0;`
0x00389DD0  0.51f (DrawGradientQuads 0x5CA10, m3b)

`extern const float g_k3B174C;`
0x003B174C  60000.0f (LTCG pool; Func_122500 0x122500 loads it well in front of its stores, m8s)
