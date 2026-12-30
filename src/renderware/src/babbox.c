/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/src/babbox.c: the bounding box of a set of points.
 */
#include "renderware/rwcore.h"

// GLOBAL: 0x0036CA64
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/src/babbox.c#1 $";

/* there must be at least one point: the loop ends only at zero */
// FUNCTION: 0x001E1370
RwBBox *RwBBoxCalculate(RwBBox *boundBox, const RwV3d *verts, RwInt32 numVerts)
{
    boundBox->inf = *verts;
    boundBox->sup = *verts;
    verts++;
    for (numVerts--; numVerts; numVerts--) {
        if (boundBox->inf.x > verts->x) boundBox->inf.x = verts->x;
        if (boundBox->inf.y > verts->y) boundBox->inf.y = verts->y;
        if (boundBox->inf.z > verts->z) boundBox->inf.z = verts->z;
        if (boundBox->sup.x < verts->x) boundBox->sup.x = verts->x;
        if (boundBox->sup.y < verts->y) boundBox->sup.y = verts->y;
        if (boundBox->sup.z < verts->z) boundBox->sup.z = verts->z;
        verts++;
    }
    return boundBox;
}
