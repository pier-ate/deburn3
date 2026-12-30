// CB3PlayerCameraManager: the camera director of a local player. It owns twenty camera states (behind the car, crash shots, replay shots, moves
// between two cameras, ...) and switches between them as messages come in. There are two, 0xC50 bytes each, at g_game+0x28980
// (0x004CFB20, vtable 0x3AA0E0, constructed by 0x15900). The states get it as the context of their messages (0x167F50).
#ifndef RACE_PLAYERFLOW_H
#define RACE_PLAYERFLOW_H

#include "core/inobject.h"
#include "cg1/statemachine.h"

// The ids of its states (g_flowStateTable, race/playerflow.cpp): their names in the game are S_PCINACTIVE, S_PCINGAME__ and so on, in
// base 40 (cg1/cgsid.h; `python tools/numbernames.py --id` reads them).
#define CAMSTATE_INACTIVE       0xBA38E6DC828A38A1ui64
#define CAMSTATE_INTRO          0xBA38E6DCF8C737FFui64
#define CAMSTATE_ROLLING_START  0xBA38E8350DC6A797ui64
#define CAMSTATE_IN_GAME        0xBA38E6DCA6D42A7Fui64
#define CAMSTATE_OUTRO          0xBA38E7C8878337FFui64
#define CAMSTATE_DEBUG          0xBA38E61539F397FFui64
#define CAMSTATE_CRASH          0xBA38E5FB73BFF1FFui64
#define CAMSTATE_REPLAY         0xBA38E82B9CC11F7Fui64
#define CAMSTATE_CRASH_MODE     0xBA38E5FB73BF9888ui64
#define CAMSTATE_EDITOR         0xBA38E63A96099FBFui64
#define CAMSTATE_PLAYER         0xBA38E7E5A4EF2BBFui64

struct CB3PlayerCameraManager;
struct CVec4;
class CB3CameraEditor;                      // camera/cameratuning.h
struct CCarCameraTuning;
struct CB3World;

// The crash camera's state, embedded at CB3PlayerCameraManager+0x18; race/flowrecord.h's CB3CrashCameraDirector is the full view of it.
struct CPlayerFlowPart
{
    char         m_pad00[0x0C];
    CB3PlayerCameraManager *m_flow;                // +0x0C
    char         m_pad10[0x33 - 0x10];
    bool         m_active;                  // +0x33

    void Reset();                       // 0x166EB0 (race/placement; this=ECX)
};

// One key of a flow camera track (0x20 bytes): when it starts and how to move into it.
struct CCamKey
{
    float          time;                // +0x00
    char           pad04[0x14 - 0x04];
    unsigned int   flags;               // +0x14 bit 31 = valid, 0xF0 = move type, 0x300 = 1 stops the world, 2 lets it run
                                        // again, 0xC00 = 0x800 ends the intro (each read when the key is reached)
    char           pad18[0x20 - 0x18];
};

enum ECameraTrackClock                  // CFlowCamera::mode: what decides which key is current. 2 acts as 1
{
    CAMTRACK_BY_PROGRESS = 0,           // how far the player has got in the race
    CAMTRACK_BY_TIME     = 1,           // the manager's clock (the intro)
    CAMTRACK_AFTERMATH   = 3            // no keys: Start only shows CAMVIEW_AFTERMATH
};

// A track of camera keys (which camera when) at CB3PlayerCameraManager+0x50. The first 16 bytes are the
// request the flow states fill in (keys, count, mode, live flag); the runtime state follows it
// (CFlowCameraTrack, 0x20 bytes in all, overlaying CB3PlayerCameraManager's padding at +0x60).
struct CFlowCamera
{
    int  keyTable;                      // +0x00 a CCamKey * (Keys())
    int  numKeys;                       // +0x04
    int  mode;                          // +0x08 ECameraTrackClock
    bool active;                        // +0x0C driven by the race (otherwise by the frame clock)

    void Start();                       // 0x166F80 (this=EBX)
    void Update();                      // 0x167040 (this=EAX)
};

