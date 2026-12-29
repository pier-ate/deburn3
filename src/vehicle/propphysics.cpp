// The props at the roadside that a car or another loose object has knocked loose (CCrashObj, virtual function table
// 0x3B1120): start, air drag, contacts with the world.
// Also LookAt, which makes a matrix from an up and a forward direction for the cars too.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/rdataconst.h"
#include "net/netsession.h"
#include "vehicle/vehiclesim.h"
#include "cg1/intersection.h"
#include "vehicle/collisionhull.h"
#include "vehicle/collidingbody.h"
#include "core/maths.h"
#include "gamemodes/offlinemodes.h"
#include "audio/soundmgr.h"
#include "render/carshadow.h"
#include "world/entitymgr.h"
#include <string.h>
#include <stddef.h>
#include "game/b3game.h"
#include "audio/sfxplayer.h"
#include "vehicle/snapshotbuffer.h"
#include "cg1/cgsid.h"
#include "core/conv.h"
#include "cg1/memstream.h"
#include "core/random.h"
#include "vehicle/entitycontacts.h"
#include "vehicle/entitytable.h"
#include "traffic/carbody.h"

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
const float krPropMinY        = -2.0f;
const float krPropMinSlope    = -1.0f;
const float krPropLifeTime    = 10.0f;                      // seconds
const float krPropMassPerArea = 200.0f;                     // kg for a square metre of ground
const float krPropThrowSpeed  = 5.0f;                       // m/s

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants374(float r) { return r * krPropMinY + r * krPropMinSlope; }
#include "hud/playercars.h"
#include "vehicle/playercar.h"
#include "game/eventrequest.h"
#include "race/placement.h"
#include "vehicle/carstate.h"
#include "fx/fxtypes.h"
#include "race/playerflow.h"
#include "game/input.h"
#include "audio/sound3d.h"
#include "vehicle/carcontrols.h"
#include "score/boostbar.h"
#include "gamemodes/gamemode.h"
#include "render/graphicsmgr.h"
#include "vehicle/carentity.h"
#include "app/appstate.h"

// r = a x b, as a macro: LookAt (0x11A720) is compiled with inline_depth(0), so that CVec4::Normalise (0x11640)
// stays a call there, and an inline function would become a call too.
#define CROSS(r, a, b) \
    { \
        __m128 a1 = _mm_shuffle_ps((a), (a), 0xC9); \
        __m128 b1 = _mm_shuffle_ps((b), (b), 0xD2); \
        __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9); \
        __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2); \
        (r) = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2)); \
    }

#include "vehicle/contactstore.h"       // g_contactStore 0x005A3AA0

// The box set-up of CCrashObj::Init. Must be a helper, or MakeBox changes.
static __forceinline void CrashMakeBox(CHull *h, const CVec4 *v)
{
    h->MakeBox(*(const CHullVec *)&v[1], *(const CHullVec *)&v[0]);
}
#include "traffic/carview.h"
#include "physics/partfx.h"
#include "render/viewrender.h"          // InvertRigid 0x40AE0
#include "core/vec4init.h"
#include "gamemodes/carparts.h"
#include "vehicle/crashdirector.h"
#include "audio/trackaudio.h"

// FUNCTION: 0x00119f40
// Sets up a free prop object of the entity bank: a cleared rigid body of DRIVERKIND_PROP, no place in the prop table, no life
// time, an empty contact list of its own, and the box hull pointed at the arrays inside the object.
void ConstructProp(CCrashObj *s)
{
    s->m_driverKind = DRIVERKIND_NONE;
    s->m_matrix = 0;
    s->m_contacts = (CContactList *)&g_contactStore;
    g_contactStore.m_count = 0;
    g_contactStore.m_triList = g_contactStoreTris;
    g_contactStore.m_idList = g_contactStoreIds;
    PrepareCollidingBody(s);
    s->m_prop = 0;
    s->m_driverKind = DRIVERKIND_PROP;
    s->m_endTime = -1.0f;
    CPropContacts *a = &s->m_contactBuffer;
    memset(a, 0, sizeof(CPropContacts));
    memset(&s->m_anchor, 0, sizeof(s->m_anchor));
    CBoxHull *b = &s->m_hullStorage;
    memset(b, 0, sizeof(CBoxHull));
    b->m_planes = b->m_planeStore;
    b->m_tris = b->m_triStore;
    b->m_verts = b->m_vertStore;
    b->m_edges = b->m_edgeStore;
    b->m_weights = b->m_weightStore;
    a->m_count = 0;
    a->m_triList = a->m_tris[0];
    a->m_idList = a->m_ids;
    s->m_contactBuffer.m_count = -1;
    s->m_contacts = (CContactList *)a;
}

