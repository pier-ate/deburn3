// The camera with a fixed place on a car, and what several cameras share (src/camera/cameratuning.cpp): keyframe clips (intro,
// aftermath, replay), smooth paths, keeping a camera out of the scenery, and walking along the road.
#ifndef CAMERA_CAMERATUNING_H
#define CAMERA_CAMERATUNING_H

#include <stddef.h>
#include "core/matrix.h"
#include "camera/camerarig.h"           // CCamOut

struct CCarEntity;                      // vehicle/carentity.h
struct CRacer;                          // game/racers.h

// A camera parameter block (a cut / countdown shot parameter set).
struct CShotParams
{
    char  pad00[0x10];
    float m_fov;                // +0x10
};

enum ECarView                           // CB3BehaviourOffset::m_slot
{
    CARVIEW_BUMPER      = 0,            // the field of view widens with the boost
    CARVIEW_REAR        = 1,            // looking back
    CARVIEW_POINTS      = 2,            // from one point of the car's frame to another
    CARVIEW_POINT_LEVEL = 3,            // the same, but the place of the camera does not turn with the car
    CARVIEW_NONE        = 4,
    CARVIEW_START_1     = 5,            // the three shots of a rolling start
    CARVIEW_START_2     = 6,
    CARVIEW_START_3     = 7
};

// The camera with a fixed place on a car (vtable 0x3A975C, slot 2 = 0x15DC60): the views from the bumper and to the rear, and
// five kinds of shots at the car from outside (ECarView).
class CB3BehaviourOffset : public CCameraBase
{
public:
    virtual void Destruct();                         // 0x15E040
    virtual bool Prepare(CShotParams *p);       // slot 2, 0x15DC60
    virtual void Release(int) {}                    // 0x249B0
    virtual void Update(CCamOut *out, float dt);   // 0x15DCB0 (callee-pop 8; dt unused)

    char m_pad04[4];
    unsigned char m_point;                         // +0x08 index into the two per-mode point tables
    char m_pad09[3];
    const CVec4 *m_shotPoints;                          // +0x0C [0] where the camera stands, [1] what it looks at (not for CARVIEW_BUMPER, _REAR)
    char m_pad10[0x20 - 0x10];
    unsigned __int64 m_tuningCar;              // +0x20 id of the car whose camera tuning it holds
    int  m_racer;                              // +0x28
    int  m_slot;                                // +0x2C ECarView
    const CMatrix *m_carMatrix;                // +0x30
};
typedef char CheckOffset_CB3BehaviourOffset_shotPoints[offsetof(CB3BehaviourOffset, m_shotPoints) == 0x0C ? 1 : -1];
typedef char CheckOffset_CB3BehaviourOffset_racer[offsetof(CB3BehaviourOffset, m_racer) == 0x28 ? 1 : -1];
// 0x15DCB0's two point tables: per mode index, three points (stride 0x30).
#include "core/vec4init.h"
extern CVec4F g_camEyePts[12][3];               // 0x00413D00
extern CVec4F g_camAimPts[12][3];               // 0x00413F40

// Spline key (0x30 bytes): position, tangent, segment time.
struct CKey
{
    CVec4 pos;                  // +0x00
    CVec4 tan;                  // +0x10
    float dt;                   // +0x20
    char  pad24[0x30 - 0x24];

    CVec4 Tangent(int i);       // 0x163D60 (this on the stack, i in ECX)
    // 0x163630: the cubic segment from *this to *next: this=ECX, next=ESI, nextTangent=EAX,
    // return slot=EDI, tangent and t on the stack (ret 8).
    CVec4 Hermite(const CVec4 *tangent, const CKey *next, const CVec4 *nextTangent, float t);  // 0x163630 (this = the previous key)
};

// ---- the road under a camera ----
// The "cross line" is the line straight across the road at a place between two nodes (ai/airoad.h): a camera that keeps to it takes its height from the road, not from what lies on it.

// The start of a road segment's data (CRoadTrack): for each node the numbers of its two edge points in the road's points,
// g_trackDataTables[4].
struct CRoadTrackNodes
{
    unsigned short *m_idx;      // +0x00 (CRoadEdgePair records)
};

// One node of CRoadTrackNodes: the points at the two edges of the road.
struct CRoadEdgePair
{
    unsigned short k[2];
};

// A 64-bit id (CgsID) as its two halves.
struct CCamId
{
    unsigned lo, hi;
};

