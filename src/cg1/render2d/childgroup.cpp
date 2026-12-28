// CChildGroup (vtable 0x3A9AEC): starts, updates and stops a list of objects together; used by the car viewer and by the
// front end's 3D view of a car.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomconsts.h"
#include "core/consts/unitscale.h"
#include "cg1/groupchild.h"

// FUNCTION: 0x001c8720
void CChildGroup::Init()
{
    m_numChildren = 0;
    m_active = false;
    m_40 = 0;
}

// FUNCTION: 0x001c8730
void CChildGroup::Deactivate()
{
    m_active = false;
}

// FUNCTION: 0x001c8740
void CChildGroup::Notify(float dt)
{
    for (int i = 0; i < m_numChildren; i++)
        m_children[i].m_child->Notify(this, dt);
}

// FUNCTION: 0x001c8770
// CQuatPos::FromMatrix now calls GetQuatOf(q, m): the game sets the matrix (EAX) up before the quat pointer (ECX) (match_m35).
// Starts every child (stopping at the first failure); on success resets the placement to the
// identity.
bool CChildGroup::Activate()
{
    bool ok = true;
    for (int i = 0; i < m_numChildren; i++)
        ok = ok && m_children[i].m_child->Start(m_children[i].m_data);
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
void CChildGroup::Stop()
{
    for (int i = 0; i < m_numChildren; i++)
        m_children[i].m_child->Stop(m_children[i].m_data);
    m_active = false;
}

// FUNCTION: 0x001c8850
void CChildGroup::SetChildren(SGroupChild *children, int count)
{
    m_children = children;
    m_numChildren = count;
}
