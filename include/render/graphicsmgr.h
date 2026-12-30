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

struct RwCamera;
struct RwFrame;
struct RwRaster;

struct D3DCubeTexture;

// The surroundings that the cars' paint reflects: the track drawn in six directions, with a 90 degree projection, a 128x128 cube
// texture, a depth surface and the six face surfaces.
struct SCubeProbe
{
    float           proj[16];                   // +0x00 XGMatrixPerspectiveFovLH(pi/2, 1, 0.2, 10000)
    float           view[16];                   // +0x40 the view of the current face
    float           camera[16];                 // +0x80 and its camera matrix
    D3DCubeTexture *cube;                       // +0xC0
    D3DSurface     *depth;                      // +0xC4
    D3DSurface     *faces[6];                   // +0xC8
};

// One of the three views of the manager. CRenderTarget (cg1/rendertarget.h) creates it and CViewCamera (cg1/viewcamera.h)
// moves it: both are this object. No constructors here: the manager must stay without start-up code.
struct SRenderView
{
    float       texProj[16];                    // +0x00
    float       offsetX, offsetY;               // +0x40
    float       windowX, windowY;               // +0x48 the view window (tangent of half the angle)
    float       invWindowX, invWindowY;         // +0x50
    RwCamera   *camera;                         // +0x58
    RwFrame    *frame;                          // +0x5C
    RwRaster   *raster;                         // +0x60
    RwRaster   *zRaster;                        // +0x64
    void       *target;                         // +0x68 what the camera follows (CViewTarget)
    float       fov;                            // +0x6C degrees; -1 = not set yet
    float       windowScale;                    // +0x70 grows with a wide screen
    float       aspect;                         // +0x74
    int         width;                          // +0x78
    int         height;                         // +0x7C
    int         depth;                          // +0x80
    float       nearClip;                       // +0x84
    float       farClip;                        // +0x88
    int         pad8C;
    float       lodScale;                       // +0x90 1.0; scales the distances of the levels of detail
    char        pad94[0xA0 - 0x94];
};

// What is drawn into (CGraphicsManager::StartView, BeginView, SetView).
enum EViewNumber
{
    VIEW_SCREEN  = 0,                   // the whole screen, for menus and HUD
    VIEW_PLAYER1 = 1,
    VIEW_PLAYER2 = 2
};

// The graphics manager; there is one.
class CGraphicsManager
{
public:
    void Construct();                           // 0x3C8A0 (this in EAX)
    void PushRenderTarget(int target);          // 0x3C810 (this in EDI, ret 4)
    void DrawScreenQuad(const struct CVec4 *colour, int mode);   // 0x2FFE0 (viewsetup; this in EAX, ret 8)
    void SetView(int view);                     // 0x2F380 (viewsetup; this in EDI, ret 4)
    void BeginView(int view);                   // 0x2F330 (viewsetup; this in EAX, view in ECX)
    void SetSplitViews();                       // 0x2F480 (viewsetup; this in ESI)
    void StartView(int pass);                 // 0x3D9E0 (viewrender; this in ESI, pass in EDI)
    void FreeViewTargets();                          // 0x2EE70 (this in ESI)
    void ReflectView(float height);             // 0x40500 (viewrender; this in ESI, height on the stack, ret 4)
    void CompositeView(const float *view);      // 0x3DA90 (viewrender; this in EAX, view record on the stack, ret 4)
    void OpenRenderWare(int videoFlags, int widescreen);   // 0x3D690 (this in ESI; neither parameter is read)

