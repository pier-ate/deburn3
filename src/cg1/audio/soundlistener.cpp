// The listener of 3D sound (CListenerRef): position, velocity and direction. The game's side of it, which follows the car or the
// camera and calls these functions, is audio/listener.cpp. Each marks what is new in m_dirty (EListenerDirty) for RenderWare Audio.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"

const float krHalfPower = 0.708f;                                       // the volume of -3 dB (1 / sqrt(2)): no reader found
const float krSilence   = 0.0f;
const float krSideLevel = 0.125f;

#include "core/consts/randomfloat.h"
#include "cg1/audioengine.h"
#include "core/rdataconst.h"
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
#include "audio/engineemitter.h"
#include "camera/enginedsp.h"
#include "core/random.h"
#include "cg1/spheretree.h"     // CPool

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krFullLevel = 1.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants581(float r) { return r * krHalfPower + r * krSilence + r * krSideLevel + r * krFullLevel; }

// The third axis from the other two: up x at.
static __forceinline void UpdateLeft(CListenerRef *r)
{
    r->m_data->m_left.x = r->m_data->m_at.z * r->m_data->m_up.y - r->m_data->m_at.y * r->m_data->m_up.z;
    r->m_data->m_left.y = r->m_data->m_at.x * r->m_data->m_up.z - r->m_data->m_at.z * r->m_data->m_up.x;
    r->m_data->m_left.z = r->m_data->m_at.y * r->m_data->m_up.x - r->m_data->m_at.x * r->m_data->m_up.y;
}

// FUNCTION: 0x001c9f10 ?Update@CListenerRef@@QAEXPBUCVec3f@@M@Z
// Moves the listener. Its velocity (for the Doppler effect) follows from the way since the last call and the time in between; one that
// differs from the last by more than 100 m/s, as after a cut of the camera, is not taken over.
void CListenerRef::Update(const CVec3f *pos, float time)
{
    float *lastTime = &m_lastTime;
    CVec3f p = {pos->x, pos->y, pos->z};
    CVec3f prev = m_data->m_pos;
    float dt = time - *lastTime;
    float adt = Abs(dt);
    if (!(adt <= kNearZero)) {
        float inv = 1.0f / dt;
        CVec3f v = {(p.x - prev.x) * inv, (p.y - prev.y) * inv, (p.z - prev.z) * inv};
        CVec3f old = m_data->m_velocity;
        CVec3f d = {v.x - old.x, v.y - old.y, v.z - old.z};
        if (RwV3dLength((const RwV3d *)&d) > 100.0f)
            v = old;
        m_data->m_velocity = v;
        m_data->m_dirty |= LISTENER_NEW_VELOCITY;
    }
    m_data->m_pos = p;
    m_data->m_dirty |= LISTENER_MOVED;
    *lastTime = time;
}

// FUNCTION: 0x001ca080
// Sets the way it looks.
void CListenerRef::SetAt(const CVec3f *at)
{
    CListenerData *f = m_data;
    CVec3f v = {at->x, at->y, at->z};
    f->m_at = v;
    UpdateLeft(this);
    m_data->m_dirty |= LISTENER_NEW_AT;
}

// FUNCTION: 0x001ca130
void CListenerRef::SetUpVector(const CVec3f *up)
{
    CListenerData *f = m_data;
    CVec3f v = {up->x, up->y, up->z};
    f->m_up = v;
    UpdateLeft(this);
    m_data->m_dirty |= LISTENER_NEW_UP;
}