// The same while it plays: which key is current, and whether its camera still has to be switched to.
struct CFlowCameraTrack : CFlowCamera
{
    CB3PlayerCameraManager *flow;                  // +0x10
    float        now;                   // +0x14
    int          index;                 // +0x18 current key
    bool         pending;               // +0x1C the current key still has to be entered

    CCamKey *Keys() const { return (CCamKey *)keyTable; }
    bool Advance();                     // 0x167150 (this=EDI)
};

enum ECameraBlendClock                  // CFlowTimer::mode: the clock it counts
{
    BLENDCLOCK_GAME = 0,                // the manager's, slowed down with the game
    BLENDCLOCK_REAL = 1,                // the manager's without the slow motion
    BLENDCLOCK_OWN  = 2                 // one of its own, which stops while no blend is updated
};
enum ECameraBlendCurve                  // CFlowTimer::curve
{
    BLENDCURVE_LINEAR       = 0,
    BLENDCURVE_VERY_SMOOTH  = 1,        // the smooth curve applied twice
    BLENDCURVE_SPRING       = 2,        // the turn is linear, the place follows as if on a spring
    BLENDCURVE_SMOOTH       = 3         // slow at both ends
};

// The move from one camera to another, at CB3PlayerCameraManager+0x920: how long it lasts, how far it is, and the poses it blends. The same
// object as CB3BehaviourInterpolate (camera/flowtimercamera.h). Elapsed() (0x0015D6C0, this=ECX, result in XMM0) switches on `mode`.
struct CFlowTimer
{
    char  pad000[0x10];
    char  startPose[0x50];              // +0x010 the pose of the camera left (a CCamOut, as the next three)
    char  endPose[0x50];                // +0x060 the pose of the camera entered
    char  beforePose[0x50];             // +0x0B0 of the camera before the one left (curve 2)
    char  afterPose[0x50];              // +0x100 of the camera after the one entered (curve 2)
    float followVelocityRaw[4];         // +0x150 a CVec4 (must stay an array: an aligned member would move the fields)
    char *owner;                        // +0x160
    float startTime;                         // +0x164
    float duration;                         // +0x168 (CB3PlayerCameraManager+0xA88)
    float ownTime;                         // +0x16C
    int   fromState;                         // +0x170 (CB3PlayerCameraManager+0xA90)
    int   toState;                         // +0x174 (CB3PlayerCameraManager+0xA94)
    int   beforeState;                         // +0x178
    int   afterState;                         // +0x17C
    int   curve;                         // +0x180
    int   mode;                         // +0x184
    bool  noBefore;                         // +0x188
    bool  noAfter;                         // +0x189

    float Elapsed();                    // 0x0015D6C0
    float Progress();                   // 0x0015D730 (this=ECX): Elapsed() / duration
    // Expands in CB3BehaviourInterpolate::Prepare (slot 2 of vtable 0x3AA0C4): copies the camera pose into the timer's four pose records (+0x10, +0x60,
    // +0xB0, +0x100) and hands them to the flow's camera states.
    __forceinline bool Apply(const struct CCamOut *out);    // 0x0015D170
    // 0x0015D090: this, `to` and `curve` on the stack (ret 0xC), mode in EAX, `from` in ECX, seconds in XMM0.
    // Must keep the order of the parameters, for its one caller (0x167150).
    void Start(int to, int curve, int from, float seconds, int mode);
    // 0x0015D7C0: this in EAX, pos and dt on the stack (ret 8). Advances the timer's two pose
    // records and damps the follow point pos towards the pose along the velocity at +0x150.
    void TrackPose(CVec4 *pos, float dt);
    // 0x0015D340 (expands in CB3BehaviourInterpolate::Update, slot 4 of vtable 0x3AA0C4). Advances the timer and blends the pose
    // records at +0x10 and +0x60 into `out`.
    __forceinline void Update(struct CCamOut *out, float dt);
};

