// PC port: RenderWare src/plcore/bavector.c -- vector module: the point / vector transform functions the engine
// calls through its globals, and RwV3dLength.
#include "../rwport.h"

#include <math.h>

typedef RwV3d *(*RwVectorMultFn)(RwV3d *out, const RwV3d *in, const RwMatrix *m);
typedef RwV3d *(*RwVectorsMultFn)(RwV3d *out, const RwV3d *in, RwInt32 n, const RwMatrix *m);

struct RwVectorGlobals {           // 0x18
    void *reserved[2];
    RwVectorMultFn multPoint;      // +0x08
    RwVectorsMultFn multPoints;    // +0x0C
    RwVectorMultFn multVector;     // +0x10
    RwVectorsMultFn multVectors;   // +0x14
};
extern RwModuleInfo vectorModule;  // RW 0x0041AAD0

static inline void MulPoint(RwV3d *o, const RwV3d *i, const RwMatrix *m)
{
    RwReal x = i->x, y = i->y, z = i->z;
    o->x = m->at.x * z + m->up.x * y + m->right.x * x + m->pos.x;
    o->y = m->pos.y + m->at.y * z + m->up.y * y + m->right.y * x;
    o->z = m->pos.z + m->at.z * z + m->up.z * y + m->right.z * x;
}
static inline void MulVector(RwV3d *o, const RwV3d *i, const RwMatrix *m)
{
    RwReal x = i->x, y = i->y, z = i->z;
    o->x = m->at.x * z + m->up.x * y + m->right.x * x;
    o->y = m->at.y * z + m->up.y * y + m->right.y * x;
    o->z = m->at.z * z + m->up.z * y + m->right.z * x;
}

// RW 0x001DB620 (transform one point)
static RwV3d *V3dTransformPoint(RwV3d *out, const RwV3d *in, const RwMatrix *m)
{
    MulPoint(out, in, m);
    return out;
}
// RW 0x001DB2C0 (transform points)
static RwV3d *V3dTransformPoints(RwV3d *out, const RwV3d *in, RwInt32 n, const RwMatrix *m)
{
    for (RwInt32 i = 0; i < n; i++)
        MulPoint(&out[i], &in[i], m);
    return out;
}
// RW 0x001DB9D0 (transform one vector: no translation)
static RwV3d *V3dTransformVector(RwV3d *out, const RwV3d *in, const RwMatrix *m)
{
    MulVector(out, in, m);
    return out;
}
// RW 0x001DB6D0 (transform vectors)
static RwV3d *V3dTransformVectors(RwV3d *out, const RwV3d *in, RwInt32 n, const RwMatrix *m)
{
    for (RwInt32 i = 0; i < n; i++)
        MulVector(&out[i], &in[i], m);
    return out;
}

// RW 0x001DBC80 _rwVectorOpen
void *_rwVectorOpen(void *instance, RwInt32 offset, RwInt32)
{
    RwVectorGlobals *g = (RwVectorGlobals *)((RwUInt8 *)instance + offset);
    g->multPoint = V3dTransformPoint;
    g->multPoints = V3dTransformPoints;
    g->multVector = V3dTransformVector;
    g->multVectors = V3dTransformVectors;
    vectorModule.globalsOffset = offset;
    vectorModule.numInstances++;
    return instance;
}

// RW 0x001DBC70 _rwVectorClose
void *_rwVectorClose(void *instance, RwInt32, RwInt32)
{
    vectorModule.numInstances--;
    return instance;
}

// RW 0x001DBB70 RwV3dLength
extern "C" RwReal RwV3dLength(const RwV3d *in) { return sqrtf(in->x * in->x + in->y * in->y + in->z * in->z); }
