// The camera that shows a player's crash (CB3CrashCameraDirector; src/race/crashcamera.cpp): it tries shots around the crashed cars and takes the
// one that shows most. And what it weighs them with, CB3CrashAnalyser (src/race/flowrecord.cpp): the cars worth looking at in a crash or
// takedown, each with a score, in a tree of spheres. Records are 0x1050 bytes at 0x00737710, one per CB3PlayerCameraManager::m_index.
// CB3CrashCameraDirector is embedded at CB3PlayerCameraManager+0x18 (CPlayerFlowPart in race/playerflow.h names less of it).
#ifndef RACE_FLOWRECORD_H
#define RACE_FLOWRECORD_H

#include "core/inobject.h"
#include "cg1/spheretree.h"
#include "camera/cameratuning.h"

struct CB3PlayerCameraManager;

// Leaf the node tree points at; +0x00 doubles as an accumulator, +0x60 is the weight.
struct CFlowLeaf
{
    float m_weightSum;                     // +0x00
    char  pad04[0x60 - 0x04];
    float m_weight;                     // +0x60
};

// A node of a small tree (list link at +0x14, child list at +0x28, as SSphereNode).
struct CFlowNode
{
    char       pad00[0x14];
    SListLink  m_link;              // +0x14
    char       pad1c[0x24 - 0x1C];
    int        m_numChildren;       // +0x24
    SListLink  m_children;          // +0x28
    char       pad30[4];
    CFlowLeaf *m_leaf;              // +0x34
    float      m_0C() const { return *(const float *)(pad00 + 0x0C); }
};

// The driver state reached through a car (a CKeyObj extended to +0x19BC).
struct CFlowDriver : CKeyObj
{
    char        pad18D0[0x19BC - 0x18D0];
    signed char m_slot;             // +0x19BC
};

// A car, as far as this needs it.
struct CFlowCar
{
    char         pad00[0x218];
    signed char  m_slot;            // +0x218
    char         pad219[0x13F4 - 0x219];
    CFlowDriver *m_driver;          // +0x13F4
};

// One car worth looking at: its sphere in the record's tree (0x70 bytes).
struct CB3ChildBody
{
    SSphereNode node;               // +0x00
    CFlowCar   *m_car;              // +0x40
    char        pad44[0x69 - 0x44];
    bool        m_keep;             // +0x69
    char        pad6A[0x70 - 0x6A];
};

// The cars worth looking at.
struct CB3CrashAnalyser : CSphereTree
{
    char        pad44[0x2E0 - sizeof(CSphereTree)];
    CB3ChildBody  m_entries[30];      // +0x2E0
    char        pad1000[4];
    int         m_cur;              // +0x1004 current entry
    char        pad1008[0x1030 - 0x1008];
    int         m_numEntries;       // +0x1030
    int         m_nextEntry;             // +0x1034
    char        pad1038[4];
    int         m_slot;             // +0x103C
    char        pad1040[0x1049 - 0x1040];
    bool        m_active;             // +0x1049
    char        pad104A[0x1050 - 0x104A];

    void Clear();                           // 0x1650D0 (this=EDI)
    void Setup();                           // 0x163E70 (this=ECX)
    void UpdateAnalysis(float dt);             // 0x164FB0 (this=EAX, ret 4)
    void UpdateCollisionOdds();                     // 0x1645A0 (this=EAX)
    float GetFrustumInterest(const CVec4 *query, const void *b);   // 0x164C80 (this=EAX, ret 8)
    bool Begin(CFlowCar *owner);            // 0x163F70 (this=ECX, owner=EAX)
    void ApplyContacts();                   // 0x1643B0 (this=EDI)
    void ForCars();                         // 0x164040 (this=EAX)
    void AddCollidingBody(CFlowCar *car);        // 0x164080 (this=EDI, ret 4)
    CFlowNode *LargestCluster();               // 0x164920 (this=ECX)
    CFlowLeaf *BestLeaf(CFlowNode *n);      // 0x1648C0 (this=ECX, ret 4)
    float      SumWeights(CFlowNode *n);    // 0x164A60 (this=ECX, ret 4)
};

struct CB3CrashCameraDirector;
// A shot: a camera pose and lens to be tried, built on the stack by UpdateReplay (the size is probably right, not certain).
struct __declspec(align(16)) CB3ClusterRig
{
    char data[0xE0];
    void Build(CB3CrashCameraDirector *part, CFlowLeaf *leaf);   // 0x165750 (this=EDI, ret 8)
    void Build2(CB3CrashCameraDirector *part, CFlowLeaf *leaf);  // 0x165840 (this=EDI, ret 8)
    // 0x1664E0 (this=EAX, part on the stack, ret 4): final shot setup of the chosen
    // candidate; returns the flow weight inside its frustum (XMM0).
    float FinishShot(CB3CrashCameraDirector *part);
};
// 0x15B170 (dst=EAX, src=ECX; camera/camerarig.cpp): copies a shot. Must have dst first, for 0x1662A0, 0x1659A0 and 0x165FA0, and
// must return it.
void *FlowSnapCopy(void *dst, const CB3ClusterRig *src);

