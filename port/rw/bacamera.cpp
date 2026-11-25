// PC port: RenderWare src/bacamera.c -- cameras: the camera module, RwCameraCreate, begin / end update.
#include "rwport.h"

#include <port/interp.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

// cameraTKList (RW 0x003C0810): rwport.h

extern RwModuleInfo cameraModule;          // RW 0x0041AA68
extern RwFreeList s_cameraFreeListSpace;   // RW 0x0041AA44
// RwCameraSetFreeListCreateParams' values (.data): entries per block, blocks to preallocate
extern RwInt32 s_cameraFreeListBlockSize;  // RW 0x003C0828
extern RwInt32 s_cameraFreeListPrealloc;   // RW 0x003C082C

// The game reads the current camera (RwEngineInstance->curCamera) as g_glowViewBlock (0x007592A0,
// src/render/render_016.cpp): the same memory, nothing to mirror.

static RwFreeList *&CameraFreeList() { return *RwEngineGlobal<RwFreeList *>(cameraModule.globalsOffset); }

typedef RwCamera *(*RwCameraUpdateFn)(RwCamera *camera);

// RwCamera as RenderWare declares it (include/rw/rwcore.h has frameBuffer / zBuffer).
struct RwCameraFull {                   // 0x190 (cameraTKList.origSizeOfStruct)
    RwObjectHasFrame object;            // +0x00 (sync = the frustum update)
    RwInt32 projectionType;             // +0x14 rwPERSPECTIVE = 1
    RwCameraUpdateFn beginUpdate;       // +0x18
    RwCameraUpdateFn endUpdate;         // +0x1C
    RwMatrix viewMatrix;                // +0x20
    RwRaster *frameBuffer;              // +0x60
    RwRaster *zBuffer;                  // +0x64
    RwV2d viewWindow;                   // +0x68
    RwV2d recipViewWindow;              // +0x70
    RwV2d viewOffset;                   // +0x78
    RwReal nearPlane;                   // +0x80
    RwReal farPlane;                    // +0x84
    RwReal fogPlane;                    // +0x88
    RwReal zScale, zShift;              // +0x8C
    RwUInt8 frustum[0x190 - 0x94];      // +0x94 frustum planes, bounding box, corners
};
static_assert(sizeof(RwCameraFull) == 0x190, "RwCamera size");
static_assert(offsetof(RwCameraFull, frameBuffer) == 0x60, "RwCamera.frameBuffer");

// RW 0x001D9230 _rwCameraOpen
void *_rwCameraOpen(void *instance, RwInt32 offset, RwInt32)
{
    cameraModule.globalsOffset = offset;
    RwFreeList *fl = RwFreeListCreateAndPreallocateSpace(cameraTKList.sizeOfStruct, s_cameraFreeListBlockSize, 16,
                                                         s_cameraFreeListPrealloc,
                                                         &s_cameraFreeListSpace, rwMEMHINTDUR_GLOBAL | 5);
    CameraFreeList() = fl;
    if (!fl)
        return 0;
    cameraModule.numInstances++;
    return instance;
}

// RW 0x001D91F0 _rwCameraClose
void *_rwCameraClose(void *instance, RwInt32, RwInt32)
{
    if (CameraFreeList()) {
        RwFreeListDestroy(CameraFreeList());
        CameraFreeList() = 0;
    }
    cameraModule.numInstances--;
    return instance;
}

static void SetCurrentCamera(void *camera) { RWSRCGLOBAL(curCamera) = camera; }

// ---- the camera's frame sync: view matrix, frustum corners, planes and bounding box ----
// RwCamera's frustum block (rwcore.h RwFrustumPlane: an RwPlane {normal, distance} + closestX/Y/Z): six planes at
// +0x94 (far, near, then the four sides), the bounding box {sup, inf} at +0x10C, the eight corners (near 0..3, far
// 0..3) at +0x124. The game reads the planes directly: 0x1C8F70 (src/cg1/movie/movie_005.cpp, named
// CLightRig::GetShaderLighting there) copies them into the SSE frustum at g_graphicsManager+0x680 that every world
// culling test (FrustumTest 0x1B23F0) uses; without this sync the main view culled everything.
struct RwV3dP { float x, y, z; };
struct RwFrustumPlaneP {
    RwV3dP normal;
    float distance;
    RwUInt8 closestX, closestY, closestZ, pad;
};
static_assert(sizeof(RwFrustumPlaneP) == 0x14, "RwFrustumPlane");
struct RwCameraFrustum {
    RwFrustumPlaneP planes[6];   // +0x94
    RwV3dP sup, inf;             // +0x10C bounding box
    RwV3dP corners[8];           // +0x124 near 0..3, far 0..3
};
static_assert(sizeof(RwCameraFrustum) <= 0x190 - 0x94, "RwCamera frustum block");