// 0x0015CDF0: spherical interpolation of two unit quaternions (a, b on the stack, t on the
// stack, hidden return slot in EAX, caller-pop); nlerp-like blend near parallel.
CVec4 QuatSlerp(const CVec4 *a, const CVec4 *b, float t);
extern float g_camFollowGain;       // 0x3F7204 (1.0)
extern float g_camFollowDamp;       // 0x3F7208 (15.0)

// The first argument of g_playerFlows[..].Notify: what the camera of a player is to do. Most of them ask for one of the
// CAMSTATE_ states; the state that is current decides (src/race/*camerastate.cpp). Not named: 1 to 4, which score.cpp sends for a
// slam or shunt and no state answers; and 5, which nothing sends.
enum ECameraEvent
{
    CAMEVENT_BOOST           = 0,       // the player starts to boost: a shake
    CAMEVENT_CRASHBREAKER    = 6,       // the player's own explosion: a shake
    CAMEVENT_SHOW_TAKEDOWN   = 9,       // circle round the car just taken down
    CAMEVENT_END_TAKEDOWN    = 0xA,     // and back to the player's car
    CAMEVENT_SHOW_SIGNATURE  = 0xB,     // a signature takedown: two pictures of the car, from behind and from the side
    CAMEVENT_AFTERMATH       = 0xC,     // the end of a crash event: the flight over the wrecks
    CAMEVENT_LEAVE_DEBUG     = 0xD,     // back from the free camera
    CAMEVENT_WORLD_READY     = 0x17,    // leave the inactive state
    CAMEVENT_CHANGE_VIEW     = 7,       // the button that switches between the two views
    CAMEVENT_LOOK_BACK       = 8,       // sent again every frame while the button is held
    CAMEVENT_INACTIVE        = 0xE,
    CAMEVENT_INTRO           = 0xF,     // before the start
    CAMEVENT_ROLLING_START   = 0x10,    // the 4.5 seconds before an offline race: three cameras round the moving car
    CAMEVENT_IN_GAME         = 0x11,
    CAMEVENT_OUTRO           = 0x12,    // the player has finished
    CAMEVENT_CRASH_RECORD    = 0x13,    // the player's crash has its record (SCrashRecord, the second argument); no state answers it
    CAMEVENT_REPLAY          = 0x14,
    CAMEVENT_CRASH_MODE      = 0x15,
    CAMEVENT_EDITOR          = 0x16,
    CAMEVENT_ORBIT           = 0x18,    // the free camera circles round its car (debugcamerastate.cpp); nothing sends it
    CAMEVENT_TALLY           = 0x19     // the tally after a crash event (frontend/screens/resulttally.cpp): a still view of the wrecks
};

// Bits of CB3PlayerCameraManager::m_flags: bit n is set while sub-state n (CB3PlayerCameraManager::m_states[n]) is active.
enum { PLAYERFLOW_BLENDING = 0x400, PLAYERFLOW_AFTERMATH = 0x2000 };

enum { kPlayerFlowNumStates = 20 };

// The sub-states: the index into CB3PlayerCameraManager::m_states, the argument of SetActiveBehaviour, LeaveSubState and
// TestFlag, and CFlowTimer::fromState / toState.
enum ECameraView
{
    CAMVIEW_FREE       = 0,             // the free camera (CB3PlayerCameraStateDebug)
    CAMVIEW_TAKEDOWN   = 1,             // at the car taken down
    CAMVIEW_BEHIND     = 2,             // behind the player's car
    CAMVIEW_LOOK_BACK  = 4,             // backwards from the car
    CAMVIEW_BUMPER     = 5,             // forwards from the car
    CAMVIEW_CRASH      = 6,
    CAMVIEW_LAST_CRASH = 7,             // the crash shot before, to blend from
    CAMVIEW_ROADSIDE   = 8,             // from the side of the road or ahead on it (m_trackSideMode)
    CAMVIEW_BLEND      = 0xA,           // the glide between two others (m_timer)
    CAMVIEW_KEY        = 0xB,           // the current key of a camera track (m_curKey)
    CAMVIEW_NEXT_KEY   = 0xC,
    CAMVIEW_AFTERMATH  = 0xD,           // the flight over the wrecks
    CAMVIEW_SHAKE      = 0xF,           // added to another one: m_shake
    CAMVIEW_START_1    = 0x11,          // the three cameras of the rolling start
    CAMVIEW_START_2    = 0x12,
    CAMVIEW_START_3    = 0x13
};

