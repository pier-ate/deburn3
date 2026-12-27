/*
 * RenderWare Graphics 3.6 (RW36Active), rwsdk/driver/common/palquant.c: a palette for one or more images. The colours are counted in a
 * tree of 16 branches per level (a bit each of red, green, blue and alpha); the box around all of them is then cut again and again where
 * that lowers the variance most, until there is a box for each palette entry (Wu's method).
 */
#include "renderware/palquant.h"
#include "renderware/rwmodule.h"

// GLOBAL: 0x0036D248
static const char rcsid[] = "@@(#)$Id: //RenderWare/RW36Active/rwsdk/driver/common/palquant.c#1 $";

/* the path to a leaf, four bits for each level */
typedef RwUInt32 OctantMap;

/* the bits of a component, spread to every fourth bit and in reverse order */
// GLOBAL: 0x0041AE08
static OctantMap splice[256] = {0};

/* levels of the tree: the bits of each component that count */
// GLOBAL: 0x003C0CFC
static RwUInt32 QuantDepth = 6;

#define rwPALQUANTHINT (rwMEMHINTDUR_EVENT | 0x0411)

/* red and blue count for less than green and alpha */
#define ToMatchSpace(color)                     \
    do {                                        \
        (color)->red *= 0.5093697f;             \
        (color)->blue *= 0.19420783f;           \
    } while (0)

#define FromMatchSpace(color)                   \
    do {                                        \
        (color)->red /= 0.5093697f;             \
        (color)->blue /= 0.19420783f;           \
    } while (0)

#define RwRGBARealFromRwRGBAMacro(o, i)                     \
    do {                                                    \
        (o)->red = (RwReal)(i)->red * (1.0f / 255.0f);      \
        (o)->green = (RwReal)(i)->green * (1.0f / 255.0f);  \
        (o)->blue = (RwReal)(i)->blue * (1.0f / 255.0f);    \
        (o)->alpha = (RwReal)(i)->alpha * (1.0f / 255.0f);  \
    } while (0)

#define RwRGBARealScaleMacro(o, a, scale)       \
    do {                                        \
        (o)->red = (a)->red * (scale);          \
        (o)->green = (a)->green * (scale);      \
        (o)->blue = (a)->blue * (scale);        \
        (o)->alpha = (a)->alpha * (scale);      \
    } while (0)

#define RwRGBARealAddMacro(o, a, b)             \
    do {                                        \
        (o)->red = (a)->red + (b)->red;         \
        (o)->green = (a)->green + (b)->green;   \
        (o)->blue = (a)->blue + (b)->blue;      \
        (o)->alpha = (a)->alpha + (b)->alpha;   \
    } while (0)

#define RwRGBARealSubMacro(o, a, b)             \
    do {                                        \
        (o)->red = (a)->red - (b)->red;         \
        (o)->green = (a)->green - (b)->green;   \
        (o)->blue = (a)->blue - (b)->blue;      \
        (o)->alpha = (a)->alpha - (b)->alpha;   \
    } while (0)

#define RwRGBARealLengthSq(a) \
    ((a)->red * (a)->red + (a)->green * (a)->green + (a)->blue * (a)->blue + (a)->alpha * (a)->alpha)

static __inline LeafNode *InitLeaf(LeafNode *leaf)
{
    leaf->palIndex = 0;
    leaf->weight = 0.0f;
    leaf->ac.red = 0.0f;
    leaf->ac.green = 0.0f;
    leaf->ac.blue = 0.0f;
    leaf->ac.alpha = 0.0f;
    leaf->variance = 0.0f;
    return leaf;
}

/* only the bits below the tree's: the leaf's place holds the others, LeafCalcStats adds them */
static __inline void LeafAddPixel(LeafNode *leaf, const RwRGBA *color, RwReal weight)
{
    RwRGBAReal realColor;
    RwRGBA     offset;
    RwUInt8    mask = (RwUInt8)((1 << (8 - QuantDepth)) - 1);

    offset.red = color->red & mask;
    offset.green = color->green & mask;
    offset.blue = color->blue & mask;
    offset.alpha = color->alpha & mask;
    RwRGBARealFromRwRGBAMacro(&realColor, &offset);
    ToMatchSpace(&realColor);

    leaf->weight = weight + leaf->weight;
    leaf->variance += weight * RwRGBARealLengthSq(&realColor);
    RwRGBARealScaleMacro(&realColor, &realColor, weight);
    RwRGBARealAddMacro(&leaf->ac, &realColor, &leaf->ac);
}

