// The passes that draw a view (src/render/water.cpp): the block of matrices and shader constants of the current view, the
// environment cube maps the cars reflect, the bloom, the blur at speed and the water textures.
#ifndef RENDER_WATER_H
#define RENDER_WATER_H

// A render view as 0x405F0 sees it: a 0x174-byte block of camera state at +0x500 (view and
// projection matrices first, then the vertex-shader constants at +0x5C0) with a saved copy of the
// block at +0x6E0.
struct SWaterView
{
    char  pad0[0x500];
    float view[16];                     // +0x500
    float proj[16];                     // +0x540
    float viewProj[16];                 // +0x580
    float vsConst[45];                  // +0x5C0 (to the end of the block at +0x674)
    char  pad674[0x6E0 - 0x674];
    char  saved[0x174];                 // +0x6E0 copy of the block
    char  pad854[0x9C4 - 0x854];
    int   dirty;                        // +0x9C4 set to 0x900 once the transforms are up to date
};

struct CFeViewRecord;
void FeViewDrawPasses(CFeViewRecord *rec);                // 0x42AD0 (record in EAX)
void __stdcall SetViewTransforms(SWaterView *view);     // 0x405F0 (ret 4)
void __stdcall NormaliseLook(struct CMatrix *m);        // 0x40AE0 (ret 4)
void __stdcall RestoreBackBuffer(class CGraphicsManager *gm);   // 0x402C0 (ret 4)

// 0x40660: refreshes the shader-constant block of the manager at +0x500
// from the active render target's description (block in EDX, manager pushed, ret 4). Must keep gm before block, for 0x3D9E0.
class CGraphicsManager;
void __stdcall UpdateViewBlock(CGraphicsManager *gm, void *block);

// 0x40310: builds the texture-projection matrix `out` from the camera matrix `cam` (EAX,
// ECX) and the manager (pushed, ret 4; it reads the target size floats at +0x9A0/+0x9A4).
void __stdcall BuildTexProjMatrix(const struct CMatrix *cam, class CGraphicsManager *gm, struct CMatrix *out);

// The off-screen cube-map probe the manager owns at +0x9D0 (0x40B90 fills it):
// a 90 degree projection, a 128x128 cube texture, a depth surface and the six face surfaces.
struct D3DCubeTexture;
struct D3DSurface;
struct SCubeProbe
{
    float           proj[16];           // +0x00 XGMatrixPerspectiveFovLH(pi/2, 1, 0.2, 10000)
    float           view[16];           // +0x40 the view of the current face
    float           camera[16];         // +0x80 and its camera matrix
    D3DCubeTexture *cube;               // +0xC0
    D3DSurface     *depth;              // +0xC4
    D3DSurface     *faces[6];           // +0xC8
};
void __stdcall InitCubeProbe(SCubeProbe *probe);        // 0x40B90 (ret 4)

// 0x40CF0 (face in EAX, probe and position pushed, ret 8).
struct CVec4;
void __stdcall SetCubeFaceView(SCubeProbe *probe, const CVec4 *pos, int face);

// 0x3FEE0 (stdcall, ret 8): the lobby scene's environment cube map; caller 0x1AE6F0.
void __stdcall RenderLobbyCube(class CGraphicsManager *gm, const CVec4 *pos);
// 0x3FA20 (stdcall, ret 0xC): the race version, per view; caller 0x1AE340 (pos = racer + 0x12B810).
void __stdcall RenderEnvCube(class CGraphicsManager *gm, const CVec4 *pos, int view);

// 0x3E520 (stdcall, ret 0xC): the view's bloom texture; callers 0x1AE340 and 0x1AE6F0 (view = current view + 0x50).
void __stdcall RenderBloom(class CGraphicsManager *gm, const float *view, unsigned char noTrail);

// 0x40820 (stdcall, ret 4): loads the water textures into the 18-entry array.
struct CTexture;
bool __stdcall LoadWaterTextures(CTexture **out);

// The render states of two passes.
void SetPlainTexturedPassStates();                   // 0x41270
void SetWaterBlurPassStates();                       // 0x40F90

#endif