// Where the race cameras sit on one kind of car (0x1B0 bytes): the values of Camera/<car>.cfg. There is one slot for each of the
// two players (CRaceCamData), taken by the car's id.
struct CCarCameraTuning
{
    // The names in quotes are those InitSlot registers the values with.
    float    m_lookBack[4];     // +0x00 "Camera/Look Back/", Camera Offset
    float    m_pad10[8];        // +0x10
    float    m_bumper[4];       // +0x30 "Camera/Bumper/", Camera Offset
    float    m_pad40[8];        // +0x40
    float    m_follow[4];       // +0x60 "Camera/Follow/", Camera Offset
    float    m_followFocus[4];  // +0x70 .., Focus Offset
    float    m_followSpring[4]; // +0x80 .., Spring Coeff
    float    m_followAngle;     // +0x90 .., Down Angle
    float    m_pad94[3];
    unsigned __int64 m_id;      // +0xA0 the car (a CgsID), 0 = the slot is free
    char     m_path[0x1B0 - 0xA8];      // +0xA8 the file the values are kept in
};
typedef char CheckSize_CReplaySlot[sizeof(CCarCameraTuning) == 0x1B0 ? 1 : -1];

// The race camera data block (CB3PlayerCameraManager::mgpCameraBuffer 0x47A134 points at it; a CMemoryBlock-managed buffer): the camera points of the after
// clip, then the two .kfs clip buffers and the camera tuning.
struct CRaceCamData
{
    int           m_count;            // +0x0 number of the after clip's points, copied to m_points when it is loaded
    char          pad04[0xC];
    CVec4         m_points[0x32];     // +0x10
    int           m_introClip[400];   // +0x330 Data\Intro.kfs clip
    char          pad970[0x10];
    int           m_afterClip[2000];  // +0x980 Data\After.kfs clip (+4 count, +0x14 points stride 0x20)
    char          pad28C0[0x10];
    CCarCameraTuning   m_slots[2];         // +0x28D0, +0x2A80 the tuning of the players' cars
    char          m_tuning[4];        // +0x2C30 camera tuning (InitCamTuning)
};
typedef char CheckOffset_CRaceCamData_slots[offsetof(CRaceCamData, m_slots) == 0x28D0 ? 1 : -1];

// ---- keeping a camera out of the scenery (0x162A30, 0x162EF0) ----

// An object with a pose (quaternion + position) at +0x20.
struct CCamPath
{
    char     pad00[0x20];
    CQuatPos m_pose;            // +0x20
};

// The matrix that Emit fills in: the frame of the car that a camera is placed in. SubjectEye and Emit work it out. The car
// can be the wreck of a traffic car, too: they read a racer only if m_driverKind says that it has one.
class CCamCtl
{
public:
    void Select(CCarEntity *s);                                   // 0x162EF0
};
void Emit(CCamCtl *ctl, CCarEntity *s, const CVec4 *pos);        // 0x162F60 (ctl in ESI) pos: the direction it faces
// 0x162350 RecipExtent: CMoveSegment::RecipExtent() (score/scoregate.h; this in ECX, hidden return in EAX).
void SubjectEye(CCarEntity *s, CVec4 *out);                       // 0x162D70 (s in EAX, out on the stack)

bool Place(CCamPath *p, int lens, float distance, int stream);                // 0x162A30
// The camera lens/projection parameters PlaceAt reads (the shot's view object).
struct CCamLens
{
    char  pad00[0x6C];
    float m_fov;                // +0x6C field of view (degrees)
    float m_windowScale;                 // +0x70
    float m_aspect;             // +0x74 of the picture
    char  pad78[0x84 - 0x78];
    float m_nearDistance;       // +0x84 of the near plane
};
typedef char CheckSize_CCamLens_84[offsetof(CCamLens, m_nearDistance) == 0x84 ? 1 : -1];
bool PlaceAt(CCamPath *p, const CVec4 *pos, const CCamLens *lens, int stream);   // 0x162A90 (p=EAX, pos=ECX)

struct CWorldPos;
// CRoadSegView is a road segment (CRoadSeg, ai/airoad.h), `idx` a node in it and CWorldPos a position (CVec4).
struct CRoadSegView
{
    // How far between node idx and the next the position is, 0..1: by the road's edges, or by its middle line.
    float GetFwdFrac(unsigned short idx, CWorldPos *ctx);                  // 0x173790 (this in ECX, idx in EAX)
    float GetFwdFracByMiddle(unsigned short idx, CWorldPos *ctx);               // 0x173AE0 (this in ECX, idx in EAX; ret 4)
};

