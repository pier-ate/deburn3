// What all cameras share: their base class (CCameraBase) and what they fill in each frame (CCamOut). Also the camera rig, a camera
// placed relative to a car, which it looks at, follows or chases (CCamRig), and the camera class that uses it.
#ifndef CAMERA_CAMERARIG_H
#define CAMERA_CAMERARIG_H

#include "core/matrix.h"

struct CRigOwner;
struct CCamLens;                // camera/cameratuning.h

// Output record filled by CCamRig::Export (0x15B100): the pose of the camera (quat turns it, pos is its place) and its picture.
// m_14, m_44, m_48 and m_4c are only copied when two cameras are blended (camera/blendcamera.cpp); nothing else reads or sets them.
struct __declspec(align(16)) CCamOut
{
    char        pad00[0x10];
    float       m_fov;            // +0x10 field of view (degrees)
    float       m_14;           // +0x14
    char        pad18[0x20 - 0x18];
    CVec4       quat;           // +0x20
    CVec4       pos;            // +0x30
    CCamLens   *m_lens;           // +0x40 the view it is for: Place keeps its corners out of the scenery
    int         m_44;           // +0x44
    int         m_48;           // +0x48
    bool        m_4c;           // +0x4C

    // quat and pos as one CQuatPos. The pose must be written through this, with CQuatPos::FromMatrix (0x15DA10).
    CQuatPos &Pose() { return *(CQuatPos *)&quat; }
};
typedef char CheckSize_CCamOut[sizeof(CCamOut) == 0x50 ? 1 : -1];

// What a rig looks at (CCamRig::m_aim).
enum ERigAim
{
    RIGAIM_CAR_ONCE = 0,        // the car, when the rig is placed; the rig does not turn afterwards
    RIGAIM_CHASE = 1,           // turns only as far as keeps the car near the middle of the picture, and the field of view follows the distance
    RIGAIM_CHASE_FAST = 2,      // the same with other limits
    RIGAIM_CHASE_PITCH = 3,     // the same with a fixed field of view and the car always in the middle from side to side
    RIGAIM_CAR = 4,             // the car
    RIGAIM_MIRROR = 5,          // the place opposite the rig, seen from the car
    RIGAIM_POINT = 6            // the point at m_aimAngle and m_aimDistance from the car
};

// How a rig moves (CCamRig::m_mode).
enum ERigMove
{
    RIGMOVE_ROAD         = 0,   // with the car's place on the road (SubjectEye), at a fixed height above the ground; glides to m_goal
    RIGMOVE_CAR          = 1,   // with the car itself, at most so high above the road
    RIGMOVE_STILL        = 2,
    RIGMOVE_STILL_PUSHED = 3    // stands still, but scenery between it and the car moves it forward for good
};

// The rig. CB3ClusterRig (race/flowrecord.h) is the same object, seen from the crash camera.
struct __declspec(align(16)) CCamRig
{
    CMatrix    m_look;          // +0x00 the frame of the car (CCamCtl::Select), row 3 its place
    CMatrix    m_mat;           // +0x40 the camera (rows: left, up, at, pos)
    int        m_80;            // +0x80
    CRigOwner *m_owner;         // +0x84 the entry of the car
    char       pad88[0x90 - 0x88];
    CVec4      m_carPos;        // +0x90 w = the camera's distance from it
    CVec4      m_offset;        // +0xA0 the camera's place in the car's frame
    float      m_angle;         // +0xB0 round the car, degrees
    float      m_height;        // +0xB4 above the car
    float      m_fov;           // +0xB8 degrees
    float      m_aimDistance;   // +0xBC of the point looked at (RIGAIM_POINT)
    float      m_aimAngle;      // +0xC0 the same, degrees
    int        m_stream;        // +0xC4 index of the world stream and of the crash record (g_flowRecords)
    int        m_aim;           // +0xC8 ERigAim
    int        m_mode;          // +0xCC ERigMove
    bool       m_onCrossLine;     // +0xD0 the height comes from the road's cross line instead of the ground