/* all pixels are in: from the sum of squares to the variance, and the leaf's place added to the sum of the colours */
// FUNCTION: 0x001E8CB0
static void LeafCalcStats(LeafNode *leaf, const RwRGBA *origin)
{
    RwRGBAReal realColor;

    leaf->variance -= RwRGBARealLengthSq(&leaf->ac) / leaf->weight;
    if (leaf->variance < 0.0f) {
        leaf->variance = 0.0f;
    }

    RwRGBARealFromRwRGBAMacro(&realColor, origin);
    ToMatchSpace(&realColor);
    RwRGBARealScaleMacro(&realColor, &realColor, leaf->weight);
    RwRGBARealAddMacro(&leaf->ac, &leaf->ac, &realColor);
}

/* the two sets of pixels as one; combined may be first */
// FUNCTION: 0x001E8DB0
static void StatsAdd(LeafNode *combined, const LeafNode *first, const LeafNode *second)
{
    combined->variance = first->variance + second->variance;
    if ((first->weight > 0.0f) && (second->weight > 0.0f)) {
        RwRGBAReal mean1, mean2;
        RwReal     recip1 = 1.0f / first->weight;
        RwReal     recip2 = 1.0f / second->weight;

        RwRGBARealScaleMacro(&mean1, &first->ac, recip1);
        RwRGBARealScaleMacro(&mean2, &second->ac, recip2);
        RwRGBARealSubMacro(&mean1, &mean1, &mean2);
        combined->variance += RwRGBARealLengthSq(&mean1) / (recip1 + recip2);
    }
    RwRGBARealAddMacro(&combined->ac, &first->ac, &second->ac);
    combined->weight = first->weight + second->weight;
}

/* the pixels of whole that are not in part */
static __inline void StatsSub(LeafNode *rest, const LeafNode *whole, const LeafNode *part)
{
    rest->weight = whole->weight - part->weight;
    RwRGBARealSubMacro(&rest->ac, &whole->ac, &part->ac);
    rest->variance = whole->variance - part->variance;
    if ((rest->weight > 0.0f) && (part->weight > 0.0f)) {
        RwRGBAReal mean1, mean2;
        RwReal     recip1 = 1.0f / part->weight;
        RwReal     recip2 = 1.0f / rest->weight;

        RwRGBARealScaleMacro(&mean1, &part->ac, recip1);
        RwRGBARealScaleMacro(&mean2, &rest->ac, recip2);
        RwRGBARealSubMacro(&mean1, &mean1, &mean2);
        rest->variance -= RwRGBARealLengthSq(&mean1) / (recip1 + recip2);
    }
}

// FUNCTION: 0x001E8EF0
static void RepresentativeColor(RwRGBA *color, const LeafNode *node)
{
    RwRGBAReal realColor;
    RwInt32    rgba[4];

    RwRGBARealScaleMacro(&realColor, &node->ac, 1.0f / node->weight);
    FromMatchSpace(&realColor);
    rgba[0] = (RwInt32)(realColor.red * 255.99f);
    rgba[1] = (RwInt32)(realColor.green * 255.99f);
    rgba[2] = (RwInt32)(realColor.blue * 255.99f);
    rgba[3] = (RwInt32)(realColor.alpha * 255.99f);
    color->red = 255;
    if (rgba[0] < 255) {
        color->red = (RwUInt8)rgba[0];
    }
    color->green = 255;
    if (rgba[1] < 255) {
        color->green = (RwUInt8)rgba[1];
    }
    color->blue = 255;
    if (rgba[2] < 255) {
        color->blue = (RwUInt8)rgba[2];
    }
    color->alpha = 255;
    if (rgba[3] < 255) {
        color->alpha = (RwUInt8)rgba[3];
    }
}

