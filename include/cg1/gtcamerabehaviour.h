// What a CGtCamera (cg1/gtcamera.h) holds: its behaviours, and the type of its placement.
#ifndef CG1_GTCAMERABEHAVIOUR_H
#define CG1_GTCAMERABEHAVIOUR_H

#include "core/matrix.h"                // CQuatPos; g_vecX/Y/Z and g_vecOrigin: core/vec4.h
#include "cg1/gtcamera.h"

// The game's behaviours (CB3BehaviourCluster and the others) are declared from CCameraBase (camera/camerarig.h), which has these slots.
class CGtCameraBehaviour
{
public:
    virtual void Construct();
    virtual void Destruct();
    virtual bool Prepare(void *data);                       // slot 2
    virtual void Release(void *data);                       // slot 3
    virtual void Update(class CGtCamera *camera, float dt); // slot 4 (dt: the time step)
};

// An entry of a camera's list: a behaviour and the settings that its Prepare is given.
struct CGtCameraBehaviourDef
{
    CGtCameraBehaviour *m_behaviour;
    void        *m_data;
};

#endif
