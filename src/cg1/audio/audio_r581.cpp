// audio_r581: the game's source file of row 581 of config/xcu/header_profiles.csv. Part of audioengine.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"

const float krHalfPower = 0.708f;                                       // the volume of -3 dB (1 / sqrt(2)): no reader found
const float krSilence   = 0.0f;
const float krSideLevel = 0.125f;

#include "core/consts/randomfloat.h"
#include "core/consts/oldnames.h"
#include "cg1/audioengine.h"
#include "core/rdataconst.h"            // g_k3A69B4
#include "core/conv.h"
#include "audio/musicplayerdata.h"
#include "audio/sfxplayer.h"
#include "audio/trackaudio.h"
#include "audio/soundmgr.h"
#include <stdio.h>
#include <string.h>
#include <float.h>
#include <new>
#include <xtl.h>
#include "app/feloadtask.h"
#include "cg1/audiostream.h"
#include "cg1/cgsid.h"
#include "cg1/memstream.h"
#include "core/vec4.h"
#include "core/maths.h"
#include "rw/rwcore.h"
#include "cg1/spheretree.h"
#include "camera/emitterspec.h"
#include "camera/enginedsp.h"
#include "core/random.h"
#include "cg1/spheretree.h"     // CPool

// The file's own constants, in the game's order (row 581 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krFullLevel = 1.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants581(float r) { return r * krHalfPower + r * krSilence + r * krSideLevel + r * krFullLevel; }

// The orientation block behind CListenerRef::m_data (placeholder).
struct SListenerFrame
{
    char     pad00[0x48];
    CVec3f   m_front;                   // +0x48
    CVec3f   m_up;                      // +0x54
    CVec3f   m_right;                   // +0x60 up x front
    unsigned m_dirty;                   // +0x6C bit 2 = up changed, bit 3 = front changed
};

#define LISTENER_FRAME(r) ((SListenerFrame *)(r)->m_data)
static __forceinline void UpdateRight(CListenerRef *r)
{
    LISTENER_FRAME(r)->m_right.x = LISTENER_FRAME(r)->m_up.z * LISTENER_FRAME(r)->m_front.y - LISTENER_FRAME(r)->m_up.y * LISTENER_FRAME(r)->m_front.z;
    LISTENER_FRAME(r)->m_right.y = LISTENER_FRAME(r)->m_up.x * LISTENER_FRAME(r)->m_front.z - LISTENER_FRAME(r)->m_up.z * LISTENER_FRAME(r)->m_front.x;
    LISTENER_FRAME(r)->m_right.z = LISTENER_FRAME(r)->m_up.y * LISTENER_FRAME(r)->m_front.x - LISTENER_FRAME(r)->m_up.x * LISTENER_FRAME(r)->m_front.y;
}

// Position / velocity / change flags of the listener data behind CListenerRef::m_data (placeholder).
struct SListenerKin
{
    char     pad00[0x30];
    CVec3f   m_pos;                     // +0x30
    CVec3f   m_vel;                     // +0x3C
    char     pad48[0x6C - 0x48];
    unsigned m_dirty;                   // +0x6C bit 0 = position, bit 1 = velocity
};

// FUNCTION: 0x001c9f10 ?Update@CListenerRef@@QAEXPBUCVec3f@@M@Z
// Derives the velocity from the position change; a jump of more than 100 units/s in velocity is ignored.
void CListenerRef::Update(const CVec3f *pos, float time)
{
    float *lastTime = (float *)((char *)this + 4);
    CVec3f p = {pos->x, pos->y, pos->z};
    CVec3f prev = ((SListenerKin *)m_data)->m_pos;
    float dt = time - *lastTime;
    float adt = Abs(dt);
    if (!(adt <= g_k384208)) {
        float inv = 1.0f / dt;
        CVec3f v = {(p.x - prev.x) * inv, (p.y - prev.y) * inv, (p.z - prev.z) * inv};
        CVec3f old = ((SListenerKin *)m_data)->m_vel;
        CVec3f d = {v.x - old.x, v.y - old.y, v.z - old.z};
        if (RwV3dLength((const RwV3d *)&d) > 100.0f)
            v = old;
        ((SListenerKin *)m_data)->m_vel = v;
        ((SListenerKin *)m_data)->m_dirty |= 2;
    }
    ((SListenerKin *)m_data)->m_pos = p;
    ((SListenerKin *)m_data)->m_dirty |= 1;
    *lastTime = time;
}

// FUNCTION: 0x001ca080
void CListenerRef::SetUp(const CVec3f *up)
{
    SListenerFrame *f = (SListenerFrame *)m_data;
    CVec3f v = {up->x, up->y, up->z};
    f->m_up = v;
    UpdateRight(this);
    ((SListenerFrame *)m_data)->m_dirty |= 4;
}

// FUNCTION: 0x001ca130
void CListenerRef::SetFront(const CVec3f *front)
{
    SListenerFrame *f = (SListenerFrame *)m_data;
    CVec3f v = {front->x, front->y, front->z};
    f->m_front = v;
    UpdateRight(this);
    ((SListenerFrame *)m_data)->m_dirty |= 8;
}