// The crash camera.
struct CB3CrashCameraDirector
{
    unsigned     m_magicA;          // +0x00
    unsigned     m_magicB;          // +0x04
    CB3CrashAnalyser *m_record;          // +0x08
    CB3PlayerCameraManager *m_flow;            // +0x0C
    void        *m_540;             // +0x10
    void        *m_context;         // +0x14
    float        m_elapsed;              // +0x18 elapsed
    float        m_timeLeft;              // +0x1C
    int          m_numShots;              // +0x20
    int          m_impactShot;              // +0x24
    int          m_flowIndex;              // +0x28 flow index
    int          m_shotState;              // +0x2C
    bool         m_insideVehicle;              // +0x30
    bool         m_replay;              // +0x31
    char         pad32;
    bool         m_active;              // +0x33

    bool Start(bool b);             // 0x1654C0 (this=EAX, ret 4)
    void Init(CB3PlayerCameraManager *flow);   // 0x165460 (this=EAX, flow=ECX)
    bool IsPlaceOnRoad(CKeyCtx *ctx); // 0x166C30 (this=EAX, ret 4)
    bool IsPointInsideVehicle(void *p);      // 0x166D60 (this=EAX, ret 4; returns 0x162440's AL, used by 0x1662A0)
    bool IsAboveGround(CKeyCtx *ctx); // 0x166C90 (this=EAX, ctx=ESI)
    void Update(float dt);          // 0x165940 (this=EAX, ret 4)
    void UpdateReplay(float dt);    // 0x165F30 (this=EBX, ret 4)
    // 0x166DA0 (this=ESI, a=AL, snap=ECX, b stack, ret 4): frustum weight of the entries around the snapshot.
    float ShotWeight(bool a, CB3ClusterRig *snap, bool b);
    void UpdateCrashMode(float dt);     // 0x1659A0 (this=ESI, ret 4)
    // 0x1655A0 (this=EDI, rig and owner on the stack, ret 8): starts the camera rig in the next shot mode.
    void GetRigImpact(struct CCamRig *rig, struct CRigOwner *owner);
    void UpdateCrash(float dt);     // 0x165FA0 (this=EDI, ret 4)
    // 0x1662A0 (this=EAX, p on the stack, ret 4): re-frame test.
    bool FindInterpRig(void *p);
    // 0x1666A0 (this=EAX, five stack args, ret 0x14): picks a camera distance triple for the part's
    // state and forwards to GetBestFitRigRotate (returns its 0/1/2 in EAX; 0x1662A0 reads it).
    int  GetMostInterestingRigRotate(CB3ClusterRig *snap, void *ctl, CB3ChildBody *e, int a, bool b);
    // 0x166790 (this=EDI, e=EAX, seven stack args, ret 0x1C): builds 16 candidate
    // shots around the entry, scores them and applies the chosen one to `snap`; *out = its score.
    int GetBestFitRigRotate(CB3ChildBody *e, CB3ClusterRig *snap, void *out, float f1, float f2, float f3, int keep, bool b);
};

bool IsCameraInVehicle(const CVec4 &p, int v);   // 0x162440 (cdecl, camera/cameratuning.cpp)
void __stdcall FlowSegDist(float *outT, float *outDist, const CVec4 *a, const CVec4 *c, const CVec4 *b, const CVec4 *d);   // 0x164480 (crashcamera.cpp; velocity a at c, velocity b at d)

#define g_flowRecords IN_OBJECT(g_world, 0x128d10, CB3CrashAnalyser (*)[])  // 0x00737710, stride 0x1050; two records (one per local player), ending at 0x7397B0
#define g_flowCars IN_OBJECT(g_world, 0x123490, CFlowCar *(*)[])  // 0x00731E90
#define g_hudCarCount IN_OBJECT(g_world, 0x12359c, int *)  // 0x00731F9C

// A flow entry as the start-of-shot code sees it (0x1654F0): the entry is `this` (EDI).
struct CMatrix;
struct CFlowEntryShot : CB3ChildBody
{
    void StartShot(CB3CrashCameraDirector *part, CMatrix *out);   // not used: 0x1654F0 is FlowStartShot below
};
void __stdcall FlowStartShot(CB3CrashCameraDirector *part, CMatrix *out, CB3ChildBody *entry);   // 0x1654F0 (entry=EDI, part and out on the stack, ret 8)

#endif