    int         m_width;                        // +0x000 640
    int         m_height;                       // +0x004 480
    int         m_bitsPerPixel;                 // +0x008 32
    unsigned char m_mirrored;                   // +0x00C the steering is turned round, so probably a mirrored picture; nothing sets it
    bool        m_widescreen;                  // +0x00D set by Construct (0x3C8A0)
    bool        m_pal50;                        // +0x00E PAL console at 50 Hz
    bool        m_splitSideBySide;                   // +0x00F split the screen into left and right, not top and bottom; nothing sets it
    CFont      *m_font;                         // +0x010 the game's bitmap fonts
    CFont      *m_fontTitle;                    // +0x014
    CFont      *m_fontSmall;                    // +0x018
    float       m_screenAccumX;                 // +0x01C running sum of the screen adjustment's changes (CB3Game::RenderCurrent);
    float       m_screenAccumY;                 // +0x020 nothing else reads the two
    char        _pad024[4];
    CVec2       m_screenOffset;                 // +0x028 the options screen's TV alignment
    CVec2       m_screenLast;                   // +0x030 its last value
    class CGtTexture *m_glassTextures[3];        // +0x038 unbroken, cracked, smashed
    class CGtTexture *m_undersideTexture;        // +0x044 "VehicleUnderside"
    unsigned char m_48;                         // +0x048 cleared by InitCarTexturesAndSwitches, no reader found
    unsigned char m_pad49;                         // +0x049 cleared by InitViewsAndFonts
    char        _pad04A[2];
    int         m_4c;                           // +0x04C cleared by InitCarTexturesAndSwitches, no reader found
    int         m_splitMode;                    // +0x050 0 or 1: the view of this player has the whole screen (SetView), 2: both share it
    // Switches of the picture's parts. InitCarTexturesAndSwitches turns them on, and only m_hudOn is changed afterwards.
    bool        m_viewHasWorld;                 // +0x054 the signs over the cars in a race
    unsigned char m_drawWorld, m_drawBlurredWorld;                   // +0x055 lists of single meshes of the track and the water; +0x056 the
                                                                     // list that is left out while the player crashes (RenderBlurredSection)
    unsigned char m_trackMeshesOn;           // +0x057 the streamed part of the track in the picture (world/entitymgr.cpp),
    unsigned char m_cubeTrackMeshesOn;          // +0x058 and in the environment cube map
    unsigned char m_sceneryOn;                  // +0x059 the instanced scenery in the picture,
    unsigned char m_meshInstancesOn;            // +0x05A and in the cube map
    unsigned char m_crashPropsOn;               // +0x05B
    unsigned char m_5c;                         // +0x05C (the one that starts at 0), no reader found
    unsigned char m_trafficDrawOn;              // +0x05D
    unsigned char m_carsDrawOn;                 // +0x05E DrawModel (vehicle/vehiclemodel.cpp)
    unsigned char m_blobShadowsOn;              // +0x05F the shadows under the cars (DrawBlobShadows)
    unsigned char m_60, m_61;                   // +0x060 no reader found
    bool        m_screenBlurOn;                 // +0x062 the blur at speed and the zoom blur
    unsigned char m_hudOn;                      // +0x063 the display in a race
    unsigned char m_coronaPassOn;               // +0x064 corona / fx pass enabled
    char        _pad065[3];
    float       m_carLodDistances[3];           // +0x068 15, 30, 60: up to here a car has its finest, second, third model
    float       m_trafficLodNear;                // +0x074 20: up to here a traffic car has its finest model (level 2)
    float       m_trafficLodFar;               // +0x078 80: up to here the second (1), beyond it the coarsest (0)
    int         m_7c;                           // +0x07C cleared by InitCarTexturesAndSwitches, no reader found
    int         m_setupStage;                           // +0x080 1, then 0x17 (InitCarTexturesAndSwitches)
    char        _pad084[0x90 - 0x84];
    SRenderView m_halfViews[2];                 // +0x090 player 1 (or the one view of the race), player 2
    char        m_blurViews[2][0xA0];           // +0x1D0 a SBlurView (render/blurview.h) of each
    SRenderView m_fullView;                     // +0x310 the whole screen (the front end)
    CViewCamera *m_currentView;                 // +0x3B0
    void       *m_currentBlurView;                 // +0x3B4 the view's effects, a SBlurView, 0 = none
    int         m_3b8;                          // +0x3B8 cleared by Construct, never read
    int         m_displayWidth;                 // +0x3BC 640
    int         m_displayHeight;                // +0x3C0 480
    char        _pad3C4[0x3D0 - 0x3C4];
    // Shader handles, made by Construct. For the track, "kind" is that of CInstancedMesh::SetType (trackmesh.cpp).
    DWORD       m_carVS;                        // +0x3D0
    DWORD       m_carSkinnedVS;                 // +0x3D4 with a palette of matrices
    DWORD       m_carGlassPS;                   // +0x3D8 parts drawn twice: the first pass,
    DWORD       m_carGlassReflectionPS;         // +0x3DC and the second
    DWORD       m_carOpaquePS;                  // +0x3E0 all other parts,
    DWORD       m_carBlendedPS;                 // +0x3E4 with alpha blending
    DWORD       m_carPassMask02PS;              // +0x3E8 parts with bit 2 of the pass mask
    DWORD       m_carPassMaskFCPS;              // +0x3EC lamps that are lit: parts that share one of the bits 0xFC with the car's lights (DrawPart)
    DWORD       m_trackVS;                      // +0x3F0 the plain kinds
    DWORD       m_trackTintVS;                  // +0x3F4 kinds 1 and 7: tinted by the light
    DWORD       m_trackTintFlag40VS;            // +0x3F8 the same with flag 0x40
    DWORD       m_trackCameraTintVS;            // +0x3FC kind 2
    DWORD       m_trackPS;                      // +0x400 every kind without a shader of its own
    DWORD       m_trackKind6PS;                 // +0x404
    DWORD       m_trackKind1PS;                 // +0x408
    DWORD       m_trackKind7PS;                 // +0x40C
    DWORD       m_trackKind10PS;                // +0x410
    DWORD       m_trackCameraTintPS;            // +0x414 kind 2
    DWORD       m_trackLineVS;              // +0x418 kind 4: thin dark lines, nothing is added
    DWORD       m_trackLinePS;              // +0x41C
    DWORD       m_trackKind9VS;                 // +0x420
    DWORD       m_trackKind8VS;                 // +0x424
    DWORD       m_trackKind8PS;                 // +0x428
    DWORD       m_trackKind8Flag18PS;           // +0x42C the same with flag 8 or 0x10,
    DWORD       m_trackKind8Flag80PS;           // +0x430 with flag 0x80
    DWORD       m_unusedVS;                          // +0x434 a vertex shader nobody has been seen to use
    DWORD       m_blobShadowVS;                 // +0x438
    DWORD       m_blobShadowPS;                 // +0x43C
    DWORD       m_unusedPS;                          // +0x440 a pixel shader nobody has been seen to use
    DWORD       m_skyDomeVS;                    // +0x444
    DWORD       m_skyDomeMode4VS;               // +0x448 (DrawSkyDome 0x32580)
    DWORD       m_skyDomePS;                    // +0x44C
    DWORD       m_sunVS;                        // +0x450 the sun itself (DrawSunForReflections)
    DWORD       m_sunPS;                        // +0x454
    DWORD       m_sunTestVS;                    // +0x458 the test how much of the sun is seen (TestSunSeen)
    DWORD       m_sunTestPS;                    // +0x45C
    DWORD       m_mirroredSkyVS;                       // +0x460 (0x004D65D0) the water's first pass, the mirrored sky (0x39D60)
    DWORD       m_mirroredSkyPS;                       // +0x464 (0x004D65D4)
    DWORD       m_waterVS;                      // +0x468 (SetWaterPassStates 0x39F60: the pass with the water's bump maps)
    DWORD       m_waterPS;                      // +0x46C
    DWORD       m_shapeParticleVS;             // +0x470 (0x004D65E0)
    DWORD       m_screenBlurPS;                 // +0x474 (0x004D65E4) pixel shader of the blur quads
    DWORD       m_screenBlurPS2;                // +0x478 (0x004D65E8)
    DWORD       m_trailVS;                      // +0x47C (0x004D65EC) light-trail vertex shader
    DWORD       m_trailPS;                      // +0x480 (0x004D65F0) light-trail pixel shader
    DWORD       m_trackScreenSpaceVS;           // +0x484 track, kind 3
    DWORD       m_trackScreenSpacePS;           // +0x488
    DWORD       m_bloomVS_A;                    // +0x48C vertex shader of the bloom bright pass (0x3E520)
    DWORD       m_bloomVS_B;                    // +0x490 vertex shader of the bloom horizontal blur
    DWORD       m_compositeVS;                  // +0x494 (CompositeView 0x3DA90)
    DWORD       m_bloomBrightPS;                // +0x498
    DWORD       m_bloomBlurVPS;                 // +0x49C
    DWORD       m_bloomBlurHPS;                 // +0x4A0
    DWORD       m_compositePS;                  // +0x4A4 (CompositeView)
    class CGtTexture *m_waterTextures[18];       // +0x4A8 "WaterFresnel" and the 17 bump maps (LoadWaterTextures 0x40820)
    int         m_waterFrame;                 // +0x4F0 0..16, the bump map of this moment
    int         m_waterTick;                  // +0x4F4
    int         m_blurSourceWidth;              // +0x4F8 640 (the blur passes draw into half of this)
    int         m_blurSourceHeight;             // +0x4FC 480
    // The view block: matrices and constants of the view being drawn (UpdateViewBlock 0x40660).
    float       m_viewMatrix[16];               // +0x500 world to view
    float       m_projMatrix[16];               // +0x540
    float       m_viewProjMatrix[16];             // +0x580 world to clip space
    float       m_viewProjTransposed[16];              // +0x5C0 the same transposed, for the vertex shaders
    DWORD       m_viewport[4];                  // +0x600 x, y, width, height of the view (0x3E520)
    char        _pad610[0x620 - 0x610];         // the viewport's depth range
    float       m_texProjMatrix[16];            // +0x620 world to texture coordinates of the view
    float       m_eye[4];                       // +0x660 the camera's place
    float       m_farDistance;                  // +0x670 the far plane
    char        _pad674[0x680 - 0x674];
    char        m_viewFrustum[0x6E0 - 0x680];   // +0x680 a CFrustumPlanes (cg1/frustum.h)
    char        m_savedViewBlock[0x174];        // +0x6E0 copy of the view block while the cube map or a mirrored view is drawn
    char        _pad854[0x860 - 0x854];
    D3DSurface *m_savedRenderTarget;            // +0x860
    D3DSurface *m_savedDepthStencil;            // +0x864
    D3DSurface *m_bootDepthStencil;             // +0x868 (0x3D690: the depth-stencil surface after RwEngineStart)
    D3DTexture *m_targetTextures[4];              // +0x86C (0x3D890; sizes 256..32, R5G6B5). Only [1] is used: the mirrored sky that
                                                //        the water shows, not a blur
    D3DSurface *m_renderTargets[4];             // +0x87C level 0 of each of these textures, for PushRenderTarget
    int         m_renderTargetCount;            // +0x88C
    char        m_blurSurfaces[4][0x18];        // +0x890 four D3DSurface headers (0x3D890): [0] the picture of the scene before the bloom,
                                                //        640x480; [1] 320x240, [2] and [3] 160x120 for bloom and speed blur
    char        m_sceneTarget[0xA0];            // +0x8F0 a CRenderTarget (cg1/rendertarget.h) on m_blurSurfaces[0]
    int         m_viewX;                        // +0x990 the rectangle of the view being drawn
    int         m_viewY;                        // +0x994
    int         m_viewWidth;                    // +0x998
    int         m_viewHeight;                   // +0x99C
    float       m_viewWindowX;                  // +0x9A0 the RenderWare camera's view window (tangent of half the angle)
    float       m_viewWindowY;                  // +0x9A4
    int         m_safeAreaWidth;                // +0x9A8 640 (0x3D690)
    int         m_safeAreaHeight;               // +0x9AC 448
    int         m_safeAreaLeft;                 // +0x9B0
    int         m_safeAreaRight;                // +0x9B4
    int         m_safeAreaTop;                  // +0x9B8 16
    int         m_netClock;                     // +0x9BC CB3Game::Update copies it to g_frameCountNext and the online session measures its
                                                //        clock by it, but Construct clears it and nothing moves it on
    bool        m_feClearedFlag;                // +0x9C0 set by the menus and the loading screen: the next picture of the world also
                                                //        clears the colours (RenderWorldView)
    DWORD       m_cullMode;                     // +0x9C4 which triangles are left out (render state 0x93, D3DRS_CULLMODE): 0x900 =
                                                //        D3DCULL_CW, 0x901 = D3DCULL_CCW while a mirrored view or the cube map is drawn
    char        _pad9C8[0x9D0 - 0x9C8];
    SCubeProbe  m_cubeProbe;                    // +0x9D0 (InitCubeProbe 0x40B90); the cars reflect its cube map (BeginVehicleRendering)
};
typedef char CheckSize_CGraphicsManager[sizeof(CGraphicsManager) == 0xAB0 ? 1 : -1];
typedef char CheckOff_gm_view[(int)&((CGraphicsManager *)0)->m_currentView == 0x3B0 ? 1 : -1];
typedef char CheckOff_gm_carVS[(int)&((CGraphicsManager *)0)->m_carVS == 0x3D0 ? 1 : -1];
typedef char CheckOff_gm_blurVS[(int)&((CGraphicsManager *)0)->m_mirroredSkyVS == 0x460 ? 1 : -1];
typedef char CheckOff_gm_eye[(int)&((CGraphicsManager *)0)->m_eye == 0x660 ? 1 : -1];
typedef char CheckOff_gm_viewWidth[(int)&((CGraphicsManager *)0)->m_viewWidth == 0x998 ? 1 : -1];
typedef char CheckOff_gm_shadow[(int)&((CGraphicsManager *)0)->m_viewProjMatrix == 0x580 ? 1 : -1];
typedef char CheckOff_gm_depth[(int)&((CGraphicsManager *)0)->m_targetTextures == 0x86C ? 1 : -1];
typedef char CheckOff_gm_bloomPS[(int)&((CGraphicsManager *)0)->m_bloomBrightPS == 0x498 ? 1 : -1];
typedef char CheckOff_gm_viewport[(int)&((CGraphicsManager *)0)->m_viewport == 0x600 ? 1 : -1];

extern CGraphicsManager g_graphicsManager;      // 0x004D6170

#endif
