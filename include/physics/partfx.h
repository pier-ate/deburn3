// Per-part effects/pose helper of the car physics (physics_002, config/tu_split.csv tu 384,
// 0x127340-0x1319C0; placeholder names). The same object is seen as CPartEffects (gamemodes/carparts.h)
// and CPhysicsDebug (physics/physicsdebug.h): +0x10 the car's matrix (+0x30 = position), +0x14 the
// per-part pose/state block, +0x18 the part model. MERGE ITEM: fold these views into one class.
#ifndef PHYSICS_PARTFX_H
#define PHYSICS_PARTFX_H

#include "core/matrix.h"
#include "audio/trackaudio.h"

enum { PARTFX_NUM_PARTS = 7 };

struct SPartSlot
{
    CVec4 pos;                          // +0x00
    char  pad10[0x30];
};

// The car's part model (this->m_model).
struct __declspec(align(16)) SPartModel
{
    char          pad00[0x0C];
    signed char   count;                // +0x0C number of parts
    char          pad0D[0xA0 - 0x0D];
    SPartSlot     slot[PARTFX_NUM_PARTS];   // +0xA0 (stride 0x40)
    char          pad260[0x570 - 0x260];
    CMatrix       mats[21];             // +0x570 rest matrix per part
    char          padAB0[0xAC4 - 0xAB0];
    int           ids[PARTFX_NUM_PARTS];    // +0xAC4 one type id per part
};

// The per-part pose block (this->m_owner).
struct __declspec(align(16)) SPartPose
{
    CMatrix       mats[0x24];           // +0x000; parts 0..6 at 0x14.. (result) and 0x1C.. (input)
    char          pad900[0x101C - 0x900];
    unsigned char flags[PARTFX_NUM_PARTS];  // +0x101C
};

extern int g_partSlotTable[];           // 0x003EBFAC (part type -> slot index)

struct CPartFx
{
    char        pad00[0x10];
    CMatrix    *m_matrix;               // +0x10 (row[3] = position)
    SPartPose  *m_pose;                 // +0x14
    SPartModel *m_model;                // +0x18
    char        pad1C[0x50 - 0x1C];
    CVec4       m_50;                   // +0x50
    CVec4       m_60;                   // +0x60

    void  MarkPart(int id);                                     // 0x128830 (this=ESI, id=EDI)
    CVec4 PartPos(int part);                                    // 0x1289B0 (out=EAX, part=EDX, this on the stack, ret 4)
    void  Func_12AC00(int part, float a, float t);              // this=EAX, part=ECX, ret 8
    void  Func_12AC70(int part, float a, float t);              // this=EAX, part=ECX, ret 8
    void  Func_12ACC0(int part, float a, float t);              // this=EAX, part=ECX, ret 8
    void  Func_12AD10(int part, float a, float t);              // this=EAX, part=ECX, ret 8
    // 0x12A8B0 (this=ESI, ret 0x14): not yet decompiled.
    void  Func_12A8B0(int a, int b, int c, int d, float e);
};

// 0x14ECB0 (audio_015 range; not yet decompiled): ta=EAX, pos=EBX, t=XMM0, caller-pop.
void TrackAudioPlayAt(CTrackAudio *ta, const CVec4 *pos, float t);

// 0x128FE0 (this=EDI, part=ESI, caller-pop): pose[part + 0x14] = model->mats[part] * pose[part + 0x1C].
void PosePart(CPartFx *fx, int part);

#endif
