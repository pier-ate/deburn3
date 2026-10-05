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

    char        _pad0[0x470];
    DWORD       m_shapeParticleVS;              // +0x470 (0x004D65E0)
    DWORD       m_screenBlurPS;                 // +0x474 (0x004D65E4) pixel shader of the blur quads
    DWORD       m_screenBlurPS2;                // +0x478 (0x004D65E8)
    DWORD       m_trailVS;                      // +0x47C (0x004D65EC) light-trail vertex shader
    DWORD       m_trailPS;                      // +0x480 (0x004D65F0) light-trail pixel shader
    char        _pad484[0x860 - 0x484];
    D3DSurface *m_savedRenderTarget;            // +0x860
    D3DSurface *m_savedDepthStencil;            // +0x864
    char        _pad868[0x86C - 0x868];
    D3DTexture *m_blurTextures[4];              // +0x86C (0x3D890; sizes 256..32, R5G6B5)
    D3DSurface *m_renderTargets[4];             // +0x87C level 0 of each blur texture
    int         m_renderTargetCount;            // +0x88C
    char        m_blurSurfaces[4][0x18];        // +0x890 four D3DSurface headers (0x3D890)
};
typedef char CheckSize_CGraphicsManager_870[sizeof(CGraphicsManager) == 0x8F0 ? 1 : -1];

extern CGraphicsManager g_graphicsManager;      // 0x004D6170

#endif
