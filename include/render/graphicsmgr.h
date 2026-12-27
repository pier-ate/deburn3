// The graphics manager g_graphicsManager (0x004D6170): screen size, render targets, shaders and fonts, and the current view.
// Constructed by 0x3C8A0 (this in EAX); RenderWare opened by 0x3D690 (this in ESI).
#ifndef RENDER_GRAPHICSMGR_H
#define RENDER_GRAPHICSMGR_H

// Not <xtl.h>: cg1/twod.h's D3D declarations clash with it, and the race tasks need both. Users
// that touch the D3D fields include <xtl.h> themselves.
typedef unsigned long DWORD;
struct D3DSurface;
struct D3DTexture;
struct CFont;
class CViewCamera;
#include "core/vec2.h"

// The graphics manager; there is one.
class CGraphicsManager
{
public:
    void Construct();                           // 0x3C8A0 (this in EAX)
    void PushRenderTarget(int target);          // 0x3C810 (this in EDI, ret 4)
    void DrawScreenQuad(const struct CVec4 *colour, int mode);   // 0x2FFE0 (radialblur; this in EAX, ret 8)
    void SetView(int view);                     // 0x2F380 (radialblur; this in EDI, ret 4)
    void BeginView(int view);                   // 0x2F330 (radialblur; this in EAX, view in ECX)
    void SetSplitViews();                       // 0x2F480 (radialblur; this in ESI)
    void RenderWater(int pass);                 // 0x3D9E0 (water; this in ESI, pass in EDI)
    void FreeViewTargets();                          // 0x2EE70 (this in ESI)
    void ReflectView(float height);             // 0x40500 (water; this in ESI, height on the stack, ret 4)
    void CompositeView(const float *view);      // 0x3DA90 (water; this in EAX, view record on the stack, ret 4)
    void OpenRenderWare(int videoFlags, int widescreen);   // 0x3D690 (this in ESI; neither parameter is read)

