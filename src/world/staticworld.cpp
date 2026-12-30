// The fixed part of the world (CStaticWorld): turns the offsets of a freshly loaded block into pointers.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/smallranges.h"
#include "world/staticworld.h"

// The file's own constant.
const float krMaxBloomDistance = 1000.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants504(float r) { return r * krMaxBloomDistance; }

// FUNCTION: 0x0019b4a0
void CMeshGroupList::Relocate()
{
    groups = (CMeshGroup *)((char *)groups + (int)this);
    for (int i = 0; i < count; i++) {
        groups[i].batch.Relocate();
        char *&data = groups[i].data;
        if (data)
            data += (int)this;
    }
}

// FUNCTION: 0x0019b4e0
// ONLY-MATCHING: the tmp variables, the extra blocks and the while loops.
void CStaticWorld::Relocate()
{
    int base = (int) this;
    int i_1;
    {
        if (movingInstances)
            movingInstances += base;
        {
            char **tmp3;
            if (instances) {
                instances = (CStaticInstance *)((char *)instances + base);
                for (int i = 0; i < numInstances; i++) {
                    CStaticInstance *inst = &instances[i];
                    if (inst->refs) {
                        inst->refs = (char * *)((char *)inst->refs + (int) inst);
                        for (int j = 0; j < inst->numRefs; j++) {
                            CStaticInstance *tmp0 = inst;
                            tmp0->refs[j] += (int) inst;
                        }
                    }
                }
            }
            if (objects) {
                char *tmp7 = (char *)objects;
                objects = (CWorldObject * *)((char *)objects + base);
                for (int i = 0; i < numObjects; i++) {
                    tmp7 = (char *)objects[i];
                    CWorldObject **tmp9 = objects;
                    tmp9[i] = (CWorldObject *)(tmp7 + base);
                    objects[i]->Relocate();
                }
            }
            if (groupLists) {
                groupLists = (CMeshGroupList *)((char *)groupLists + base);
                for (int i = 0; i < numGroupLists; i++)
                    groupLists[i].Relocate();
            }
            if (waterLists) {
                waterLists = (CMeshGroupList *)((char *)waterLists + base);
                for (int i = 0; i < numWaterLists; i++)
                    waterLists[i].Relocate();
            }
            int i_0;
            if (reflectedLists) {
                reflectedLists = (CMeshGroupList *)((char *)reflectedLists + base);
                i_0 = 0;
                while (i_0 < numReflectedLists) {
                    reflectedLists[i_0].Relocate();
                    i_0++;
                }
            }
            if (blurredLists) {
                blurredLists = (CMeshGroupList *)((char *)blurredLists + base);
                for (int i = 0; i < numBlurredLists; i++)
                    blurredLists[i].Relocate();
            }
            if (sceneryKinds) {
                sceneryKinds = (CSceneryKind *)((char *)sceneryKinds + base);
                for (int i = 0; i < numSceneryKinds; i++) {
                    sceneryKinds[i].meshes[0].Relocate();
                    if (sceneryKinds[i].flags & MATERIAL_SLOT1)
                        sceneryKinds[i].meshes[1].Relocate();
                    if (sceneryKinds[i].flags & MATERIAL_SLOT2)
                        sceneryKinds[i].meshes[2].Relocate();
                }
            }
            if (propKinds) {
                propKinds = (CSceneryKind *)((char *)propKinds + base);
                for (int i = 0; i < numPropKinds; i++) {
                    propKinds[i].meshes[0].Relocate();
                    if (propKinds[i].flags & MATERIAL_SLOT1)
                        propKinds[i].meshes[1].Relocate();
                    if (propKinds[i].flags & MATERIAL_SLOT2)
                        propKinds[i].meshes[2].Relocate();
                }
            }
            if (propCounts) {
                tmp3 = propCounts;
                propCounts = (char * *)((char *)tmp3 + base);
                for (int i = 0; i < numSections; i++) {
                    char *&p = propCounts[i];
                    if (p)
                        p += base;
                }
            }
        }
    }
    if (propLists) {
        propLists = (char * **)((char *)propLists + base);
        {
            i_1 = 0;
            while (i_1 < numSections) {
                if (propLists[i_1]) {
                    char ***tmp8 = propLists;
                    tmp8[i_1] = (char * *)((char *)propLists[i_1] + base);
                    for (int j = 0; j < numPropKinds; j++) {
                        if (propLists[i_1][j])
                            propLists[i_1][j] += base;
                    }
                }
                i_1++;
            }
        }
    }
    if (kindOfProp)
        kindOfProp += base;
    if (propMatrices)
        propMatrices += base;
    if (sections)
        sections += base;
    if (data5C)
        data5C += base;
}
