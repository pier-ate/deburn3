// Per-player flow record and the flow "part" state (src/race/race_001.cpp, 0x163DF0-0x166EB0).
// Records are 0x1050 bytes at 0x00737710 (one per CPlayerFlow::m_index). The part state is the
// object embedded at CPlayerFlow+0x18 (see CPlayerFlowPart in race/playerflow.h, which only
// declares the first 0x34 bytes). Names are placeholders.
#ifndef RACE_FLOWRECORD_H
#define RACE_FLOWRECORD_H

#include "core/inobject.h"
#include "cg1/spheretree.h"
#include "camera/cameratuning.h"

struct CPlayerFlow;

// Leaf the node tree points at; +0x00 doubles as an accumulator, +0x60 is the weight.
struct CFlowLeaf
{
    float m_00;                     // +0x00
    char  pad04[0x60 - 0x04];
    float m_60;                     // +0x60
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
    char        pad18CC[0x19BC - 0x18CC];
    signed char m_19BC;             // +0x19BC
};

struct CFlowCar
{
    char         pad00[0x218];
    signed char  m_slot;            // +0x218
    char         pad219[0x13F4 - 0x219];
    CFlowDriver *m_driver;          // +0x13F4
};

// One 0x70-byte slot of the record's sphere-node array.
struct CFlowEntry
{
    SSphereNode node;               // +0x00
    CFlowCar   *m_car;              // +0x40
    char        pad44[0x69 - 0x44];
    bool        m_keep;             // +0x69
    char        pad6A[0x70 - 0x6A];
};

struct CFlowRecord : CSphereTree
{
    char        pad44[0x2E0 - sizeof(CSphereTree)];
    CFlowEntry  m_entries[30];      // +0x2E0
    char        pad1000[4];
    int         m_cur;              // +0x1004 current entry
    char        pad1008[0x1030 - 0x1008];
    int         m_numEntries;       // +0x1030
    int         m_1034;             // +0x1034
    char        pad1038[4];
    int         m_slot;             // +0x103C
    char        pad1040[0x1049 - 0x1040];
    bool        m_1049;             // +0x1049
    char        pad104A[0x1050 - 0x104A];

    void Clear();                           // 0x1650D0 (this=EDI)
    void Setup();                           // 0x163E70 (this=ECX)
    void Func_164FB0(float dt);             // 0x164FB0 (this=EAX, ret 4)
    void Func_1645A0();                     // 0x1645A0 (this=EAX; not decompiled)
    float Func_164C80(const CVec4 *query, const void *b);   // 0x164C80 (this=EAX, ret 8)
    bool Begin(CFlowCar *owner);            // 0x163F70 (this=ECX, owner=EAX; p98)
    void ApplyContacts();                   // 0x1643B0 (this=EDI; p98)
    void ForCars();                         // 0x164040 (this=EAX)
    void Func_164080(CFlowCar *car);        // 0x164080 (this=EDI, ret 4; not decompiled)
    CFlowNode *Func_164920();               // 0x164920 (this=ECX; not decompiled)
    CFlowLeaf *BestLeaf(CFlowNode *n);      // 0x1648C0 (this=ECX, ret 4)
    float      SumWeights(CFlowNode *n);    // 0x164A60 (this=ECX, ret 4)
};

struct CFlowPartState;
// A 16-byte-aligned snapshot built on the stack by UpdateReplay (size is a guess from the frame).
struct __declspec(align(16)) CFlowSnapshot
{
    char data[0xE0];
    void Build(CFlowPartState *part, CFlowLeaf *leaf);   // 0x165750 (this=EDI, ret 8; not decompiled)
    void Build2(CFlowPartState *part, CFlowLeaf *leaf);  // 0x165840 (this=EDI, ret 8; p98)
    // 0x1664E0 (this=EAX, part on the stack, ret 4; race_001.cpp, mvploop79): final shot setup of the chosen
    // candidate; returns the flow weight inside its frustum (XMM0).
    float Func_1664E0(CFlowPartState *part);
};
// 0x15B170 (dst=EAX, src=ECX; camera/C_vt_003A93D0). h1k: the callers set up ECX first, so the source is the LAST
// argument (`dst = src` order), not `this`: 0x1662A0, 0x1659A0 and 0x165FA0 need it. Replaces CFlowSnapshot::Apply.
// It returns dst (an assignment operator's shape): without the result the body takes dst in ECX and src in EAX.
void *FlowSnapCopy(void *dst, const CFlowSnapshot *src);

