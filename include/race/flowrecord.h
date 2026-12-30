// The camera that shows a player's crash (CB3CrashCameraDirector; src/race/crashcamera.cpp): it tries shots around the crashed cars and takes the
// one that shows most. And what it weighs them with, CB3CrashAnalyser (src/race/flowrecord.cpp): the cars worth looking at in a crash or
// takedown, each with a score, in a tree of spheres. Records are 0x1050 bytes at 0x00737710, one per CB3PlayerCameraManager::m_index.
// CB3CrashCameraDirector is embedded at CB3PlayerCameraManager+0x18 (CPlayerFlowPart in race/playerflow.h names less of it).
#ifndef RACE_FLOWRECORD_H
#define RACE_FLOWRECORD_H

#include "core/inobject.h"
#include "cg1/spheretree.h"
#include "camera/cameratuning.h"
#include "vehicle/carentity.h"
#include "vehicle/poolcar.h"

struct CB3PlayerCameraManager;

// What a node of the tree weighs. The node of a car points at the car's CB3ChildBody, of which only m_score (+0x60) is read here; the
// node of a group points into CB3CrashAnalyser::m_weights, where only the float at +0x00, the sum of its cars, exists.
struct CFlowLeaf
{
    float m_weightSum;                     // +0x00
    char  pad04[0x60 - 0x04];
    float m_weight;                     // +0x60
};

// A node of a small tree (list link at +0x14, child list at +0x28, as SSphereNode).
struct CFlowNode
{
    float      m_sphere[4];         // +0x00 centre, radius
    char       pad10[4];
    SListLink  m_link;              // +0x14
    char       pad1c[0x24 - 0x1C];
    int        m_numChildren;       // +0x24
    SListLink  m_children;          // +0x28
    char       pad30[4];
    CFlowLeaf *m_leaf;              // +0x34
    char       pad38[0x40 - 0x38];
};

// One car worth looking at: its sphere in the record's tree (0x70 bytes).
struct CB3ChildBody
{
    SSphereNode   node;             // +0x00
    CCarEntity   *m_car;            // +0x40 with m_driverKind 4 a traffic wreck (CPoolCar), which has no racer
    CB3ChildBody *m_closestTo;      // +0x44 the entry of the car it will come closest to
    float         m_sinceContact;             // +0x48 seconds since it was added or touched another car (probably)
    int           m_contactImpulse; // +0x4C the bits of a float: how hard its last contact was (SFxContactRec::m_impulse); no reader found
    float         m_closeness;      // +0x50 how close it will come to m_closestTo: 0 = not near, 1 = centre on centre
    float         m_passTime;       // +0x54 and when
    float         m_pathAlong;      // +0x58 where it is along the flow camera's path,
    float         m_pathDist;       // +0x5C and how far from it
    float         m_score;          // +0x60 how interesting it is (FlowEntryScore)
    int           m_index;          // +0x64 in CB3CrashAnalyser::m_entries
    bool          m_touched;        // +0x68 it touched another car
    bool          m_dead;           // +0x69 the car is gone, and the entry free
    bool          m_awarded;        // +0x6A counted in the crash score by the flight over the wrecks (FlowScanEntries)
    char          pad6B[0x70 - 0x6B];
};

// The cars worth looking at.
struct CB3CrashAnalyser : CSphereTree
{
    char        pad44[0x60 - sizeof(CSphereTree)];
    CFlowNode   m_treeNodes[10];    // +0x60 the tree's nodes (CSphereTree::m_nodes)
    CB3ChildBody  m_entries[30];      // +0x2E0
    CCarEntity *m_owner;            // +0x1000 the car the crash belongs to
    int         m_cur;              // +0x1004 current entry
    float       m_weights[10];      // +0x1008 the weight of each tree node (CFlowLeaf::m_weightSum)
    int         m_numEntries;       // +0x1030
    int         m_nextEntry;             // +0x1034
    int         m_numCrashed;             // +0x1038 cars that this racer's crash set off (counted by CB3VehiclePhysics::Arm); below 3 the crash camera may come closer
    int         m_slot;             // +0x103C the owner's m_racerIndex: a car crashed by this racer belongs to the crash
    float       m_sinceAward;       // +0x1040 seconds since a car of the flow camera's path was counted
    int         m_ownerSlice;       // +0x1044 CRaceProgress::slice of the owner at the start (nothing reads it)
    bool        m_racerClose;       // +0x1048 a racer is close behind the owner
    bool        m_active;             // +0x1049
    char        pad104A[0x1050 - 0x104A];