// A sub-state of the flow, as the flow calls it: slot 2 enters it with the flow's message
// context, slot 3 leaves it. These are the cameras (CCameraBase, camera/camerarig.h).
class CFlowState
{
public:
    virtual void v0();
    virtual void v1();
    virtual void Enter(void *context);  // +0x08
    virtual void Leave(int arg);        // +0x0C
    virtual void Update(void *context, float dt);   // +0x10 each frame while the state is active
    bool m_posed;                          // +0x04 set once the state has been handed a pose
};

// The pose of the player's camera, which the sub-states fill in and the view camera follows (CB3PlayerCameraManager+0x250). The
// same object as CCamOut (camera/camerarig.h) and CViewTarget (cg1/viewcamera.h).
struct SFlowPose
{
    char               pad00[0x10];
    float              m_fov;           // +0x10 degrees
    char               pad14[0x20 - 0x14];
    float              m_orientation[4];    // +0x20 a CQuat
    float              m_position[4];   // +0x30 a CVec4
    class CViewCamera *m_view;          // +0x40 the camera that follows this pose
    char               pad44[0x50 - 0x44];

    const struct CQuat &Orientation() const { return *(const struct CQuat *)m_orientation; }
    const CVec4 &Position() const { return *(const CVec4 *)m_position; }
};

// One of the three cameras of the rolling start (0x40 bytes; CB3BehaviourOffset, camera/cameratuning.h).
struct SFlowStartShot
{
    char          pad00[8];
    unsigned char m_point;              // +0x08 which set of places round the car: first index of g_camEyePts
    char          pad09[0x40 - 0x09];
};

// The camera director. CB3Game holds two at +0x28980 (game/b3game.h).
struct CB3PlayerCameraManager : CStateMachine
{
    CPlayerFlowPart  m_part;            // +0x18
    char             m_pad34[0x50 - 0x18 - sizeof(CPlayerFlowPart)];
    CFlowCamera      m_camera;          // +0x50
    char             m_pad60[0xC8 - 0x60];
    float            m_flyOrbitAngle;              // +0xC8
    char             m_padCC[0xF9 - 0xCC];
    bool             m_flyAutoOrbit;              // +0xF9
    char             m_padFA[0x250 - 0xFA];
    union
    {
        char         m_context[0x50];   // +0x250 handed to CFlowState::Enter
        SFlowPose    m_pose;            // the same
    };
    CFlowState      *m_states[kPlayerFlowNumStates];   // +0x2A0
    char             m_chaseCamera[0x80];   // +0x2F0 sub-state 1 (CChaseState, camera/cameratuning.h)
    char             m_pad370[0x400 - 0x370];
    SFlowStartShot   m_startShots[3];   // +0x400 sub-states 17 to 19
    char             m_pad4C0[0x500 - 0x4C0];
    char             m_shake[0x20];     // +0x500 sub-state 15: shakes the picture (CB3BehaviourEffect, camera/flowblend.h)
    char             m_pad520[0x540 - 0x520];
    char             m_crashCamera[0x1F0];      // +0x540 sub-state 6: shows the crash (SClusterCamera, race/flowrecord.h)
    char             m_lastCrashCamera[0x1F0];  // +0x730 sub-state 7: the shot before, to blend from (the same)
    CFlowTimer       m_timer;           // +0x920
    char             m_pad_aa8[0xAB8 - 0x920 - sizeof(CFlowTimer)];
    CCamKey         *m_curKey;             // +0xAB8 key the camera is on
    char             m_padABC[0xAC4 - 0xABC];
    CCamKey         *m_nextKey;             // +0xAC4 key it is moving to
    char             m_padAC8[0xB70 - 0xAC8];
    int              m_trackSideRacer;             // +0xB70 racer index (copied from m_racer)
    char             m_padB74[0xB80 - 0xB74];
    int              m_trackSideMode;             // +0xB80 0 from the side of the road, 1 from ahead on it (camera/roadsidecamera.h)
    char             m_padB84[0xC18 - 0xB84];
    bool             m_aftermathReached;             // +0xC18
    bool             m_aftermathFixed;             // +0xC19
    char             m_padC1A[0xC20 - 0xC1A];
    unsigned __int64 m_flags;           // +0xC20 (cleared by 0x1680E5)
    float            m_time;             // +0xC28
    float            m_timeNoSlowMo;    // +0xC2C the same without the slow motion
    int              m_index;           // +0xC30 (0x1680FF: stride 0x1050 records at 0x737710)
    int              m_racer;           // +0xC34 index into g_raceState.racers / g_racerSlots
    int              m_keyCursor;       // +0xC38 the next key of the replay camera's table (Tick)
    int              m_viewState;       // +0xC3C the sub-state of the view the player drives with: CAMVIEW_BEHIND or CAMVIEW_BUMPER
    int              m_curState;             // +0xC40 current sub-state
    bool             m_live;             // +0xC44 sub-states are live (enter/leave are called)
    bool             m_fixedFov;        // +0xC45 the field of view is set back to 90 degrees each frame (only Setup's store, false, is known)
    bool             m_cutThisFrame;             // +0xC46
    bool             m_introRunning;             // +0xC47 from the start of the intro until the key that ends it, or until its state is left
    char             m_padC48[0xC50 - 0xC48];