// FUNCTION: 0x0011a020 ?Init@CCrashObj@@QAE_NPBUCMatrix@@PBMPAI@Z
// Turns a prop into a loose object: model = its matrix (moved in place from now on), vec = the two corners of its box,
// prop = its entry in the prop table (g_loosePropTable). Works out its mass from the ground area, sets its end time 10 seconds on
// (it does not go by itself then: DynamisePropBody takes the object that ends first when none is free), and throws it off in
// a random direction, never down, at less than 9 m/s. Each random component must be scaled and shifted
// in two statements.
bool CCrashObj::Init(const CMatrix *model, const float *vec, unsigned *prop)
{
    CCrashObj *object = this;
    PrepareCollidingBody(this);
    CMatrix before;
    before.row[0] = model->row[0];
    before.row[1] = model->row[1];
    before.row[2] = model->row[2];
    before.row[3] = model->row[3];
    object->m_prop = prop;
    object->m_matrix = (CMatrix *)model;
    SetCarMatrix(this, model);
    ((CMatrix *)model)->row[0].w = before.row[0].w;
    ((CMatrix *)model)->row[1].w = before.row[1].w;
    ((CMatrix *)model)->row[2].w = before.row[2].w;
    ((CMatrix *)model)->row[3].w = before.row[3].w;
    CBoxHull *hull = &object->m_hullStorage;
    object->m_hull = (CHull *)hull;
    const CVec4 *corners = (const CVec4 *)vec;
    object->m_boxMax = corners[0];
    object->m_boxMin = corners[1];
    object->m_boundRadius = corners[0].Length();
    hull->m_planes = hull->m_planeStore;
    hull->m_tris = hull->m_triStore;
    hull->m_verts = hull->m_vertStore;
    hull->m_edges = hull->m_edgeStore;
    hull->m_weights = hull->m_weightStore;
    object->m_hullKind = HULLKIND_BOX;
    CrashMakeBox((CHull *)hull, corners);
    object->m_mass = MaxF((object->m_boxMax.x - object->m_boxMin.x) * (object->m_boxMax.z - object->m_boxMin.z) * krPropMassPerArea, 100.0f);
    ((CVehicle *)this)->SetRealisticMomentsOfInertia();
    object->m_endTime = g_worldTime + krPropLifeTime;
    CPropContacts *buffer = &object->m_contactBuffer;
    buffer->m_count = -1;
    object->m_contacts = (CContactList *)buffer;
    CPropContacts *contacts = (CPropContacts *)object->m_contacts;
    contacts->m_count = 0;
    contacts->m_triList = contacts->m_tris[0];
    contacts->m_idList = contacts->m_ids;
    CRandom &rng = g_crashActionDirector.m_rng;
    CVec4 vel;
    vel.x = (float)(unsigned)rng.Int() * g_breakerRandScale;
    vel.x -= 0.5f;
    vel.y = (float)(unsigned)rng.Int() * g_breakerRandScale;
    vel.y *= 0.5f;
    vel.z = (float)(unsigned)rng.Int() * g_breakerRandScale;
    vel.z -= 0.5f;
    float speed = ((float)(unsigned)rng.Int() * g_breakerRandScale + 1.0f) * krPropThrowSpeed;
    vel *= speed;
    ((CVehicle *)this)->SetVelocity(vel);
    float top = object->m_boxMax.y;
    object->m_comHeight = top - (top - object->m_boxMin.y) * 0.5f;
    return true;
}

// FUNCTION: 0x0011a330
// One step of a loose prop (dtBits = the frame time, as its bits): air drag on its speed and spin, both growing with the
// square, then the rigid-body step. The w parts of the matrix rows are kept.
void CVehicle::UpdateProp(int dtBits)
{
    if (m_streamSection == -1)
        return;
    CMatrix *m = m_matrix;
    CMatrix saved;
    saved = *m;
    float drag = m_speed * m_speed * -1.0f;
    m_force += m_direction * drag;
    float spin = m_angVelocity.Length() * -2.0f;
    m_torque += m_angVelocity * spin;
    ((CVehicleBaseView *)this)->CVehicleBaseView::Integrate(*(float *)&dtBits);     // the base's slot 0
    m->row[0].w = saved.row[0].w;
    m->row[1].w = saved.row[1].w;
    m->row[2].w = saved.row[2].w;
    m->row[3].w = saved.row[3].w;
}

