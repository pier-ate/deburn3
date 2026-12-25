// Game data that is zero or a start-up value in the file (b7x): buffers the renderer and the front end fill, and constants the game
// computes in its start-up code (StartValue makes our compiler do the same). Every extent ends at or before the next named object.
// g_carUnlocked is the start of the profile block; the block goes on behind these 0x162 bytes (0x1B5C0 copies 0x278), and its later
// parts are still objects of their own.
// Data only, and no game header: the structs carry the tags and sizes of the ones the users declare, their members do not matter here.
#include "core/startvalue.h"

typedef unsigned __int64 CgsID;
struct CVec2 { float x, y; };
struct CVec2f { float x, y; };
struct CVec4 { float x, y, z, w; };
struct CRandom { unsigned int state[2]; };                      // core/random.h
struct CTexture;
struct _D3DGAMMARAMP { unsigned char rgb[3][256]; };            // d3d8types.h
struct _D3DVIEWPORT8 { unsigned long x, y, w, h; float minZ, maxZ; };
typedef _D3DGAMMARAMP D3DGAMMARAMP;
typedef _D3DVIEWPORT8 D3DVIEWPORT8;
struct SFeCell { float a, b; bool c; };                         // frontend/screens
struct S2dScratch { float raw[0x1FC0 / 4]; };                   // cg1/twod.h
struct SStreamGroupLevel { float master, volume; };             // cg1/audioengine.h
struct CVehicleStats { int raw[0xB0 / 4]; };                    // physics/vehiclestats.h
struct SDomeVert { float x, y, z; unsigned diffuse; float u, v, u2, v2; };      // render/render_004.cpp
struct CFlareQuadVertex { float x, y, z; unsigned int colour; float u, v; };    // render/render_006.cpp
struct CFlareVertex { float raw[12]; };                         // render/flare.h
struct STrailCamHist { float raw[20]; };                        // render/trailcamhist.h
struct SShadowPosVert { float x, y, z, u, v; };                 // render/shadow.cpp
struct CFeTextRecord { int raw[20]; };                          // frontend/fetextrecord.h
struct SBoardStyle { int raw[16]; };                            // frontend/online/screens_C_vt_003ABF84.h
struct SBoardIconCtx { int raw[20]; };                          // frontend/screens
struct CFeUVRect { CVec2 uv0, uv1; };                           // frontend/C_vt_003AB5D8.h
struct CFeUvRect { float u0, v0, u1, v1; };                     // frontend/feicons.h
struct SFxFireSys { };                                          // physics/corona.h
struct SFxGlassKind { int pool; float spread, rise; };
struct SBlastTune { float force, range; };                      // vehicle/surfaces.cpp
struct C2DVertex { float raw[6]; };                             // cg1/render2d/render2d_006.cpp
struct SBlurTune { float f00, f04, f08, f0c, f10, f14, f18, f1c; char pad20[5]; unsigned char b25; };  // render/radialblur.cpp

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
bool g_carUnlocked[0x278];                               // 0x0044CFC8 (one object up to 0x44D240: 0x1B5C0 copies 0x278 bytes; n13x)
CgsID g_44D678;                                          // 0x0044D678
CgsID g_45B9B0;                                          // 0x0045B9B0
D3DGAMMARAMP g_gammaRamp;                                // 0x0045D1A8
SFeCell g_fe_467980[14];                                 // 0x00467980
CRandom g_random478A40;                                  // 0x00478A40
CVehicleStats g_vehicleStats[12];                        // 0x00479560
void (__cdecl *g_appCallback)(const char *, float, float, float, bool); // 0x00499E4C
S2dScratch g_2dScratch;                                  // 0x0049FAD0
CTexture *g_2dTexture;                                   // 0x004A1B78
D3DVIEWPORT8 g_2dViewport;                               // 0x004A1B7C
SStreamGroupLevel g_streamGroupLevels[13];               // 0x004A1BE8
float g_fe_4A2D20[60];                                   // 0x004A2D20
float g_fe_4A2E10[48];                                   // 0x004A2E10
float g_feTextBoxSize[2];                                // 0x004A3080
char g_debugVerts4A4390[0x800];                          // 0x004A4390
char g_blurSlotTable[0x350];                             // 0x004D6C90
SBlurTune g_blurTune;                                    // 0x004D6FE0
SDomeVert g_domeVerts[263];                              // 0x004D7060
CFlareQuadVertex g_flareQuad[4];                         // 0x004D9198
CFlareVertex g_flareVerts[4];                            // 0x004D9240
CFlareVertex g_flareSunVerts[4];                         // 0x004D9320
extern const CVec4 g_549280 = { 0.0f, 0.0f, 0.0f, 0.0f }; // 0x00549280
STrailCamHist g_trailCamHist[2][18];                     // 0x005492B0
SShadowPosVert g_shadowVerts[8];                         // 0x0054F058
CVec4 g_feCaptionColour;                                 // 0x00557A00
CFeTextRecord g_fe_56C850[9][5];                         // 0x0056C850
SBoardStyle g_fe_56D660;                                 // 0x0056D660
SBoardIconCtx g_fe_56DB60[8];                            // 0x0056DB60
CVec2 g_carCursorPos[2];                                 // 0x00570088
CFeUvRect g_feGlyphUvB[11];                              // 0x00572218
CFeUvRect g_feGlyphUvA[11];                              // 0x005722D8
char g_rumblePoolB[0xC0];                                // 0x005A52B0
char g_debugVerts[0x800];                                // 0x005A7770
SFxFireSys g_fxFireSys;                                  // 0x0060E200
C2DVertex g_2dVerts[256];                                // 0x00752F78
CVec4 g_blurDir = {                                      // 0x0054F230
    StartValue(25.76106f), StartValue(62.203533f), StartValue(33.300884f), StartValue(49.008846f),
};
float g_bf4A0 = StartValue(0.625f);                      // 0x0054F4A0
float g_bf480 = StartValue(0.090277776f);                // 0x0054F480
float g_bf3F4 = StartValue(0.20833333f);                 // 0x0054F3F4
float g_bf420 = StartValue(0.0f);                        // 0x0054F420
float g_bf440 = StartValue(-0.64285713f);                // 0x0054F440
float g_bf3EC = StartValue(0.41666666f);                 // 0x0054F3EC
float g_bf438 = StartValue(0.17777778f);                 // 0x0054F438
float g_hudPromptTable[3] = { StartValue(1.0f), StartValue(1.25f), StartValue(1.5f) }; // 0x0054FE20
// 21 rectangles to 0x557800 (src/ reads [0]-[8], [13], [14], [19], [20]). g_fe_557740 and g_feTitleLogoUV below are its [9] and [11] under
// their users' names: constants nobody writes, so the copies agree, but the byte-exact link needs them as places in this table.
CFeUVRect g_feIconUVs[21] = {                            // 0x005576B0
    { StartValue(0.0f), StartValue(0.0f), StartValue(1.0f), StartValue(1.0f) },
    { StartValue(0.015625f), StartValue(0.59375f), StartValue(0.34375f), StartValue(0.9375f) },
    { StartValue(0.390625f), StartValue(0.59375f), StartValue(0.53125f), StartValue(0.9375f) },
    { StartValue(0.53125f), StartValue(0.59375f), StartValue(0.390625f), StartValue(0.9375f) },
    { StartValue(0.15625f), StartValue(0.03125f), StartValue(0.484375f), StartValue(0.46875f) },
    { StartValue(0.578125f), StartValue(0.5625f), StartValue(0.78125f), StartValue(0.96875f) },
    { StartValue(0.8125f), StartValue(0.53125f), StartValue(0.96875f), StartValue(0.96875f) },
    { StartValue(0.03125f), StartValue(0.0625f), StartValue(0.078125f), StartValue(0.4375f) },
    { StartValue(0.515625f), StartValue(0.03125f), StartValue(0.734375f), StartValue(0.46875f) },
    { StartValue(0.78125f), StartValue(0.03125f), StartValue(0.953125f), StartValue(0.46875f) },
    { StartValue(0.03125f), StartValue(0.03125f), StartValue(0.96875f), StartValue(0.96875f) },
    { StartValue(0.017578125f), StartValue(0.22265625f), StartValue(1.0f), StartValue(0.79296875f) },
    { StartValue(0.04296875f), StartValue(0.18359375f), StartValue(0.826171875f), StartValue(0.95703125f) },
    { StartValue(0.0625f), StartValue(0.6875f), StartValue(0.59375f), StartValue(0.96875f) },
    { StartValue(0.0625f), StartValue(0.96875f), StartValue(0.59375f), StartValue(0.6875f) },
    { StartValue(0.65625f), StartValue(0.65625f), StartValue(0.96875f), StartValue(0.96875f) },
    { StartValue(0.65625f), StartValue(0.96875f), StartValue(0.96875f), StartValue(0.65625f) },
    { StartValue(0.0f), StartValue(0.0f), StartValue(0.375f), StartValue(0.375f) },
    { StartValue(0.0f), StartValue(0.375f), StartValue(0.375f), StartValue(0.0f) },
    { StartValue(0.3125f), StartValue(0.0f), StartValue(0.5f), StartValue(0.65625f) },
    { StartValue(0.5f), StartValue(0.0f), StartValue(0.3125f), StartValue(0.65625f) },
};
int g_fe_557740[4] = {                                   // 0x00557740
    StartValue((int)0x3F480000), StartValue((int)0x3D000000), StartValue((int)0x3F740000), StartValue((int)0x3EF00000),
};
CVec2 g_feTitleLogoUV[2] = {                             // 0x00557760
    { StartValue(0.017578125f), StartValue(0.22265625f) }, { StartValue(1.0f), StartValue(0.79296875f) },
};
int g_fe_56FD30[4] = {                                   // 0x0056FD30
    StartValue((int)0x00000000), StartValue((int)0x3E000000), StartValue((int)0x3F200000), StartValue((int)0x3E400000),
};
CVec2f g_fe_570D40 = { StartValue(80.0f), StartValue(115.2f) }; // 0x00570D40
float g_fe_57109C = StartValue(2.5f);                    // 0x0057109C
float g_fe_571124 = StartValue(0.39999998f);             // 0x00571124
float g_fe_5710F0 = StartValue(2.5000002f);              // 0x005710F0
int g_fe_572044 = StartValue((int)0xC37C0000);           // 0x00572044
float g_fe_572104[9] = {                                 // 0x00572104
    StartValue(321.0f), StartValue(321.0f), StartValue(321.0f), StartValue(321.0f), StartValue(321.0f),
    StartValue(321.0f), StartValue(529.0f), StartValue(321.0f), StartValue(321.0f),
};
CVec2 g_feFlagUv3[2] = {                                 // 0x005723F8
    { StartValue(0.5625f), StartValue(0.0f) }, { StartValue(0.9375f), StartValue(0.9375f) },
};
CVec2 g_feFlagUv2[2] = {                                 // 0x005723C0
    { StartValue(0.9375f), StartValue(0.0f) }, { StartValue(0.5625f), StartValue(0.9375f) },
};
CVec2 g_feFlagUv0[2] = {                                 // 0x005723A8
    { StartValue(0.0f), StartValue(0.75f) }, { StartValue(0.46875f), StartValue(0.0f) },
};
CVec2 g_feFlagUv1[2] = {                                 // 0x00572410
    { StartValue(0.0f), StartValue(0.0f) }, { StartValue(0.46875f), StartValue(0.75f) },
};
float g_feFlagBoxSize = StartValue(32.0f);               // 0x00572428
CVec2 g_feFlagCellK2 = { StartValue(0.375f), StartValue(0.46875f) }; // 0x00572438
CVec2 g_feFlagCellK0 = { StartValue(0.46875f), StartValue(0.375f) }; // 0x005723D0
CVec2 g_feFlagCellK3 = { StartValue(0.625f), StartValue(0.265625f) }; // 0x00572440
CVec2 g_feFlagCellK1 = { StartValue(0.265625f), StartValue(0.625f) }; // 0x005723E8
CVec4 g_feMenuPulseColour = { StartValue(0.2f), StartValue(0.2f), StartValue(0.2f), StartValue(0.16f) }; // 0x00572470
float g_textShadowScale = StartValue(0.0315f);           // 0x00572528
float g_textGlowShiftX = StartValue(0.0224f);            // 0x0057254C
float g_textGlowShiftY = StartValue(0.0112f);            // 0x00572530
float g_feBevelSize = StartValue(1.0f);                  // 0x005726C8
float g_feBarUV[12] = {                                  // 0x0057284C
    StartValue(0.03125f), StartValue(0.453125f), StartValue(0.46875f), StartValue(123.72373f),
    StartValue(2.3283064e-10f), StartValue(98.498505f), StartValue(0.0f), StartValue(0.03125f), StartValue(0.03125f),
    StartValue(0.421875f), StartValue(0.46875f), StartValue(22.352f),
};
float g_5A8070 = StartValue(24.5872f);                   // 0x005A8070
SBlastTune g_blastTable[66] = {                          // 0x005A8D18
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.5f), StartValue(25.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.5f), StartValue(25.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.5f), StartValue(25.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.5f), StartValue(25.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.5f), StartValue(25.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(4.5f), StartValue(65.0f) }, { StartValue(2.0f), StartValue(15.0f) },
    { StartValue(2.0f), StartValue(15.0f) }, { StartValue(2.5f), StartValue(25.0f) },
    { StartValue(2.5f), StartValue(25.0f) }, { StartValue(2.5f), StartValue(25.0f) },
    { StartValue(3.0f), StartValue(35.0f) }, { StartValue(3.0f), StartValue(35.0f) },
    { StartValue(3.0f), StartValue(35.0f) }, { StartValue(3.5f), StartValue(45.0f) },
    { StartValue(3.5f), StartValue(45.0f) }, { StartValue(3.5f), StartValue(45.0f) },
};
SFxGlassKind g_fxGlassKinds[4] = {                       // 0x0060DFE0
    { StartValue((int)0x00000000), StartValue(8.0f), StartValue(8.0f) },
    { StartValue((int)0x00000001), StartValue(16.0f), StartValue(18.0f) },
    { StartValue((int)0x00000002), StartValue(3.0f), StartValue(20.0f) },
    { StartValue((int)0x00000003), StartValue(8.0f), StartValue(20.0f) },
};
float g_scoreStartArg60E5CC = StartValue(22.352f);       // 0x0060E5CC
// ==== end of data ====