static inline float Dot(const RwV3dP &a, const RwV3dP &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline RwV3dP Sub(const RwV3dP &a, const RwV3dP &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline RwV3dP Cross(const RwV3dP &a, const RwV3dP &b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
// The sign-bit test RenderWare uses for the closest-corner flags: 0 when the component is negative, else 1.
static inline RwUInt8 Closest(float v)
{
    RwInt32 bits;
    memcpy(&bits, &v, 4);
    return (RwUInt8)((bits >> 31) + 1);
}
// rsqrtss-normalised plane through `point` (a zero-length normal stays zero, as the original's mask does).
static void SetPlane(RwFrustumPlaneP &p, RwV3dP n, const RwV3dP &point)
{
    float l = Dot(n, n);
    float k = l > 0.0f ? 1.0f / sqrtf(l) : 0.0f;
    p.normal = {n.x * k, n.y * k, n.z * k};
    p.distance = Dot(p.normal, point);
    p.closestX = Closest(p.normal.x);
    p.closestY = Closest(p.normal.y);
    p.closestZ = Closest(p.normal.z);
}
static void SetFarNear(RwFrustumPlaneP *planes, const RwV3dP &at, const RwV3dP &far0, const RwV3dP &near0)
{
    planes[0].normal = at;   // far: the view direction, through the far corners
    planes[0].distance = Dot(at, far0);
    planes[0].closestX = Closest(at.x);
    planes[0].closestY = Closest(at.y);
    planes[0].closestZ = Closest(at.z);
    RwV3dP back = {0.0f - at.x, 0.0f - at.y, 0.0f - at.z};
    planes[1].normal = back;   // near
    planes[1].distance = Dot(back, near0);
    planes[1].closestX = Closest(back.x);
    planes[1].closestY = Closest(back.y);
    planes[1].closestZ = Closest(back.z);
}

struct RwLtm { RwV3dP right; RwUInt32 flags; RwV3dP up; RwUInt32 pad1; RwV3dP at; RwUInt32 pad2; RwV3dP pos; RwUInt32 pad3; };

// RW 0x001D88E0 (perspective) / 0x001D8FA0 (parallel): the view matrix at +0x20 from the frame's LTM, the view
// window (recip at +0x70) and offset (+0x78). The two differ in the column constants (0.5 bias for perspective).
static void BuildViewMatrix(RwCameraFull *c, const RwLtm &f, bool persp)
{
    float *vm = (float *)&c->viewMatrix;   // rows right(0..2) flags(3) up(4..6) .. at(8..10) .. pos(12..14)
    float rx = c->recipViewWindow.x * -0.5f, ry = c->recipViewWindow.y * -0.5f;
    float bx = persp ? 0.5f - c->viewOffset.x * rx : 0.0f - c->viewOffset.x * rx;
    float by = persp ? c->viewOffset.y * ry + 0.5f : c->viewOffset.y * ry;
    float c0x = f.at.x * bx + f.right.x * rx, c0y = f.at.y * bx + f.right.y * rx, c0z = f.at.z * bx + f.right.z * rx;
    float c1x = f.at.x * by + f.up.x * ry, c1y = f.at.y * by + f.up.y * ry, c1z = f.at.z * by + f.up.z * ry;
    vm[0] = c0x; vm[4] = c0y; vm[8] = c0z;
    vm[12] = 0.5f - (f.pos.x * c0x + f.pos.y * c0y + f.pos.z * c0z + bx);
    vm[1] = c1x; vm[5] = c1y; vm[9] = c1z;
    vm[13] = 0.5f - (f.pos.x * c1x + f.pos.y * c1y + f.pos.z * c1z + by);
    vm[2] = f.at.x; vm[6] = f.at.y; vm[10] = f.at.z;
    vm[14] = 0.0f - (f.pos.x * f.at.x + f.pos.y * f.at.y + f.pos.z * f.at.z);
    ((RwUInt32 *)vm)[3] = 0;   // RwMatrixOptimize (0x1E04E0) would classify it; general is always correct
}

// RW 0x001D7D90: perspective frustum. Corner directions at unit distance (at +- right*vw.x +- up*vw.y), the view
// offset shifting the apex; near / far corners along them; planes from the corners.
static void BuildPerspFrustum(RwCameraFull *c, const RwLtm &f)
{
    RwCameraFrustum *fr = (RwCameraFrustum *)c->frustum;
    float wx = c->viewWindow.x, wy = c->viewWindow.y;
    RwV3dP rw = {f.right.x * wx, f.right.y * wx, f.right.z * wx};
    RwV3dP uh = {f.up.x * wy, f.up.y * wy, f.up.z * wy};
    RwV3dP off = {f.up.x * c->viewOffset.y + f.right.x * (0.0f - c->viewOffset.x),
                  f.up.y * c->viewOffset.y + f.right.y * (0.0f - c->viewOffset.x),
                  f.up.z * c->viewOffset.y + f.right.z * (0.0f - c->viewOffset.x)};
    RwV3dP d[4];
    d[0] = {uh.x + f.at.x + rw.x, uh.y + f.at.y + rw.y, uh.z + rw.z + f.at.z};
    d[1] = {d[0].x - 2.0f * rw.x, d[0].y - 2.0f * rw.y, d[0].z - 2.0f * rw.z};
    d[2] = {d[1].x - 2.0f * uh.x, d[1].y - 2.0f * uh.y, d[1].z - 2.0f * uh.z};
    d[3] = {d[2].x + 2.0f * rw.x, d[2].y + 2.0f * rw.y, d[2].z + 2.0f * rw.z};
    for (int i = 0; i < 4; i++) {
        RwV3dP base = {f.pos.x + off.x, f.pos.y + off.y, f.pos.z + off.z};
        RwV3dP dir = Sub(d[i], off);
        fr->corners[i] = {c->nearPlane * dir.x + base.x, c->nearPlane * dir.y + base.y, c->nearPlane * dir.z + base.z};
        fr->corners[4 + i] = {c->farPlane * dir.x + base.x, c->farPlane * dir.y + base.y, c->farPlane * dir.z + base.z};
    }
    const RwV3dP *n = fr->corners, *fa = fr->corners + 4;
    SetFarNear(fr->planes, f.at, fa[0], n[0]);
    RwV3dP b1 = Sub(n[1], fa[1]);
    SetPlane(fr->planes[2], Cross(b1, Sub(fa[2], fa[1])), n[1]);
    SetPlane(fr->planes[3], Cross(Sub(fa[0], fa[1]), b1), n[1]);
    RwV3dP b3 = Sub(n[3], fa[3]);
    SetPlane(fr->planes[4], Cross(b3, Sub(fa[0], fa[3])), n[3]);
    SetPlane(fr->planes[5], Cross(Sub(fa[2], fa[3]), b3), n[3]);
}

// RW 0x001D8A80: parallel frustum. The box corners in camera space, transformed by the LTM (RwV3dTransformPoints
// 0x1DBC40), then the planes; the side planes come in opposite pairs.
static void BuildParallelFrustum(RwCameraFull *c, const RwLtm &f)
{
    RwCameraFrustum *fr = (RwCameraFrustum *)c->frustum;
    float wx = c->viewWindow.x, wy = c->viewWindow.y, nz = c->nearPlane, fz = c->farPlane;
    float oxn = (1.0f - nz) * (0.0f - c->viewOffset.x), oxf = (1.0f - fz) * (0.0f - c->viewOffset.x);
    float oyn = (1.0f - nz) * c->viewOffset.y, oyf = (1.0f - fz) * c->viewOffset.y;
    RwV3dP *k = fr->corners;
    k[0] = {oxn + wx, oyn + wy, nz}; k[1] = {oxn - wx, oyn + wy, nz};
    k[2] = {oxn - wx, oyn - wy, nz}; k[3] = {oxn + wx, oyn - wy, nz};
    k[4] = {oxf + wx, oyf + wy, fz}; k[5] = {oxf - wx, oyf + wy, fz};
    k[6] = {oxf - wx, oyf - wy, fz}; k[7] = {oxf + wx, oyf - wy, fz};
    for (int i = 0; i < 8; i++) {
        RwV3dP p = k[i];
        k[i] = {p.x * f.right.x + p.y * f.up.x + p.z * f.at.x + f.pos.x,
                p.x * f.right.y + p.y * f.up.y + p.z * f.at.y + f.pos.y,
                p.x * f.right.z + p.y * f.up.z + p.z * f.at.z + f.pos.z};
    }
    const RwV3dP *n = k, *fa = k + 4;
    SetFarNear(fr->planes, f.at, fa[0], n[0]);
    RwV3dP b1 = Sub(n[1], fa[1]);
    SetPlane(fr->planes[2], Cross(b1, Sub(fa[2], fa[1])), n[1]);
    SetPlane(fr->planes[3], Cross(Sub(fa[0], fa[1]), b1), n[1]);
    for (int i = 0; i < 2; i++) {   // opposite planes, through the third near corner
        RwFrustumPlaneP &p = fr->planes[4 + i];
        const RwFrustumPlaneP &q = fr->planes[2 + i];
        p.normal = {0.0f - q.normal.x, 0.0f - q.normal.y, 0.0f - q.normal.z};
        p.distance = Dot(p.normal, n[3]);
        p.closestX = Closest(p.normal.x);
        p.closestY = Closest(p.normal.y);
        p.closestZ = Closest(p.normal.z);
    }
}

// RW 0x001D9130: the camera's frame sync (RwObjectHasFrame.sync, called when its frame moved): view matrix,
// frustum, then the corners' bounding box (RwBBoxCalculate 0x1E1370).
static void *CameraSync(void *camera)
{
    RwCameraFull *c = (RwCameraFull *)camera;
    RwFrame *frame = (RwFrame *)c->object.object.parent;
    if (!frame)
        return camera;
    const RwLtm &f = *(const RwLtm *)((char *)frame + 0x50);   // RwFrameGetLTM: the LTM is current at sync time
    if (c->projectionType == 1) {
        BuildViewMatrix(c, f, true);
        BuildPerspFrustum(c, f);
    } else {
        BuildViewMatrix(c, f, false);
        BuildParallelFrustum(c, f);
    }
    RwCameraFrustum *fr = (RwCameraFrustum *)c->frustum;
    fr->sup = fr->inf = fr->corners[0];
    for (int i = 1; i < 8; i++) {
        const RwV3dP &p = fr->corners[i];
        if (p.x > fr->sup.x) fr->sup.x = p.x;
        if (p.y > fr->sup.y) fr->sup.y = p.y;
        if (p.z > fr->sup.z) fr->sup.z = p.z;
        if (p.x < fr->inf.x) fr->inf.x = p.x;
        if (p.y < fr->inf.y) fr->inf.y = p.y;
        if (p.z < fr->inf.z) fr->inf.z = p.z;
    }
    return camera;
}

extern "C" RwBool _rwFrameSyncDirty(void);   // baframe.cpp

// RW 0x001D91B0: the default beginUpdate
static RwCamera *CameraBeginUpdate(RwCamera *camera)
{
    SetCurrentCamera(camera);
    _rwFrameSyncDirty();
    if (!RWSRCGLOBAL(stdFunc)[rwSTANDARDCAMERABEGINUPDATE](0, camera, 0))
        return 0;
    return camera;
}

// RW 0x001D9180: the default endUpdate
static RwCamera *CameraEndUpdate(RwCamera *camera)
{
    if (!RWSRCGLOBAL(stdFunc)[rwSTANDARDCAMERAENDUPDATE](0, camera, 0))
        return 0;
    SetCurrentCamera(0);
    return camera;
}

// RW 0x001D9510 RwCameraCreate
extern "C" RwCamera *RwCameraCreate(void)
{
    RwCameraFull *c = (RwCameraFull *)RwFreeListAlloc(CameraFreeList(), rwMEMHINTDUR_EVENT | 5);
    if (!c)
        return 0;
    c->viewWindow.x = c->viewWindow.y = 1.0f;
    c->recipViewWindow.x = c->recipViewWindow.y = 1.0f;
    c->viewOffset.x = c->viewOffset.y = 0.0f;
    c->nearPlane = 0.05f;
    c->farPlane = 10.0f;
    c->fogPlane = 5.0f;
    c->object.object.type = 4;   // rwCAMERA
    c->object.object.subType = c->object.object.flags = c->object.object.privateFlags = 0;
    c->object.object.parent = 0;
    c->object.sync = CameraSync;
    c->beginUpdate = CameraBeginUpdate;
    c->endUpdate = CameraEndUpdate;
    c->frameBuffer = 0;
    c->zBuffer = 0;
    c->projectionType = 1;   // rwPERSPECTIVE
    // z scale / shift: map [near, far] (shrunk by 1/10000 of the device's z range at each end) onto the device's
    RwReal zNear = RWSRCGLOBAL(dOpenDevice).zBufferNear, zFar = RWSRCGLOBAL(dOpenDevice).zBufferFar;
    RwReal border = (zFar - zNear) * 0.0001f;
    RwReal hi = zFar - border, lo = zNear + border;
    c->zScale = (hi - lo) * -0.050251257f;
    c->zShift = ((hi + lo) - c->zScale * 20.1f) * 0.5f;
    *(RwUInt32 *)((RwUInt8 *)c + 0x2C) = 0;   // viewMatrix.flags
    _rwPluginRegistryInitObject(&cameraTKList, c);
    return (RwCamera *)c;
}

// RW 0x001D9290 RwCameraBeginUpdate / 0x001D9280 RwCameraEndUpdate
extern "C" RwCamera *RwCameraBeginUpdate(RwCamera *camera) { return ((RwCameraFull *)camera)->beginUpdate(camera); }
extern "C" RwCamera *RwCameraEndUpdate(RwCamera *camera) { return ((RwCameraFull *)camera)->endUpdate(camera); }

// The game's name for RwCameraEndUpdate (include/frontend/feview.h: "RwObjectRelease", 0x001D9280).
void RwObjectRelease(int camera) { RwCameraEndUpdate((RwCamera *)(size_t)camera); }

// z scale / shift for the clip planes (inlined into RwCameraSetNearClipPlane / RwCameraSetFarClipPlane):
// map [near, far] (1/z for perspective cameras), shrunk by 1/10000 of the device's z range at each end, onto it.
static void CameraUpdateZScaleShift(RwCameraFull *c)
{
    RwReal n = c->nearPlane, f = c->farPlane;
    if (c->projectionType != 2) {   // not rwPARALLEL
        n = 1.0f / n;
        f = 1.0f / f;
    }
    RwReal zNear = RWSRCGLOBAL(dOpenDevice).zBufferNear, zFar = RWSRCGLOBAL(dOpenDevice).zBufferFar;
    RwReal border = (zFar - zNear) * 0.0001f;
    RwReal hi = zFar - border, lo = zNear + border;
    c->zScale = (hi - lo) / (f - n);
    c->zShift = ((hi + lo) - (n + f) * c->zScale) * 0.5f;
    if (c->object.object.parent)
        RwFrameUpdateObjects((RwFrame *)c->object.object.parent);
}

// RW 0x001D92A0 RwCameraSetNearClipPlane
extern "C" RwCamera *RwCameraSetNearClipPlane(RwCamera *camera, RwReal nearClip)
{
    RwCameraFull *c = (RwCameraFull *)camera;
    c->nearPlane = nearClip;
    CameraUpdateZScaleShift(c);
    return camera;
}

// RW 0x001D9360 RwCameraSetFarClipPlane
extern "C" RwCamera *RwCameraSetFarClipPlane(RwCamera *camera, RwReal farClip)
{
    RwCameraFull *c = (RwCameraFull *)camera;
    c->farPlane = farClip;
    CameraUpdateZScaleShift(c);
    return camera;
}

// RW 0x001D9450 RwCameraSetViewWindow
extern "C" RwCamera *RwCameraSetViewWindow(RwCamera *camera, const RwV2d *viewWindow)
{
    RwCameraFull *c = (RwCameraFull *)camera;
    c->viewWindow = *viewWindow;
    c->recipViewWindow.x = 1.0f / c->viewWindow.x;
    c->recipViewWindow.y = 1.0f / c->viewWindow.y;
    if (c->object.object.parent)
        RwFrameUpdateObjects((RwFrame *)c->object.object.parent);
    return camera;
}

extern "C" RwRaster *RwRasterShowRaster(RwRaster *raster, void *dev, RwUInt32 flags);   // baraster.cpp

// RW 0x001D9420 RwCameraShowRaster: present the camera's frame buffer
extern "C" RwCamera *RwCameraShowRaster(RwCamera *camera, void *dev, RwUInt32 flags)
{
    return RwRasterShowRaster(((RwCameraFull *)camera)->frameBuffer, dev, flags) ? camera : 0;
}
// The game's other names for it (src/app/discerror.cpp "RwCameraSetup", src/assets/assets_001.cpp).
// CB3Game::Update ends its frame here: after the Swap, an interpolated race frame draws its extra frames
// (port/render/interp.cpp; they come back here with PortInterpExtraFrame set).
void RwCameraSetup(int camera, int dev, int flags)
{
    RwCameraShowRaster((RwCamera *)(size_t)camera, (void *)(size_t)dev, (RwUInt32)flags);
    if (!PortInterpExtraFrame())
        PortInterpAfterShow(camera, dev, flags);
}

// RW 0x001E0950 _rwObjectHasFrameReleaseFrame: off its frame's object list
static void ObjectHasFrameReleaseFrame(RwObjectHasFrame *o)
{
    if (o->object.parent)
        rwLLLinkRemove(&o->lFrame);
}

// RW 0x001D94D0 RwCameraDestroy
extern "C" RwInt32 RwCameraDestroy(RwCamera *camera)
{
    _rwPluginRegistryDeInitObject(&cameraTKList, camera);
    ObjectHasFrameReleaseFrame((RwObjectHasFrame *)camera);
    RwFreeListFree(CameraFreeList(), camera);
    return 1;
}
