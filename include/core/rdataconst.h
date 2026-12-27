// Float constants that the game reads from one particular address (`movss xmm0,[0x3A69C4]`), where it has many copies of
// the same value. The names carry the address (g_k<hex>); the text behind each is its value. The code uses the readable
// names at the end of this file.
//
// Most are constants of some file's header constants (core/consts/readme.h). "Pool" ones are float literals that the
// linker collected (0x3B1684-0x3B2354); they are named here where the function named needs a read from memory.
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
extern const float g_k3A5600;   // 0x003A5600  0.8f
extern const float g_k38994C;   // 0x0038994C  2.2369363f (m/s to mph)
extern const float g_k3A69BC;   // 0x003A69BC  0.05f
extern const float g_k3A69B8;  // 0x003A69B8  0.95f
extern const float g_k39B2B0;   // 0x0039B2B0  0.35f
extern const float g_k387C04;   // 0x00387C04  0.06f
extern const float g_k3B172C;   // 0x003B172C  FLT_MAX (SnapToGroundShort 0x1631E0 must compare with it in memory)
// 0x003B168C 1.0f (pool). Must be an array read as [0], not a scalar: SetupVehicleIcon 0xF9320 needs it.
extern const float g_k3B168C[];
// 0x00386EF4 0.6666667f. Must be an array read as [0]: AllocTrailMemory 0x380D0 needs it.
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
extern const float krBoardTextScale;    // 0x003925A4  1.4f (boardinput.cpp)
#define g_k3925A4 krBoardTextScale      // the same object, for readers that have nothing to do with the board
extern const float g_k3A1234;   // 0x003A1234  115.0f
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
extern const float g_k395D58;   // 0x00395D58  2500.0f
extern const float g_k3A1248;   // 0x003A1248  0.017453292f (pi/180)
extern const float g_k3879E4;   // 0x003879E4  -3.0f
extern const float g_k3B1B54;   // 0x003B1B54  0.099999994f (pool; SpawnCrashSmokeTrail 0x17FFF0)
extern const float g_k3B1684;   // 0x003B1684  0.5f (pool; SpawnCrashSmokeTrail 0x17FFF0)
extern const float g_k3B16A4;   // 0x003B16A4  -0.5f (pool; CFeTally::Update 0xB7E60)
extern const float g_k3B16E0;   // 0x003B16E0  0.0f (pool; CB3SatNavComponent::Update 0xE1F10)
extern const float g_k3B16E8;   // 0x003B16E8  0.4f (pool; CB3SatNavComponent::Update 0xE1F10)
extern const float g_k3EC95C;   // 0x003EC95C  0.75f (.data, g_sfxScaleDefaults[9]; never written; CMusicPlayerImpl::UpdateMenuMusic)
extern const float g_k3EC960;   // 0x003EC960  0.75f (.data, g_sfxScaleDefaults[10]; read as a scalar like g_k3EC95C; CMusicPlayerImpl::UpdatePreRaceMusic)
extern const float g_k3B16C0;   // 0x003B16C0  -1.0f (pool; PackQuat 0x117240)
extern const float g_k3B16D0;   // 0x003B16D0  0.001f (pool; PackQuat 0x117240)
extern const float g_k3B1A4C[]; // 0x003B1A4C  0.63661975f (2/pi; pool; PackQuat 0x117240 must load it twice: hence the array)
extern const float g_k3B1EBC;   // 0x003B1EBC  1.5259022e-05f (1/65535; pool; DrawGlobe 0xF31E0 `x * 360 * k` must not be folded)
extern const float g_k389DD0;   // 0x00389DD0  0.51f (DrawGradientQuads 0x5CA10)
extern const float g_k3B174C;   // 0x003B174C  60000.0f (pool; ConstructVehiclePhysics 0x122500 loads it well in front of its stores)

// Readable names for the constants above. They are macros because the objects must keep the names with the address: the
// linker's order depends on them, and the tools read the address from them. A plain number, or a constant of the same
// value from core/consts (those are called kr..: krTenth, krDegToRad), is another object and gives other code.
#define kDegToRad           g_k3A1248       // pi / 180
#define kRadToDeg           g_k395D78       // 180 / pi
#define kPiRadians          g_k39BF24       // pi
#define kHalfPi             g_k39A25C       // pi / 2
#define kMpsToMph           g_k38994C       // 2.2369363
#define kNearZero           g_k384208       // 2^-16: what is this small counts as nothing
#define kFloatMax           g_k3B172C       // FLT_MAX
#define kMinusThree         g_k3879E4
#define kMinusOne           g_k3B16C0
#define kMinusHalf          g_k3B16A4
#define kZero               g_k3B16E0
#define kThousandth         g_k3B16D0       // 0.001
#define kHundredth          g_k3A7ED8       // 0.01
#define kTwentieth          g_k3A69BC       // 0.05
#define kPoint06            g_k387C04       // 0.06
#define kJustBelowTenth     g_k3B1B54       // 0.099999994
#define kTenth              g_k3A69C4       // 0.1
#define kPoint15            g_k384A80       // 0.15, also the dead zone of the pads' sticks
#define kFifth              g_k3A69B4       // 0.2
#define kPoint28            g_k3A5A58       // 0.28
#define kPoint35            g_k39B2B0       // 0.35
#define kThreeEighths       g_k3A7F38       // 0.375
#define kPoint4             g_k3B16E8       // 0.4
#define kPoint42            g_k39D074       // 0.42
#define kHalf               g_k3B1684       // 0.5
#define kTwoThirds          g_k386EF4[0]
#define kPoint8             g_k3A5600       // 0.8
#define kPoint85            g_k39CC00       // 0.85
#define kPoint9             g_k3A69C0       // 0.9
#define kPoint95            g_k3A69B8       // 0.95
#define kUnity              g_k3B168C[0]    // 1.0
#define kOnePoint4          g_k3925A4       // 1.4
#define kTen                g_k3A7F34
#define kTwenty             g_k3A7950
#define kTwentyTwo          g_k388F08
#define kTwentyFour         g_k3A35C4
#define kTwentyFive         g_k3A795C
#define kThirty             g_k3A7964
#define kHundred            g_k3A2928
#define k120                g_k3A1A00
#define k128                g_k395BE0
#define k200                g_k3A292C
#define k240                g_k398CC0
#define k320                g_k396EB0
#define k500                g_k3A2808
#define k5000               g_k3A3408
#define k10000              g_k3A340C
#define k10240              g_k39A34C
#define k20000              g_k3A35E4
#define k60000              g_k3B174C
#define k65535              g_k3A69D0

#endif