    void Clear();                           // 0x1650D0 (this=EDI)
    void Setup();                           // 0x163E70 (this=ECX)
    void UpdateAnalysis(float dt);             // 0x164FB0 (this=EAX, ret 4)
    void UpdateCollisionOdds();                     // 0x1645A0 (this=EAX)
    float GetFrustumInterest(const CVec4 *query, const void *b);   // 0x164C80 (this=EAX, ret 8)
    bool Begin(CCarEntity *owner);          // 0x163F70 (this=ECX, owner=EAX)
    void ApplyContacts();                   // 0x1643B0 (this=EDI)
    void ForCars();                         // 0x164040 (this=EAX)
    void AddCollidingBody(CCarEntity *car);      // 0x164080 (this=EDI, ret 4)
    CFlowNode *LargestCluster();               // 0x164920 (this=ECX)
    CFlowLeaf *BestLeaf(CFlowNode *n);      // 0x1648C0 (this=ECX, ret 4)
    float      SumWeights(CFlowNode *n);    // 0x164A60 (this=ECX, ret 4)
};

struct CB3CrashCameraDirector;
// A shot: a camera pose and lens to be tried, built on the stack of the functions that look for one. The same object as CCamRig (camera/camerarig.h).
struct __declspec(align(16)) CB3ClusterRig
{
    CMatrix       m_look;           // +0x00 the frame of the car, row 3 its place
    CMatrix       m_mat;            // +0x40 the camera (rows: left, up, at, pos)
    int           m_80;             // +0x80
    CB3ChildBody *m_owner;          // +0x84 the entry of the car
    char          pad88[0x90 - 0x88];
    CVec4         m_carPos;         // +0x90 w = the camera's distance from it
    CVec4         m_offset;         // +0xA0 the camera's place in the car's frame
    float         m_angle;          // +0xB0 round the car, degrees
    float         m_height;         // +0xB4 above the car
    float         m_fov;            // +0xB8 degrees
    float         m_aimDistance;    // +0xBC of the point looked at
    float         m_aimAngle;       // +0xC0 the same, degrees
    int           m_stream;         // +0xC4 index of the world stream and of the crash record
    int           m_aim;            // +0xC8 what the camera looks at (2 = chases the car)
    int           m_mode;           // +0xCC how the camera moves with the car, ERigMove; 4 (GetRigImpact) has no case: it stands still
    bool          m_onCrossLine;      // +0xD0 the height comes from the road's cross line instead of the ground
    char          padD1[0xE0 - 0xD1];

    void BuildStill(CB3CrashCameraDirector *part, CFlowLeaf *leaf);   // 0x165750 (this=EDI, ret 8)
    void BuildFollowing(CB3CrashCameraDirector *part, CFlowLeaf *leaf);  // 0x165840 (this=EDI, ret 8)
    // 0x1664E0 (this=EAX, part on the stack, ret 4): final shot setup of the chosen
    // candidate; returns the flow weight inside its frustum (XMM0).
    float FinishShot(CB3CrashCameraDirector *part);
};
// 0x15B170 (dst=EAX, src=ECX; camera/camerarig.cpp): copies a shot. Must have dst first, for 0x1662A0, 0x1659A0 and 0x165FA0, and
// must return it.
void *FlowSnapCopy(void *dst, const CB3ClusterRig *src);

// The camera that shows a shot, as the crash camera uses it: CB3BehaviourCluster (camera/camerarig.h). CB3PlayerCameraManager has two.
struct SClusterCamera
{
    char          pad00[0x10];
    CB3ClusterRig m_rig;            // +0x10
    CB3ClusterRig m_goal;           // +0xF0 where the rig glides to
    CVec4         m_glideVelocity;  // +0x1D0
    bool          m_moved;          // +0x1E0 the camera had to be moved out of the scenery
    bool          m_hasGoal;        // +0x1E1
};
typedef char CheckSize_SClusterCamera[sizeof(SClusterCamera) == 0x1F0 && sizeof(CB3ClusterRig) == 0xE0 ? 1 : -1];
typedef char CheckSize_CB3CrashAnalyser[sizeof(CB3CrashAnalyser) == 0x1050 && sizeof(CB3ChildBody) == 0x70 ? 1 : -1];

enum ECrashShot                         // CB3CrashCameraDirector::m_shotState: what the crash camera shows
{
    CRASHSHOT_FIRST        = 1,         // crash events (UpdateCrashMode): the first shot, behind the player's car
    CRASHSHOT_CRASHBREAKER = 2,         // the player's wreck, when its crashbreaker is ready or has gone off
    CRASHSHOT_IMPACT       = 3,         // a car that is about to hit another
    CRASHSHOT_CLUSTER      = 4,         // the largest group of cars
    CRASHSHOT_STANDING     = 5,         // other events (UpdateCrash): the camera stands still and turns after the car
    CRASHSHOT_FOLLOWING    = 6          // it moves with the car
};

// CB3CrashCameraDirector::m_impactShot: where GetRigImpact puts the camera, seen from the car. Each shot takes the next one.
enum EImpactShot
{
    IMPACTSHOT_LEFT   = 0,              // well to the left and a little ahead
    IMPACTSHOT_BEHIND = 1,
    IMPACTSHOT_RIGHT  = 2,              // well to the right and further ahead
    IMPACTSHOT_AHEAD  = 3
};