static __inline BranchNode *InitBranch(BranchNode *branch)
{
    RwInt32 i;

    for (i = 0; i < 16; i++) {
        branch->dir[i] = NULL;
    }
    return branch;
}

// FUNCTION: 0x001E8FB0
static OctantMap GetOctAdr(const RwRGBA *color)
{
    RwInt32 shift = 8 - QuantDepth;

    return (splice[color->red >> shift] << 3) | (splice[color->green >> shift] << 2) | (splice[color->blue >> shift] << 1) |
           splice[color->alpha >> shift];
}

// FUNCTION: 0x001E9010
static OctNode *AllocateToLeaf(rwPalQuant *pq, OctNode *root, OctantMap octants, RwInt32 depth)
{
    if (depth == 0) {
        return root;
    }

    if (!root->Branch.dir[octants & 15]) {
        OctNode *node = (OctNode *)RwFreeListAlloc(pq->fpCubeNodes, rwPALQUANTHINT);

        root->Branch.dir[octants & 15] = node;
        InitBranch(&node->Branch);
        if (depth == 1) {
            InitLeaf(&node->Leaf);
        }
    }

    return AllocateToLeaf(pq, root->Branch.dir[octants & 15], octants >> 4, depth - 1);
}

// FUNCTION: 0x001E90C0
// NONMATCHING: 33 rows, 1005 bytes for 1017: the sums at the end of LeafAddPixel: the game reads weight first, then leaf->weight, and loads
// ac.blue and ac.alpha before it adds. Tried: both orders of the sums, and += (all 33 rows) (rw2a)
void RwPalQuantAddImage(rwPalQuant *pq, RwImage *img, RwReal weight)
{
    RwInt32  stride = img->stride;
    RwUInt8 *pixels = img->cpPixels;
    RwRGBA  *palette = img->palette;
    RwInt32  height = img->height;
    RwInt32  width;

    switch (img->depth) {
        case 4:
        case 8:
            while (height--) {
                RwUInt8 *linePixels = pixels;

                width = img->width;
                while (width--) {
                    RwRGBA   *color = &palette[*linePixels];
                    OctantMap octants = GetOctAdr(color);
                    OctNode  *leaf = AllocateToLeaf(pq, pq->root, octants, QuantDepth);

                    LeafAddPixel(&leaf->Leaf, color, weight);
                    linePixels++;
                }
                pixels += stride;
            }
            break;

        case 32:
            while (height--) {
                RwRGBA *color = (RwRGBA *)pixels;

                width = img->width;
                while (width--) {
                    OctantMap octants = GetOctAdr(color);
                    OctNode  *leaf = AllocateToLeaf(pq, pq->root, octants, QuantDepth);

                    LeafAddPixel(&leaf->Leaf, color, weight);
                    color++;
                }
                pixels += stride;
            }
            break;
    }
}

/* the corner of branch i of a node at origin, depth being the level of the branch */
#define SubOrigin(sub, origin, i, depth)                                \
    do {                                                                \
        (sub)[0] = (origin)[0] + ((((i) >> 3) & 1) << (depth));         \
        (sub)[1] = (origin)[1] + ((((i) >> 2) & 1) << (depth));         \
        (sub)[2] = (origin)[2] + ((((i) >> 1) & 1) << (depth));         \
        (sub)[3] = (origin)[3] + (((i) & 1) << (depth));                \
    } while (0)

