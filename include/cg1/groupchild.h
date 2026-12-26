// What a CChildGroup (cg1/childgroup.h) holds: its children, and the type of its placement.
#ifndef CG1_GROUPCHILD_H
#define CG1_GROUPCHILD_H

#include "core/matrix.h"                // CQuatPos; g_vecX/Y/Z and g_vecOrigin: core/vec4.h
#include "cg1/childgroup.h"

class IGroupChild
{
public:
    virtual void Slot0();
    virtual void Slot1();
    virtual bool Start(void *data);                 // slot 2
    virtual void Stop(void *data);                  // slot 3
    virtual void Notify(class CChildGroup *group, float dt);  // slot 4 (p5x: float, as the car view passes the time step)
};

struct SGroupChild
{
    IGroupChild *m_child;
    void        *m_data;
};

#endif