    bool TestFlag(int bit) const;       // 0x36220 (this=ESI, bit=ECX; src/render/streaks.cpp)
    void SetActiveBehaviour(int what);         // 0x167CE0 (this=ESI, what on the stack, ret 4)
    void LeaveSubState(int index);      // 0x167C90 (this=ESI, index in EDI)
    // Slot 0, 0x15560: forwards to CStateMachine::Init (jmp 0x1B4170). Only reached through
    // the vtable; the game's direct calls (0x167400) name the base explicitly.
    virtual void Init(int context, const CStateEntry *table, CStateClock *clock);
    virtual void Shutdown();            // 0x167BE0 (thunk to CStateMachine::Shutdown 0x1B41F0)
    bool IsPlayerVisible();                 // 0x167BF0 (this=ESI) really: whether the player's own car is drawn
    float ProgressDistance();            // 0x167E10 (this=EAX, result in XMM0)
    void Setup(int index);              // 0x1673E0 (this=ECX, index=EAX)
    void Tick(float dt);                // 0x167940 (this=ESI, dt on the stack, ret 4)

    // What both directors share. The names but the third are those of the PS2 version (B3PlayerCameraManager.cpp).
    static CB3CameraEditor mgCameraEditor;  // 0x0047A0D0 the loader of the camera moves (camera/cameratuning.h)
private:
    static bool mbLoadedAftermath;      // 0x0047A130 our name: the flight over the wrecks is loaded (Data\After.kfs, PrepareCameraBuffer)
    static bool mbLoadedReplay;         // 0x0047A131
    static bool mbLoadedIntro;          // 0x0047A132 the move before an event is loaded (Data\Intro.kfs)
    static char *mgpCameraBuffer;       // 0x0047A134 the race camera data block (CRaceCamData)

    friend bool PrepareCameraBuffer();
    friend void ReleaseWorld(CB3World *mgr);
    friend CCarCameraTuning *AcquireSlot(unsigned __int64 id);
    friend void ReleaseSlot(unsigned __int64 id);
    friend class CB3BehaviourAftermath;
    friend class CB3PlayerCameraStateIntro;
    friend class CB3PlayerCameraStateCrashMode;
    friend struct HarnessCameraAccess;      // harness/camera/cameratuning.drv.cpp
};
typedef char CheckSize_CPlayerFlow[sizeof(CB3PlayerCameraManager) == 0xC50 ? 1 : -1];

#define g_playerFlows IN_OBJECT(g_game, 0x28980, CB3PlayerCameraManager (*)[2])  // 0x004CFB20 (g_game+0x28980)

#endif