/* all leaves inside the region get the palette entry */
// FUNCTION: 0x001E94C0
static void assignindex(OctNode *root, RwInt32 *origin, RwInt32 depth, box *region, RwInt32 palIndex)
{
    box     cube;
    RwInt32 dR, dG, dB, dA;
    RwInt32 i;

    if (!root) {
        return;
    }

    cube.col0[0] = origin[0];
    cube.col0[1] = origin[1];
    cube.col0[2] = origin[2];
    cube.col0[3] = origin[3];
    cube.col1[0] = origin[0] + (1 << depth);
    cube.col1[1] = origin[1] + (1 << depth);
    cube.col1[2] = origin[2] + (1 << depth);
    cube.col1[3] = origin[3] + (1 << depth);

    /* apart? */
    dR = cube.col1[0] - region->col0[0];
    dG = cube.col1[1] - region->col0[1];
    dB = cube.col1[2] - region->col0[2];
    dA = cube.col1[3] - region->col0[3];
    if ((dR <= 0) || (dG <= 0) || (dB <= 0) || (dA <= 0)) {
        return;
    }
    dR = cube.col0[0] - region->col1[0];
    dG = cube.col0[1] - region->col1[1];
    dB = cube.col0[2] - region->col1[2];
    dA = cube.col0[3] - region->col1[3];
    if ((dR >= 0) || (dG >= 0) || (dB >= 0) || (dA >= 0)) {
        return;
    }

    if (depth == 0) {
        root->Leaf.palIndex = (RwUInt8)palIndex;
        return;
    }

    depth--;
    for (i = 0; i < 16; i++) {
        RwInt32 suborigin[4];

        SubOrigin(suborigin, origin, i, depth);
        assignindex(root->Branch.dir[i], suborigin, depth, region, palIndex);
    }
}

static __inline void nAssign(OctNode *root, box *cube, RwInt32 palIndex)
{
    RwInt32 origin[4];

    origin[0] = 0;
    origin[1] = 0;
    origin[2] = 0;
    origin[3] = 0;
    assignindex(root, origin, QuantDepth, cube, palIndex);
}

/* sum of all leaves inside the region; a node that lies in it as a whole has its sum already */
// FUNCTION: 0x001E9620
static void addvolume(OctNode *root, RwInt32 *origin, RwInt32 depth, box *region, LeafNode *volume)
{
    box     cube;
    RwInt32 dR, dG, dB, dA;
    RwInt32 i;

    if (!root) {
        return;
    }

    cube.col0[0] = origin[0];
    cube.col0[1] = origin[1];
    cube.col0[2] = origin[2];
    cube.col0[3] = origin[3];
    cube.col1[0] = origin[0] + (1 << depth);
    cube.col1[1] = origin[1] + (1 << depth);
    cube.col1[2] = origin[2] + (1 << depth);
    cube.col1[3] = origin[3] + (1 << depth);

    /* apart? */
    dR = cube.col1[0] - region->col0[0];
    dG = cube.col1[1] - region->col0[1];
    dB = cube.col1[2] - region->col0[2];
    dA = cube.col1[3] - region->col0[3];
    if ((dR <= 0) || (dG <= 0) || (dB <= 0) || (dA <= 0)) {
        return;
    }
    dR = cube.col0[0] - region->col1[0];
    dG = cube.col0[1] - region->col1[1];
    dB = cube.col0[2] - region->col1[2];
    dA = cube.col0[3] - region->col1[3];
    if ((dR >= 0) || (dG >= 0) || (dB >= 0) || (dA >= 0)) {
        return;
    }

    /* inside? */
    dR = cube.col0[0] - region->col0[0];
    dG = cube.col0[1] - region->col0[1];
    dB = cube.col0[2] - region->col0[2];
    dA = cube.col0[3] - region->col0[3];
    if ((dR >= 0) && (dG >= 0) && (dB >= 0) && (dA >= 0)) {
        dR = region->col1[0] - cube.col1[0];
        dG = region->col1[1] - cube.col1[1];
        dB = region->col1[2] - cube.col1[2];
        dA = region->col1[3] - cube.col1[3];
        if ((dR >= 0) && (dG >= 0) && (dB >= 0) && (dA >= 0)) {
            StatsAdd(volume, volume, &root->Leaf);
            return;
        }
    }

    if (depth > 0) {
        depth--;
        for (i = 0; i < 16; i++) {
            RwInt32 suborigin[4];

            SubOrigin(suborigin, origin, i, depth);
            addvolume(root->Branch.dir[i], suborigin, depth, region, volume);
        }
    }
}

static __inline LeafNode *nVol(LeafNode *volume, OctNode *root, box *cube)
{
    RwInt32 origin[4];

    origin[0] = 0;
    origin[1] = 0;
    origin[2] = 0;
    origin[3] = 0;
    InitLeaf(volume);
    addvolume(root, origin, QuantDepth, cube, volume);
    return volume;
}

