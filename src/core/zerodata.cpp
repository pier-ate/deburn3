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
struct C2DVertex { float raw[6]; C2DVertex() {} };   // cg1/render2d/render2d_006.cpp (dp1: the vectors' constructors put g_2dVerts into LTCG's block of start-up objects)
struct SBlurTune { float f00, f04, f08, f0c, f10, f14, f18, f1c; char pad20[5]; unsigned char b25; };  // render/radialblur.cpp

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
void (__cdecl *g_appCallback)(const char *, float, float, float, bool); // 0x00499E4C
S2dScratch g_2dScratch;                                  // 0x0049FAD0 (render2d_006.cpp's: some 40 harness drivers define it beside that file)
CTexture *g_2dTexture;                                   // 0x004A1B78 (the same)
C2DVertex g_2dVerts[256];                                // 0x00752F78
// ==== end of data ====