    void Refresh();                                                 // 0x15A790
    void Prepare(float aspect);                                     // 0x15A970

    // 0x159D60: this on the stack, mode=EAX, owner=ECX, pos=EDX, the rest on the stack, ret 0x18.
    void Start(int mode, CRigOwner *owner, const CVec4 *pos, int aim, float fov, int aspect, int stream, bool onCrossLine);
    void Resume(float aspect);                                      // 0x15A030 (this=EDI, ret 4; the caller pushes the raw dword)
    void PlaceByAngle();                                         // 0x15A710
    void Export(CCamOut *out);                                      // 0x15B100
};
typedef char CheckSize_CCamRig[sizeof(CCamRig) == 0xE0 ? 1 : -1];

// The base class of the cameras (vtables 0x3A9384, 0x3A93D0, 0x3A94FC, 0x3A975C, 0x3A9C28 and 0x3AA0C4 share its slots 0 and 1).
// In each of them slot 2 starts the camera and gives its first pose, slot 3 takes one argument and does nothing except in 0x3A93BC
// (0x249B0), and slot 4 gives the pose of a frame.
class CCameraBase
{
public:
    virtual void Construct();                         // 0x15B160 (camerarig.cpp): clears the byte at +4
    virtual void Destruct() {}                       // 0x20CD0 (NullFunction)
};

// The camera that uses the rig; it can also glide from one placement to the next.
class CB3BehaviourCluster : public CCameraBase
{
public:
    virtual bool Prepare(CCamOut *out);            // slot 2, 0x15B270 (callee-pop 4)
    virtual void Release(int) {}                    // 0x249B0
    virtual void Update(CCamOut *out, float dt);   // 0x15B540 (callee-pop 8)

    char    m_pad04[0x10 - 4];
    CCamRig m_rig;              // +0x10
    CCamRig m_goal;             // +0xF0 where the rig glides to
    CVec4   m_glideVelocity;    // +0x1D0 of (distance, angle, height, fov)
    bool    m_moved;            // +0x1E0 Place moved the camera out of the scenery
    bool    m_hasGoal;          // +0x1E1 set again each frame that m_goal holds a goal
};
typedef char CheckSize_CB3BehaviourCluster[sizeof(CB3BehaviourCluster) == 0x1F0 ? 1 : -1];

// 0x15B320: the camera in EAX, dt in XMM5 (caller-pop); glides the rig towards the goal.
void GlideToGoal(CB3BehaviourCluster *cam, float dt);
extern float g_camDampTime;                                           // 0x3F713C (1.0): GlideToGoal's damping time

extern float g_camFovMin;                                           // 0x003F7128 (25.0)
extern float g_camFovMax;                                           // 0x003F712C (90.0)
extern float g_camDeadZoneSideA;                                             // 0x3F7110 (0.3) Resume/Prepare: how far to the side the car may be before the camera turns, as a share of the field of view; m_aim 1, 3
extern float g_camDeadZoneUpA;                                              // 0x3F7114 (0.1) the same up and down
extern float g_camShownWidthA;                                         // 0x3F7118 (15.0) metres the picture shows at the car, m_aim 1
extern float g_camDeadZoneSideB;                                             // 0x3F711C (0.1) m_aim 2
extern float g_camDeadZoneUpB;                                              // 0x3F7120 (0.1) m_aim 2
extern float g_camShownWidthB;                                         // 0x3F7124 (40.0) m_aim 2
extern float g_camFovBlend;                                         // 0x3F7130 (0.2)
// 0x159C90: basis=EAX, dir=ECX, angle=XMM1, out/height on the stack, caller-pop. Transforms
// (dir->w * sin(angle), height, dir->w * cos(angle)) by the basis rows 0-2 with dir as the origin row, into *out.
// Must keep the order of the parameters, for the caller 0x15A970.
void Solve(CVec4 *out, const CVec4 *dir, const CMatrix *basis, float angle, float height);
float __stdcall FovToShow(float rise, float run);                            // 0x159C10

#endif