// WalkLanesToFindPosition walks from a known segment and node to the ones under the position, FindClosestAILaneSegment
// searches all of them, UpdateCurrentAILaneSegment does either and scores the result. NearestPointOnRoad gives the point of
// the cross line nearest the position.
CRoadSegView * __fastcall WalkLanesToFindPosition(unsigned short idxHint, unsigned id, unsigned short *idx, CWorldPos *ctx);  // 0x175570
unsigned NearestPointAcrossRoad(CRoadSegView *h, unsigned arg, CWorldPos *ctx, unsigned short idx, float f);           // 0x1632E0
unsigned NearestPointOnRoad(CRacer *o, unsigned arg, CWorldPos *ctx);                  // 0x1633F0
// 0x174CF0 (four stack args, caller-pop) and 0x174960 (idxp=EAX, ctx=ESI,
// four stack args, caller-pop; false when ctx is the zero vector or the table of the road segments is empty).
void FindClosestAILaneSegment(CRoadSegView **out, unsigned short *idx, unsigned char *flag, CWorldPos *ctx);
bool UpdateCurrentAILaneSegment(CRoadSegView **hp, unsigned char *flag, float *out, bool alt, unsigned short *idxp, CWorldPos *ctx);

// The camera tuning of the players' cars: takes and gives back a slot, by the car's id (they call 0x160840 and 0x160AD0).
CCarCameraTuning *AcquireSlot(unsigned __int64 id);                                // 0x160690
void         ReleaseSlot(unsigned __int64 id);                                // 0x160710
void         BuildSlotPath(CCarCameraTuning *s);            // 0x160790 (s=EAX)
void         InitSlot(CCarCameraTuning *s);                 // 0x160840
void         InitCamTuning(char *p);                   // 0x160B90 (p=EAX; the tuning block, caller 0x167220)
void         UnregisterCamTuning(char *p);             // 0x161990 (p=EAX)
void         ClearSlot(CCarCameraTuning *s);                             // 0x160AD0

// Pose helpers.
CVec4 GetPositionAtParam(unsigned short i, CRoadTrackNodes *tbl, int base, float t);   // 0x163440

// A surface of the track that a ray cast by a camera has met: CShotPick for GroundRayFilter, CShotPick2 for CameraRayFilter.
struct CShotFlags
{
    char pad00[4];
    unsigned short m_flags;
};
// The triangle that a ray straight down has met: how high the ground is there and how level (m_normalY: 1 = flat).
struct CShotPick
{
    char        pad00[4];
    float       m_hitY;           // +0x04
    char        pad08[0x14 - 0x08];
    float       m_normalY;           // +0x14
    char        pad18[0x60 - 0x18];
    CShotFlags *m_surface;           // +0x60
};
bool GroundRayFilter(CShotPick *p, float *range);                       // 0x163040
// 0x1AFC90 (this=EDI, segment/callback/range on the stack, ret 0xC): casts the segment
// through a block's collision tree, calling cb on each candidate to narrow range.
struct CShotTree
{
    void Cast(const CVec4 *seg, bool (*cb)(CShotPick *, float *), float *range);
};
CVec4 SnapToGround(const CVec4 *pos, int stream);                   // 0x1630D0 (pos=EAX, stream=ECX, hidden return on the stack)
CVec4 SnapToGroundShort(const CVec4 *pos, int stream);              // 0x1631E0 (same convention)

// ---- 0x15F550, 0x1629A0, 0x1622C0 ----
extern float g_fovMin;                                              // 0x3F7220 (25.0)
extern float g_fovMax;                                              // 0x3F7224 (60.0)
float __stdcall FovFromDist(float d);                               // 0x15F550
// The triangle that a ray between a camera and its car has met, and how far along the ray it is (0..1).
struct CShotPick2
{
    char        pad00[0x50];
    float       m_fraction;           // +0x50
    char        pad54[0x60 - 0x54];
    CShotFlags *m_surface;           // +0x60
};
bool CameraRayFilter(CShotPick2 *p, float *range);                     // 0x1629A0 (caller-pop, both args on the stack)
// 0x1622C0: v in ECX, m in EDX, return slot on the stack, caller-pop. v * m (row vector times matrix).
CVec4 TransformVec4(const CMatrix *m, const float *v);
// 0x162070: a 4x4 matrix product with the constant block at 0x414B00 (2.0); g in EDX,
// hidden return slot in EAX, k on the stack, callee-pop. Used by CKey::Hermite for the cubic basis.
CMatrix __stdcall HermiteBasis(const CMatrix *g, const float *k);
struct CRoadSeg;
// 0x1634A0: goes `dist` along the road from a place on it (dist in XMM0, lane in EDI, frac/road/idx on the stack, caller-pop).
void RoadWalk(float dist, float *frac, CRoadSeg **road, unsigned short *idx, int lane);