/* the cut of a box across one component that leaves the least variance, found by halving; returns that variance */
// FUNCTION: 0x001E9800
static RwReal FindBestCut(OctNode *root, box *cube, RwInt32 channel, RwInt32 *cuts, LeafNode *whole)
{
    box      leftCube;
    LeafNode left, right;
    RwReal   minimum;
    RwInt32  low, high;

    minimum = whole->variance;
    leftCube = *cube;

    low = cube->col0[channel];
    high = cube->col1[channel];
    while (high - low > 1) {
        RwInt32 middle = low + ((high - low) >> 1);

        leftCube.col1[channel] = middle;
        nVol(&left, root, &leftCube);
        StatsSub(&right, whole, &left);
        if (left.weight == 0.0f) {
            low = middle;
        } else if (right.weight == 0.0f) {
            high = middle;
        } else {
            RwReal sum = left.variance + right.variance;

            if (sum < minimum) {
                minimum = sum;
                cuts[channel] = leftCube.col1[channel];
            }
            if (left.variance < right.variance) {
                low = middle;
            } else {
                high = middle;
            }
        }
    }

    return minimum;
}

/* cut the first box in two if that helps */
// FUNCTION: 0x001E9A60
static RwBool nCut(OctNode *root, LeafNode *whole, box *first, box *second)
{
    RwReal  minimum[4];
    RwInt32 cuts[4];
    RwInt32 best;
    RwInt32 i;

    minimum[0] = FindBestCut(root, first, 0, cuts, whole);
    minimum[1] = FindBestCut(root, first, 1, cuts, whole);
    minimum[2] = FindBestCut(root, first, 2, cuts, whole);
    minimum[3] = FindBestCut(root, first, 3, cuts, whole);

    best = 0;
    for (i = 0; i < 4; i++) {
        if (minimum[i] < minimum[best]) {
            best = i;
        }
    }

    if (minimum[best] < whole->variance) {
        *second = *first;
        first->col1[best] = second->col0[best] = (RwUInt8)cuts[best];
        return TRUE;
    }
    return FALSE;
}

/* every node gets the sum of the leaves below it */
// FUNCTION: 0x001E9B40
static LeafNode *CalcNodeWeights(OctNode *root, RwRGBA *origin, RwInt32 depth)
{
    LeafNode *leaf = NULL;

    if (root) {
        leaf = &root->Leaf;
        if (depth > 0) {
            RwInt32 i;

            InitLeaf(leaf);
            for (i = 0; i < 16; i++) {
                RwRGBA    suborigin;
                LeafNode *subnode;
                RwUInt32  shift = depth - 1 + (8 - QuantDepth);

                suborigin.red = (RwUInt8)(origin->red + (((i >> 3) & 1) << shift));
                suborigin.green = (RwUInt8)(origin->green + (((i >> 2) & 1) << shift));
                suborigin.blue = (RwUInt8)(origin->blue + (((i >> 1) & 1) << shift));
                suborigin.alpha = (RwUInt8)(origin->alpha + ((i & 1) << shift));
                subnode = CalcNodeWeights(root->Branch.dir[i], &suborigin, depth - 1);
                if (subnode) {
                    StatsAdd(leaf, leaf, subnode);
                }
            }
        } else {
            LeafCalcStats(leaf, origin);
        }
    }

    return leaf;
}

// FUNCTION: 0x001E9D60
static RwInt32 CountLeafs(OctNode *root, RwInt32 depth)
{
    RwInt32 count = 0;

    if (root) {
        if (depth > 0) {
            RwInt32 i;

            for (i = 0; i < 16; i++) {
                count += CountLeafs(root->Branch.dir[i], depth - 1);
            }
        } else {
            count = 1;
        }
    }

    return count;
}

/* few enough colours: every leaf gets an entry of its own; returns the next free one */
// FUNCTION: 0x001E9DB0
static RwInt32 ExtractNodes(OctNode *root, RwRGBA *palette, RwInt32 numNodes, RwInt32 depth)
{
    if (root) {
        if (depth > 0) {
            RwInt32 i;

            for (i = 0; i < 16; i++) {
                numNodes = ExtractNodes(root->Branch.dir[i], palette, numNodes, depth - 1);
            }
        } else {
            RepresentativeColor(&palette[numNodes], &root->Leaf);
            root->Leaf.palIndex = (RwUInt8)numNodes;
            numNodes++;
        }
    }

    return numNodes;
}

