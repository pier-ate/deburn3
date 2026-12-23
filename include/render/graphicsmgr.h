// CGraphicsManager: the global graphics manager g_graphicsManager (0x004D6170).
// Constructed by 0x3C8A0 (this in EAX); RenderWare opened by 0x3D690 (this in ESI).
// Only the fields used by decompiled code are named; offsets are from the disassembly.
#ifndef RENDER_GRAPHICSMGR_H
#define RENDER_GRAPHICSMGR_H

// Not <xtl.h>: cg1/twod.h's D3D declarations clash with it, and the race tasks need both. Users
// that touch the D3D fields include <xtl.h> themselves.
typedef unsigned long DWORD;
struct D3DSurface;
struct D3DTexture;

class CGraphicsManager
{
public:
    void Construct();                           // 0x3C8A0 (this in EAX; p245)
    void PushRenderTarget(int target);          // 0x3C810 (this in EDI, ret 4)
    void DrawScreenQuad(const struct CVec4 *colour, int mode);   // 0x2FFE0 (radialblur; this in EAX, ret 8)
    void SetView(int view);                     // 0x2F380 (radialblur; this in EDI, ret 4)
    void BeginView(int view);                   // 0x2F330 (radialblur; this in EAX, view in ECX)
    void SetSplitViews();                       // 0x2F480 (radialblur; this in ESI)
    void RenderWater(int pass);                 // 0x3D9E0 (water; this in ESI, pass in EDI)
    void Func_2EE70();                          // 0x2EE70 (radialblur; this in ESI; p79)
    void ReflectView(float height);             // 0x40500 (water; this in ESI, height on the stack, ret 4)
    void CompositeView(const float *view);      // 0x3DA90 (water; this in EAX, view record on the stack, ret 4)
    void OpenRenderWare(int videoFlags, int widescreen);   // 0x3D690 (this in ESI; neither parameter is read)

    int         m_width;                        // +0x000 640
    int         m_height;                       // +0x004 480
    int         m_bitsPerPixel;                 // +0x008 32
    char        _pad00C[1];
    bool        m_widescreen;                   // +0x00D set by Construct (0x3C8A0)
    bool        m_pal50;                        // +0x00E PAL console at 50 Hz
    char        _pad00F[0x3BC - 0xF];
    int         m_displayWidth;                 // +0x3BC 640
    int         m_displayHeight;                // +0x3C0 480
    char        _pad3C4[0x460 - 0x3C4];
    DWORD       m_blurVS;                       // +0x460 (0x004D65D0) vertex shader of the blur quads (0x39D60)
    DWORD       m_blurPS;                       // +0x464 (0x004D65D4)
    char        _pad468[0x470 - 0x468];
    DWORD       m_shapeParticleVS;              // +0x470 (0x004D65E0)
    DWORD       m_screenBlurPS;                 // +0x474 (0x004D65E4) pixel shader of the blur quads
    DWORD       m_screenBlurPS2;                // +0x478 (0x004D65E8)
    DWORD       m_trailVS;                      // +0x47C (0x004D65EC) light-trail vertex shader
    DWORD       m_trailPS;                      // +0x480 (0x004D65F0) light-trail pixel shader
    char        _pad484[0x48C - 0x484];
    DWORD       m_bloomVS_A;                    // +0x48C vertex shader of the bloom bright pass (0x3E520)
    DWORD       m_bloomVS_B;                    // +0x490 vertex shader of the bloom horizontal blur
    DWORD       m_compositeVS;                  // +0x494 (CompositeView 0x3DA90)
    DWORD       m_bloomBrightPS;                // +0x498
    DWORD       m_bloomBlurVPS;                 // +0x49C
    DWORD       m_bloomBlurHPS;                 // +0x4A0
    DWORD       m_compositePS;                  // +0x4A4 (CompositeView)
    char        _pad4A8[0x600 - 0x4A8];
    DWORD       m_viewport[4];                  // +0x600 x, y, width, height of the view (0x3E520)
    char        _pad610[0x860 - 0x610];
    D3DSurface *m_savedRenderTarget;            // +0x860
    D3DSurface *m_savedDepthStencil;            // +0x864
    D3DSurface *m_bootDepthStencil;             // +0x868 (0x3D690: the depth-stencil surface after RwEngineStart)
    D3DTexture *m_blurTextures[4];              // +0x86C (0x3D890; sizes 256..32, R5G6B5)
    D3DSurface *m_renderTargets[4];             // +0x87C level 0 of each blur texture
    int         m_renderTargetCount;            // +0x88C
    char        m_blurSurfaces[4][0x18];        // +0x890 four D3DSurface headers (0x3D890)
    char        _pad8F0[0x9A8 - 0x8F0];
    int         m_9a8;                          // +0x9A8 640 (0x3D690)
    int         m_9ac;                          // +0x9AC 448
    int         m_9b0;                          // +0x9B0
    int         m_9b4;                          // +0x9B4
    int         m_9b8;                          // +0x9B8 16
};
typedef char CheckSize_CGraphicsManager_870[sizeof(CGraphicsManager) == 0x9BC ? 1 : -1];
typedef char CheckOff_gm_depth[(int)&((CGraphicsManager *)0)->m_blurTextures == 0x86C ? 1 : -1];
typedef char CheckOff_gm_bloomPS[(int)&((CGraphicsManager *)0)->m_bloomBrightPS == 0x498 ? 1 : -1];
typedef char CheckOff_gm_viewport[(int)&((CGraphicsManager *)0)->m_viewport == 0x600 ? 1 : -1];

extern CGraphicsManager g_graphicsManager;      // 0x004D6170

#endif