// The camera that circles round a car (CB3BehaviourRotate, embedded in the player flow at +0x2F0), as its set-up 0x15EF20 sees it
// (this=EBX, slot=EAX, mode=EDX; caller-pop).
struct CChaseState
{
    char  pad00[0x54];
    float m_yawOffset;                 // +0x54 where on the circle it starts, degrees (180 = behind the car)
    float m_sideSign;                 // +0x58 the sense of the turn: 1 or -1
    float m_angularSpeed;                 // +0x5C degrees per second
    float m_height;                 // +0x60 above the car
    float m_radius;                 // +0x64 of the circle
    float m_lookHeight;                 // +0x68 of the point looked at, above the car
    int   m_racerSlot;                 // +0x6C racer slot
    char  pad70[4];
    bool  m_74;                 // +0x74 no reader found
    void Setup(int slot, int mode);                         // 0x15EF20
};

enum EChaseSetup                        // CChaseState::Setup: from where it looks at the car
{
    CHASE_FROM_SIDE   = 0,
    CHASE_FROM_BEHIND = 1,
    CHASE_CIRCLE      = 2               // starts to one side and circles round the car
};

enum EKfsMode                           // KfsLoadStep: which file; any other value means Data\Replay.kfs
{
    KFS_INTRO = 1,                      // Data\Intro.kfs, the tour before a crash event
    KFS_AFTER = 3                       // Data\After.kfs, the flight after a crash event
};
enum EKfsState                          // CB3CameraEditor::m_state: what KfsLoadStep does next
{
    KFSSTATE_OPEN = 0,
    KFSSTATE_READ_DIRECTORY = 1,
    KFSSTATE_FIND = 2,                  // look for the event's move in the directory
    KFSSTATE_READ_CLIP = 3,
    KFSSTATE_CLOSE = 4
};
enum { KFS_NONE = 0, KFS_WORKING = 1, KFS_LOADED = 2 };     // what KfsLoadStep returns

class CFile;
// 0x161DE0: the loader of the recorded camera moves at 0x47A0D0 (a small state machine, one step per call): the tour before an event
// (Data\Intro.kfs), the flight after a crash (Data\After.kfs) and the replays (Data\Replay.kfs). Its name is that of the
// developers' camera editor, of which only m_mode and the pause are left.
class CB3CameraEditor
{
public:
    char    pad00[4];
    int     m_04;               // +0x04 1 after CB3PlayerCameraManager::Setup; no reader known
    char    pad08[0x30 - 0x08];
    int     m_mode;               // +0x30 2/3 = the flow camera runs; nothing known writes it
    bool    m_34;               // +0x34 cleared with the flow (0x1674B0), no reader found
    bool    m_pausedByKey;               // +0x35 cleared with the flow, kept by its tick (0x167940)
    char    pad36[0x3C - 0x36];
    CFile  *m_file;             // +0x3C the open .kfs file
    int     m_state;            // +0x40 EKfsState
    int     m_size;             // +0x44 byte size of the clip's data
    char    pad48[0x5C - 0x48]; // +0x48 nothing touches it; the PS2 version's CB3PlayerCameraManager::mgCameraEditor is as large
};
// Names for two fields of the only one (race/playerflow.h).
#define g_cameraEditorMode      (CB3PlayerCameraManager::mgCameraEditor.m_mode)
#define g_cameraPausedByKey  (CB3PlayerCameraManager::mgCameraEditor.m_pausedByKey)
// mode (EKfsMode) in EAX, loader and 0x800-byte directory/clip buffer on the stack (ret 8). Returns KFS_NONE when there is none.
int __stdcall KfsLoadStep(CB3CameraEditor *ld, void *buf, int mode);

#endif