struct CFlowPartState
{
    unsigned     m_magicA;          // +0x00
    unsigned     m_magicB;          // +0x04
    CFlowRecord *m_record;          // +0x08
    CPlayerFlow *m_flow;            // +0x0C
    void        *m_540;             // +0x10
    void        *m_context;         // +0x14
    float        m_18;              // +0x18 elapsed
    float        m_1C;              // +0x1C
    int          m_20;              // +0x20
    int          m_24;              // +0x24
    int          m_28;              // +0x28 flow index
    int          m_2C;              // +0x2C
    bool         m_30;              // +0x30
    bool         m_31;              // +0x31
    char         pad32;
    bool         m_33;              // +0x33

    bool Start(bool b);             // 0x1654C0 (this=EAX, ret 4)
    void Init(CPlayerFlow *flow);   // 0x165460 (this=EAX, flow=ECX)
    bool Func_166C30(CKeyCtx *ctx); // 0x166C30 (this=EAX, ret 4)
    bool Func_166D60(void *p);      // 0x166D60 (this=EAX, ret 4; returns 0x162440's AL, used by 0x1662A0)
    bool Func_166C90(CKeyCtx *ctx); // 0x166C90 (this=EAX, ctx=ESI)
    void Update(float dt);          // 0x165940 (this=EAX, ret 4)
    void UpdateReplay(float dt);    // 0x165F30 (this=EBX, ret 4)
    // 0x166DA0 (this=ESI, a=AL, snap=ECX, b stack, ret 4): frustum weight of the entries around the snapshot.
    float Func_166DA0(bool a, CFlowSnapshot *snap, bool b);
    void Func_1659A0(float dt);     // 0x1659A0 (this=ESI, ret 4; not decompiled)
    // 0x1655A0 (this=EDI, rig and owner on the stack, ret 8; and esp,-16): starts the camera rig in the next shot mode.
    void Func_1655A0(struct CCamRig *rig, struct CRigOwner *owner);
    void Func_165FA0(float dt);     // 0x165FA0 (this=EDI, ret 4; race_001.cpp, mvploop77)
    // 0x1662A0 (this=EAX, p on the stack, ret 4; and esp,-16; race_001.cpp, mvploop79): re-frame test.
    bool Func_1662A0(void *p);
    // 0x1666A0 (this=EAX, five stack args, ret 0x14; p98): picks a camera distance triple for the part's
    // state and forwards to Func_166790 (returns its 0/1/2 in EAX; 0x1662A0 reads it).
    int  Func_1666A0(CFlowSnapshot *snap, void *ctl, CFlowEntry *e, int a, bool b);
    // 0x166790 (this=EDI, e=EAX, seven stack args, ret 0x1C; race_001.cpp, mvploop78): builds 16 candidate
    // shots around the entry, scores them and applies the chosen one to `snap`; *out = its score.
    int Func_166790(CFlowEntry *e, CFlowSnapshot *snap, void *out, float f1, float f2, float f3, int keep, bool b);
};

// (g3: the old KeyLookupP alias of 0x175570 is gone; race_001.cpp calls KeyLookup, camera/cameratuning.h, with the
// real body linked into its harness by race_001.keylookup.cpp. ECX is not read by KeyLookup.)
bool Func_162440(const CVec4 &p, int v);   // 0x162440 (cdecl, camera/cameratuning.cpp)
void __stdcall FlowSegDist(float *outT, float *outDist, const CVec4 *a, const CVec4 *c, const CVec4 *b, const CVec4 *d);   // 0x164480 (race_001.cpp; velocity a at c, velocity b at d)

#define g_flowRecords IN_OBJECT(g_world, 0x128d10, CFlowRecord (*)[])  // 0x00737710, stride 0x1050; two records (one per local player), ending at 0x7397B0
#define g_flowCars IN_OBJECT(g_world, 0x123490, CFlowCar *(*)[])  // 0x00731E90
#define g_hudCarCount IN_OBJECT(g_world, 0x12359c, int *)  // 0x00731F9C

// A flow entry as the start-of-shot code sees it (0x1654F0): the entry is `this` (EDI).
struct CMatrix;
struct CFlowEntryShot : CFlowEntry
{
    void StartShot(CFlowPartState *part, CMatrix *out);   // unused since h3g: 0x1654F0 is FlowStartShot below
};
void __stdcall FlowStartShot(CFlowPartState *part, CMatrix *out, CFlowEntry *entry);   // 0x1654F0 (entry=EDI, part and out on the stack, ret 8)

#endif