// FUNCTION: 0x0011a470
// Slot 1 of a loose prop: frees the object.
void CVehicle::FreeProp()
{
    ((CCrashObj *)this)->m_prop = 0;
    ((CCrashObj *)this)->m_endTime = -1.0f;
}

// FUNCTION: 0x0011a490 ?CollidePropWithWorld@CVehicle@@
// Contacts of a loose prop with the world, slot 4. The triangles near it are gathered with half a metre to spare and are to
// serve as long as the prop stays inside that sphere (m_anchor); they are gathered into the list that all bodies share
// (g_contactStore), and the prop's own list gets a copy if there are no more than 12. Then the contacts are handled
// (CollideWithWorld). When the prop comes back onto the loaded track, its forces are cleared first.
// A mistake of the original: m_contacts is left on the shared list and never set back to the prop's own. So in the steps that
// gather nothing the prop is tested against the triangles that the last other body has left there. After the second gathering
// (which copies the shared list onto itself, m_contactBuffer.m_count stays -1) it gathers in every step.
void CVehicle::CollidePropWithWorld()
{
    int section = m_streamSection;
    CContactList *saved = m_contacts;
    CCrashObj *prop = (CCrashObj *)this;
    int &head = prop->m_contactBuffer.m_count;
    CVec4 &anchor = prop->m_anchor;
    float &radius = m_boundRadius;
    if (head != -1) {
        CVec4 pos = m_matrix->row[3];
        float dist = Vec4Sub(anchor, pos).Length();
        if (radius + dist > anchor.w)
            prop->m_contactBuffer.m_count = -1;
    }
    if (prop->m_contactBuffer.m_count == -1) {
        CVec4 pos = m_matrix->row[3];
        anchor.x = pos.x;
        anchor.y = pos.y;
        anchor.z = pos.z;
        float wider = radius + g_propAnchorPad;
        float old = m_boundRadius;
        radius = anchor.w = wider;          // CollectSurfaces reads m_boundRadius
        m_contacts = (CContactList *)&g_contactStore;
        g_contactStore.m_count = 0;
        g_contactStore.m_triList = g_contactStoreTris;
        g_contactStore.m_idList = g_contactStoreIds;
        ((CB3CollidingBody *)this)->CollectSurfaces();
        int n = m_contacts->count;
        if (n <= 12) {
            saved->count = n;
            memcpy(saved->tris, m_contacts->tris, n * 64);
            memcpy(saved->ids, m_contacts->ids, saved->count * 2);
        }
        radius = old;
    } else {
        const CMatrix *m = m_matrix;    // must be the matrix, not its last row
        m_streamSection = WorldSectionAt(&g_worldStreams[m_streamIndex], &m->row[3]);
        if (g_session == &g_splitScreenStage && m_streamSection == -1) {
            m_streamIndex = 1 - m_streamIndex;
            m_streamSection = WorldSectionAt(&g_worldStreams[m_streamIndex], &m->row[3]);
        }
    }
    if (section == -1) {
        if (m_streamSection == -1)
            return;
        m_force = CVec4(_mm_setzero_ps());
        m_torque = CVec4(_mm_setzero_ps());
        m_impulse = CVec4(_mm_setzero_ps());
        m_angImpulse = CVec4(_mm_setzero_ps());
        m_pushOut = CVec4(_mm_setzero_ps());
    }
    if (m_streamSection != -1)
        ((CVehicleBaseView *)this)->CVehicleBaseView::CollideWithWorld();     // the base's slot 4
}

#pragma inline_depth(0)
// FUNCTION: 0x0011a720
// A rotation matrix from two axes: `up` stays as it is (row 1), `fwd` is turned until it is at a right angle to it (row 2).
CMatrix LookAt(const CVec4 &up, const CVec4 &fwd)
{
    CMatrix m;
    m.row[1].v = up.v;
    m.row[2].v = fwd.v;
    CROSS(m.row[0].v, m.row[1].v, m.row[2].v);
    m.row[0].Normalise();
    CROSS(m.row[2].v, m.row[0].v, m.row[1].v);
    return m;
}
#pragma inline_depth()