    int         m_width;                        // +0x000 640
    int         m_height;                       // +0x004 480
    int         m_bitsPerPixel;                 // +0x008 32
    char        _pad00C[1];
    bool        m_widescreen;                   // +0x00D set by Construct (0x3C8A0)
    bool        m_pal50;                        // +0x00E PAL console at 50 Hz
    bool        m_hudWideBar;                   // +0x00F
    CFont      *m_font;                         // +0x010 the game's bitmap fonts
    CFont      *m_fontTitle;                    // +0x014
    CFont      *m_fontSmall;                    // +0x018
    float       m_screenAccumX;                 // +0x01C running sum of the screen adjustment's changes
    float       m_screenAccumY;                 // +0x020
    char        _pad024[4];
    CVec2       m_screenOffset;                 // +0x028 the options screen's TV alignment
    CVec2       m_screenLast;                   // +0x030 its last value
    char        _pad038[0x54 - 0x38];
    bool        m_viewHasWorld;                 // +0x054
    char        _pad055[0x5D - 0x55];
    unsigned char m_trafficDrawOn;              // +0x05D
    bool        m_raceCarDrawOn;                // +0x05E (0x18DE00)
    unsigned char m_5f;                         // +0x05F the shadows under the cars are drawn (DrawBlobShadows)
    char        _pad060[0x62 - 0x60];
    bool        m_feViewPasses;                 // +0x062
    unsigned char m_hudOn;                      // +0x063 the display in a race
    unsigned char m_coronaPassOn;               // +0x064 corona / fx pass enabled
    char        _pad065[3];
    float       m_raceCarLodNear;               // +0x068 the distances where a racer's car changes to a coarser model
    float       m_raceCarLodMid;                // +0x06C
    float       m_raceCarLodFar;                // +0x070
    float       m_trafficLodFar;                // +0x074
    float       m_trafficLodNear;               // +0x078
    char        _pad07C[0x368 - 0x7C];
    int         m_rwCamera;                     // +0x368 the RwCamera of the full screen (RwCameraSetup's first argument)
    char        _pad36C[0x3B0 - 0x36C];
    CViewCamera *m_currentView;                 // +0x3B0
    void       *m_currentView2;                 // +0x3B4 the view's effect record (CFeViewRecord, CBoostEffectView), 0 = none
    char        _pad3B8[4];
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
    char        _pad4A8[0x4F0 - 0x4A8];
    int         m_texAnimPhase;                 // +0x4F0 0..16
    int         m_texAnimTick;                  // +0x4F4
    int         m_blurSourceWidth;              // +0x4F8 640 (the blur passes draw into half of this)
    int         m_blurSourceHeight;             // +0x4FC 480
    // The view block: matrices and constants of the view being drawn (UpdateViewBlock 0x40660).
    float       m_viewMatrix[16];               // +0x500 world to view
    float       m_projMatrix[16];               // +0x540
    float       m_shadowMatrix[16];             // +0x580
    float       m_shadowConst[4];               // +0x5C0
    char        _pad5D0[0x600 - 0x5D0];
    DWORD       m_viewport[4];                  // +0x600 x, y, width, height of the view (0x3E520)
    char        _pad610[0x660 - 0x610];
    float       m_eye[4];                       // +0x660 the place of the camera
    char        _pad670[0x680 - 0x670];
    char        m_viewFrustum[0x860 - 0x680];   // +0x680 a CFrustumPlanes (cg1/frustum.h) and more
    D3DSurface *m_savedRenderTarget;            // +0x860
    D3DSurface *m_savedDepthStencil;            // +0x864
    D3DSurface *m_bootDepthStencil;             // +0x868 (0x3D690: the depth-stencil surface after RwEngineStart)
    D3DTexture *m_blurTextures[4];              // +0x86C (0x3D890; sizes 256..32, R5G6B5)
    D3DSurface *m_renderTargets[4];             // +0x87C level 0 of each blur texture
    int         m_renderTargetCount;            // +0x88C
    char        m_blurSurfaces[4][0x18];        // +0x890 four D3DSurface headers (0x3D890)
    char        _pad8F0[0x990 - 0x8F0];
    int         m_viewX;                        // +0x990 the rectangle of the view being drawn
    int         m_viewY;                        // +0x994
    int         m_viewWidth;                    // +0x998
    int         m_viewHeight;                   // +0x99C
    float       m_viewWindowX;                  // +0x9A0 the RenderWare camera's view window (tangent of half the angle)
    float       m_viewWindowY;                  // +0x9A4
    int         m_9a8;                          // +0x9A8 640 (0x3D690)
    int         m_9ac;                          // +0x9AC 448
    int         m_safeAreaLeft;                 // +0x9B0
    int         m_safeAreaRight;                // +0x9B4
    int         m_safeAreaTop;                  // +0x9B8 16
    int         m_netClock;                     // +0x9BC the clock CB3Game::Update copies to g_frameCountNext
    bool        m_feClearedFlag;                // +0x9C0
    DWORD       m_rsDefault93;                  // +0x9C4 value of render state 0x93 outside the passes that change it
};
typedef char CheckSize_CGraphicsManager[sizeof(CGraphicsManager) == 0x9C8 ? 1 : -1];     // ReflectView 0x40500 reaches +0x9C7
typedef char CheckOff_gm_view[(int)&((CGraphicsManager *)0)->m_currentView == 0x3B0 ? 1 : -1];
typedef char CheckOff_gm_shadow[(int)&((CGraphicsManager *)0)->m_shadowMatrix == 0x580 ? 1 : -1];
typedef char CheckOff_gm_depth[(int)&((CGraphicsManager *)0)->m_blurTextures == 0x86C ? 1 : -1];
typedef char CheckOff_gm_bloomPS[(int)&((CGraphicsManager *)0)->m_bloomBrightPS == 0x498 ? 1 : -1];
typedef char CheckOff_gm_viewport[(int)&((CGraphicsManager *)0)->m_viewport == 0x600 ? 1 : -1];

extern CGraphicsManager g_graphicsManager;      // 0x004D6170

#endif
