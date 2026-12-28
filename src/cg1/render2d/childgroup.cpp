// CGtCamera (vtable 0x3A9AEC), a camera with its list of behaviours, which it starts, updates and stops together; used by the
// car viewer and by the front end's 3D view of a car.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomconsts.h"
#include "core/consts/unitscale.h"
#include "cg1/groupchild.h"

// FUNCTION: 0x001c8720
void CGtCamera::Construct()
{
    m_numBehaviours = 0;
    m_active = false;
    m_viewCamera = 0;
}

// FUNCTION: 0x001c8730
void CGtCamera::Destruct()
{
    m_active = false;
}

// FUNCTION: 0x001c8740
void CGtCamera::Update(float dt)
{
    for (int i = 0; i < m_numBehaviours; i++)
        m_behaviours[i].m_behaviour->Update(this, dt);
}

// FUNCTION: 0x001c8770
// CQuatPos::FromMatrix now calls GetQuatOf(q, m): the game sets the matrix (EAX) up before the quat pointer (ECX) (match_m35).
// Prepares every behaviour (stopping at the first failure); on success resets the placement to the
// identity.
bool CGtCamera::Prepare()
{
    bool ok = true;
    for (int i = 0; i < m_numBehaviours; i++)
        ok = ok && m_behaviours[i].m_behaviour->Prepare(m_behaviours[i].m_data);
    if (!ok) {
        m_active = false;
        return false;
    }

    CMatrix m;
    m.row[0].v = g_vecX.v;
    m.row[1].v = g_vecY.v;
    m.row[2].v = g_vecZ.v;
    m.row[3].v = g_vecOrigin.v;
    ((CQuatPos *)m_placement)->FromMatrix(m);
    m_active = true;
    return true;
}

// FUNCTION: 0x001c8810
void CGtCamera::Release()
{
    for (int i = 0; i < m_numBehaviours; i++)
        m_behaviours[i].m_behaviour->Release(m_behaviours[i].m_data);
    m_active = false;
}

// FUNCTION: 0x001c8850
void CGtCamera::SetBehaviours(CGtCameraBehaviourDef *behaviours, int count)
{
    m_behaviours = behaviours;
    m_numBehaviours = count;
}