// FUNCTION: 0x001E9E20
static RwUInt8 GetIndex(OctNode *root, OctantMap octants, RwInt32 depth)
{
    RwUInt8 result;

    if (depth == 0) {
        result = root->Leaf.palIndex;
    } else {
        result = GetIndex(root->Branch.dir[octants & 15], octants >> 4, depth - 1);
    }

    return result;
}

/* returns the number of colours used */
// FUNCTION: 0x001E9E60
// NONMATCHING: 4 rows, 1211 bytes for 1212: the last RepresentativeColor inlined here: the game loads ac.green and multiplies it by
// 1 / weight, ours copies 1 / weight and multiplies that. Nothing tried yet (rw2a)
RwInt32 RwPalQuantResolvePalette(RwRGBA *palette, RwInt32 maxcols, rwPalQuant *pq)
{
    RwInt32 numcols, uniquecols;
    RwInt32 i;
    RwRGBA  origin = {0, 0, 0, 0};

    CalcNodeWeights(pq->root, &origin, QuantDepth);

    for (i = 0; i < maxcols; i++) {
        palette[i].red = 0;
        palette[i].green = 0;
        palette[i].blue = 0;
        palette[i].alpha = 0;
    }

    numcols = maxcols;
    uniquecols = CountLeafs(pq->root, QuantDepth);
    if (uniquecols <= numcols) {
        numcols = uniquecols;
        ExtractNodes(pq->root, palette, 0, QuantDepth);
    } else {
        pq->Mcube[0].col0[0] = 0;
        pq->Mcube[0].col0[1] = 0;
        pq->Mcube[0].col0[2] = 0;
        pq->Mcube[0].col0[3] = 0;
        pq->Mcube[0].col1[0] = 1 << QuantDepth;
        pq->Mcube[0].col1[1] = 1 << QuantDepth;
        pq->Mcube[0].col1[2] = 1 << QuantDepth;
        pq->Mcube[0].col1[3] = 1 << QuantDepth;
        nVol(&pq->Mvolume[0], pq->root, &pq->Mcube[0]);
        pq->Mvv[0] = pq->Mvolume[0].variance;

        for (i = 1; i < numcols; i++) {
            RwInt32 nextSplit = -1;
            RwInt32 k;
            RwReal  maximum = 0.0f;

            for (k = 0; k < i; k++) {
                if (pq->Mvv[k] > maximum) {
                    maximum = pq->Mvv[k];
                    nextSplit = k;
                }
            }
            if (nextSplit == -1) {
                break;
            }

            if (nCut(pq->root, &pq->Mvolume[nextSplit], &pq->Mcube[nextSplit], &pq->Mcube[i])) {
                nVol(&pq->Mvolume[nextSplit], pq->root, &pq->Mcube[nextSplit]);
                nVol(&pq->Mvolume[i], pq->root, &pq->Mcube[i]);
                pq->Mvv[nextSplit] = pq->Mvolume[nextSplit].variance;
                pq->Mvv[i] = pq->Mvolume[i].variance;
            } else {
                /* this box stays as it is */
                pq->Mvv[nextSplit] = 0.0f;
                i--;
            }
        }

        for (i = 0; i < numcols; i++) {
            nAssign(pq->root, &pq->Mcube[i], i);
            RepresentativeColor(&palette[i], &pq->Mvolume[i]);
        }
    }

    return numcols;
}

