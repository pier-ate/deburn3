// Game data that is zero or a start-up value in the file (b7x): buffers the renderer and the front end fill, and constants the game
// computes in its start-up code (StartValue makes our compiler do the same). Every extent ends at or before the next named object.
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
struct SFeCell { float a, b; bool c; };                         // frontend/online/screens_C_vt_003ABF04.h
struct S2dScratch { float raw[0x1FC0 / 4]; };                   // cg1/twod.h
struct SStreamGroupLevel { float master, volume; };             // cg1/audioengine.h
struct CVehicleStats { int raw[0xB0 / 4]; };                    // physics/vehiclestats.h
struct SDomeVert { float x, y, z; unsigned diffuse; float u, v, u2, v2; };      // render/render_004.cpp
struct CFlareQuadVertex { float x, y, z; unsigned int colour; float u, v; };    // render/render_006.cpp
struct CFlareVertex { float raw[12]; };                         // render/flare.h
struct STrailCamHist { float raw[20]; };                        // render/trailcamhist.h
struct SShadowPosVert { float x, y, z, u, v; };                 // render/shadow.cpp
struct CFeTextRecord { int raw[20]; };                          // frontend/fetextrecord.h
struct SFeStyle { int raw[16]; };                               // frontend/online/screens_C_vt_003ABF04.h
struct SBoardIconCtx { int raw[20]; };                          // frontend/screens
struct CFeUVRect { CVec2 uv0, uv1; };                           // frontend/C_vt_003AB5D8.h
struct CFeUvRect { float u0, v0, u1, v1; };                     // frontend/feicons.h
struct SFxFireSys { };                                          // physics/corona.h
struct SFxGlassKind { int pool; float spread, rise; };
struct C2DVertex { float raw[6]; };                             // cg1/render2d/render2d_006.cpp
struct SBlurTune { float f00, f04, f08, f0c, f10, f14, f18, f1c; char pad20[5]; unsigned char b25; };  // render/radialblur.cpp

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "profile/calculateddata.h"
CB3ProfileCalculatedData g_calculatedData;               // 0x0044CFC8
SFeCell g_fe_467980[14];                                 // 0x00467980
void (__cdecl *g_appCallback)(const char *, float, float, float, bool); // 0x00499E4C
S2dScratch g_2dScratch;                                  // 0x0049FAD0 (render2d_006.cpp's: some 40 harness drivers define it beside that file)
CTexture *g_2dTexture;                                   // 0x004A1B78 (the same)
SStreamGroupLevel g_streamGroupLevels[13];               // 0x004A1BE8
float g_fe_4A2D20[60];                                   // 0x004A2D20
float g_fe_4A2E10[48];                                   // 0x004A2E10
float g_feTextBoxSize[2];                                // 0x004A3080
SDomeVert g_domeVerts[263];                              // 0x004D7060
CFlareVertex g_flareSunVerts[4];                         // 0x004D9320
extern const CVec4 g_549280 = { 0.0f, 0.0f, 0.0f, 0.0f }; // 0x00549280
STrailCamHist g_trailCamHist[2][18];                     // 0x005492B0
SShadowPosVert g_shadowVerts[8];                         // 0x0054F058
CFeTextRecord g_fe_56C850[9][5];                         // 0x0056C850
SFeStyle g_fe_56D660;                                    // 0x0056D660
SBoardIconCtx g_fe_56DB60[8];                            // 0x0056DB60
CVec2 g_carCursorPos[2];                                 // 0x00570088
CFeUvRect g_feGlyphUvB[11];                              // 0x00572218
CFeUvRect g_feGlyphUvA[11];                              // 0x005722D8
C2DVertex g_2dVerts[256];                                // 0x00752F78
// g_iconRects (0x5576B0, 21 rectangles to 0x557800) is in frontend/carslots.cpp. g_fe_557740 and g_feTitleLogoUV below are its
// [9] and [11] under their users' names: constants nobody writes, so the copies agree, but the byte-exact link needs them as
// places in this table.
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
int g_fe_572044 = StartValue((int)0xC37C0000);           // 0x00572044
float g_fe_572104[9] = {                                 // 0x00572104
    StartValue(321.0f), StartValue(321.0f), StartValue(321.0f), StartValue(321.0f), StartValue(321.0f),
    StartValue(321.0f), StartValue(529.0f), StartValue(321.0f), StartValue(321.0f),
};
// ==== end of data ====
