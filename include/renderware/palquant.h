/*
 * RenderWare Graphics 3.6 (RW36Active), driver/common/palquant.h: finding a palette for images (Wu's variance method on an octree with
 * sixteen branches: red, green, blue and alpha).
 */
#ifndef RENDERWARE_PALQUANT_H
#define RENDERWARE_PALQUANT_H

#include "rwcore.h"

/* a box of octree cells; col1 is outside */
typedef struct box {
    RwInt32 col0[4];                /* +0x00, red, green, blue, alpha */
    RwInt32 col1[4];                /* +0x10 */
} box;                              /* 0x20 */

typedef struct LeafNode {
    RwReal     weight;              /* +0x00 */
    RwRGBAReal ac;                  /* +0x04, sum of the colours */
    RwReal     variance;            /* +0x14 */
    RwUInt8    palIndex;            /* +0x18 */
} LeafNode;                         /* 0x1C */

typedef struct OctNode OctNode;

typedef struct BranchNode {
    OctNode *dir[16];
} BranchNode;                       /* 0x40 */

struct OctNode {
    LeafNode   Leaf;                /* +0x00 */
    BranchNode Branch;              /* +0x1C */
};                                  /* 0x5C */

typedef struct rwPalQuant {
    box         Mcube[256];         /* +0x0000 */
    RwReal      Mvv[256];           /* +0x2000, the variances */
    LeafNode    Mvolume[256];       /* +0x2400 */
    OctNode    *root;               /* +0x4000 */
    RwFreeList *fpCubeNodes;        /* +0x4004 */
} rwPalQuant;                       /* 0x4008 */

RwBool  RwPalQuantInit(rwPalQuant *pq);
void    RwPalQuantTerm(rwPalQuant *pq);
void    RwPalQuantAddImage(rwPalQuant *pq, RwImage *img, RwReal weight);
RwInt32 RwPalQuantResolvePalette(RwRGBA *palette, RwInt32 maxcols, rwPalQuant *pq);
void    RwPalQuantMatchImage(RwUInt8 *dstpixels, RwInt32 dststride, RwInt32 dstdepth, RwBool dstPacked, rwPalQuant *pq, RwImage *img);

#endif