/* the image's pixels as palette entries; dstPacked: two pixels of 4 bits in each byte, else one */
// FUNCTION: 0x001EA320
// NONMATCHING: 261 rows, 1163 bytes for 1148: the game reads QuantDepth again for every pixel, here it is read once in front of the loops. A
// public QuantDepth is read again too, but spoils RwPalQuantAddImage (115 rows) and RwPalQuantResolvePalette (140 rows) (rw2a)
void RwPalQuantMatchImage(RwUInt8 *dstpixels, RwInt32 dststride, RwInt32 dstdepth, RwBool dstPacked, rwPalQuant *pq, RwImage *img)
{
    RwUInt32  width, x, height;
    RwUInt32  stride = img->stride;
    RwUInt8  *pixels = img->cpPixels;
    RwRGBA   *palette;
    RwUInt8  *dst;
    RwUInt8   index;
    OctantMap octants;

    if ((dstdepth == 4) && (dstPacked == TRUE)) {
        switch (img->depth) {
            case 4:
            case 8:
                palette = img->palette;
                height = img->height;
                while (height--) {
                    RwUInt8 *src = pixels;

                    dst = dstpixels;
                    width = img->width;
                    for (x = 0; x < width; x++) {
                        octants = GetOctAdr(&palette[*src++]);
                        index = GetIndex(pq->root, octants, QuantDepth);
                        if (x & 1) {
                            *dst &= 0x0F;
                            *dst |= (index & 0x0F) << 4;
                            dst++;
                        } else {
                            *dst &= 0xF0;
                            *dst |= index & 0x0F;
                        }
                    }
                    pixels += stride;
                    dstpixels += dststride;
                }
                break;

            case 32:
                height = img->height;
                while (height--) {
                    RwRGBA *src = (RwRGBA *)pixels;

                    dst = dstpixels;
                    width = img->width;
                    for (x = 0; x < width; x++) {
                        octants = GetOctAdr(src++);
                        index = GetIndex(pq->root, octants, QuantDepth);
                        if (x & 1) {
                            *dst &= 0x0F;
                            *dst |= (index & 0x0F) << 4;
                            dst++;
                        } else {
                            *dst &= 0xF0;
                            *dst |= index & 0x0F;
                        }
                    }
                    pixels += stride;
                    dstpixels += dststride;
                }
                break;
        }
    } else {
        switch (img->depth) {
            case 4:
            case 8:
                palette = img->palette;
                height = img->height;
                while (height--) {
                    RwUInt8 *src = pixels;

                    dst = dstpixels;
                    width = img->width;
                    while (width--) {
                        octants = GetOctAdr(&palette[*src++]);
                        index = GetIndex(pq->root, octants, QuantDepth);
                        *dst++ = index;
                    }
                    pixels += stride;
                    dstpixels += dststride;
                }
                break;

            case 32:
                height = img->height;
                while (height--) {
                    RwRGBA *src = (RwRGBA *)pixels;

                    dst = dstpixels;
                    width = img->width;
                    while (width--) {
                        octants = GetOctAdr(src++);
                        index = GetIndex(pq->root, octants, QuantDepth);
                        *dst++ = index;
                    }
                    pixels += stride;
                    dstpixels += dststride;
                }
                break;
        }
    }
}

// FUNCTION: 0x001EA7A0
RwBool RwPalQuantInit(rwPalQuant *pq)
{
    RwUInt32 i, j;
    RwUInt32 maxval = 1 << QuantDepth;

    for (i = 0; i < maxval; i++) {
        OctantMap mask = 0;

        for (j = 0; j < QuantDepth; j++) {
            mask |= (i & (1 << j)) ? (1 << ((QuantDepth - 1 - j) * 4)) : 0;
        }
        splice[i] = mask;
    }

    pq->fpCubeNodes = RwFreeListCreate(sizeof(OctNode), 1024, sizeof(RwUInt32), rwPALQUANTHINT);
    pq->root = (OctNode *)RwFreeListAlloc(pq->fpCubeNodes, rwPALQUANTHINT);
    InitBranch(&pq->root->Branch);
    return TRUE;
}

// FUNCTION: 0x001EA880
static void DeleteOctTree(rwPalQuant *pq, OctNode *root, RwInt32 depth)
{
    if (root) {
        if (depth > 0) {
            RwInt32 i;

            for (i = 0; i < 16; i++) {
                DeleteOctTree(pq, root->Branch.dir[i], depth - 1);
            }
        }
        RwFreeListFree(pq->fpCubeNodes, root);
    }
}

// FUNCTION: 0x001EA8D0
void RwPalQuantTerm(rwPalQuant *pq)
{
    DeleteOctTree(pq, pq->root, QuantDepth);
    pq->root = NULL;
    RwFreeListDestroy(pq->fpCubeNodes);
}