// Films a crash, one per player. In a crash event it goes from car to car while the crash goes on (UpdateCrashMode); after a crash in
// another event it stays with the player's car and looks for the side that shows most (UpdateCrash).
struct CB3CrashCameraDirector
{
    unsigned     m_randA;         // +0x00
    unsigned     m_randB;          // +0x04
    CB3CrashAnalyser *m_record;          // +0x08
    CB3PlayerCameraManager *m_flow;            // +0x0C
    SClusterCamera *m_camera;       // +0x10 CB3PlayerCameraManager::m_crashCamera
    struct SFlowPose *m_context;    // +0x14 CB3PlayerCameraManager::m_pose
    float        m_elapsed;              // +0x18 seconds since Start; 0 = the first frame
    float        m_timeLeft;              // +0x1C seconds this shot stays at least
    int          m_numShots;              // +0x20
    int          m_impactShot;              // +0x24 EImpactShot: the next one
    int          m_flowIndex;              // +0x28 the player's number: of the flow, the record and the world stream
    int          m_shotState;              // +0x2C ECrashShot
    bool         m_insideVehicle;              // +0x30 the camera was inside a vehicle once; it then stays further away
    bool         m_tallyView;       // +0x31 shows the still view behind the tally of a crash event (UpdateTally)
    bool         m_raised;          // +0x32 the camera has been raised because the car is at a blocked road node (UpdateCrash)
    bool         m_active;              // +0x33

    bool Start(bool tallyView);     // 0x1654C0 (this=EAX, ret 4)
    void Init(CB3PlayerCameraManager *flow);   // 0x165460 (this=EAX, flow=ECX)
    bool IsPlaceOnRoad(CWorldPos *ctx); // 0x166C30 (this=EAX, ret 4)
    bool IsPointInsideVehicle(void *p);      // 0x166D60 (this=EAX, ret 4; returns 0x162440's AL, used by 0x1662A0)
    bool IsAboveGround(CWorldPos *ctx); // 0x166C90 (this=EAX, ctx=ESI)
    void Update(float dt);          // 0x165940 (this=EAX, ret 4)
    void UpdateTally(float dt);     // 0x165F30 (this=EBX, ret 4)
    // 0x166DA0 (this=ESI, ownFov=AL, snap=ECX, countCars on the stack, ret 4): how much a shot shows: the number of cars, or their scores.
    float ShotWeight(bool ownFov, CB3ClusterRig *snap, bool countCars);
    void UpdateCrashMode(float dt);     // 0x1659A0 (this=ESI, ret 4)
    // 0x1655A0 (this=EDI, rig and owner on the stack, ret 8): puts the rig at the next of four places beside a car that is about to hit another.
    void GetRigImpact(struct CCamRig *rig, struct CRigOwner *owner);
    void UpdateCrash(float dt);     // 0x165FA0 (this=EDI, ret 4)
    // 0x1662A0 (this=EAX, p on the stack, ret 4): looks for a better shot of the same car and goes to it; false if it stays.
    bool FindInterpRig(void *p);
    // 0x1666A0 (this=EAX, five stack args, ret 0x14): picks height, distance and field of view by the size of
    // the crash and forwards to GetBestFitRigRotate (returns its 0/1/2 in EAX; 0x1662A0 reads it).
    int  GetMostInterestingRigRotate(CB3ClusterRig *snap, void *out, CB3ChildBody *e, int keep, bool countCars);
    // 0x166790 (this=EDI, e=EAX, seven stack args, ret 0x1C): builds 16 candidate
    // shots around the entry, scores them and applies the chosen one to `snap`; *out = its score.
    int GetBestFitRigRotate(CB3ChildBody *e, CB3ClusterRig *snap, void *out, float height, float distance, float fov, int keep, bool countCars);
};

bool IsCameraInVehicle(const CVec4 &pos, int slot);   // 0x162440 (cdecl, camera/cameratuning.cpp)
void __stdcall FlowSegDist(float *outT, float *outDist, const CVec4 *velA, const CVec4 *posA, const CVec4 *velB, const CVec4 *posB);   // 0x164480 (flowrecord.cpp)

#define g_flowRecords IN_OBJECT(g_world, 0x128d10, CB3CrashAnalyser (*)[])  // 0x00737710, stride 0x1050; two records (one per local player), ending at 0x7397B0
#define g_crashedTraffic IN_OBJECT(g_world, 0x123490, CPoolCar *(*)[])  // 0x00731E90 the wrecks of traffic cars
#define g_numCrashedTraffic IN_OBJECT(g_world, 0x12359c, int *)  // 0x00731F9C

struct CMatrix;
// A flow entry as the start-of-shot code sees it (0x1654F0): the entry is `this` (EDI).
struct CFlowEntryShot : CB3ChildBody
{
    void StartShot(CB3CrashCameraDirector *part, CMatrix *out);   // not used: 0x1654F0 is FlowStartShot below
};
void __stdcall FlowStartShot(CB3CrashCameraDirector *part, CMatrix *out, CB3ChildBody *entry);   // 0x1654F0 (entry=EDI, part and out on the stack, ret 8)

#endif
