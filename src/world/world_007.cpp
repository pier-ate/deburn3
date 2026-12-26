// Static-world relocation (config/tu_split.csv tu 505, 0x19B440-0x19B890, .CRT$XCU segment 486;
// header blocks H1 H2 H3 H5 H4). Turns the offsets of a freshly loaded block into pointers.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/smallranges.h"
#include "core/consts/oldnames.h"
#include "world/staticworld.h"

// The file's own constants, in the game's order (row 504 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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
void CStaticWorld::Relocate()
{
    int base = (int) this;
    int i_1;
    {
        if (data10)
            data10 += base;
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
            if (listsA) {
                listsA = (CMeshGroupList *)((char *)listsA + base);
                for (int i = 0; i < numListsA; i++)
                    listsA[i].Relocate();
            }
            if (listsB) {
                listsB = (CMeshGroupList *)((char *)listsB + base);
                for (int i = 0; i < numListsB; i++)
                    listsB[i].Relocate();
            }
            int i_0;
            if (listsC) {
                listsC = (CMeshGroupList *)((char *)listsC + base);
                i_0 = 0;
                while (i_0 < numListsC) {
                    listsC[i_0].Relocate();
                    i_0++;
                }
            }
            if (listsD) {
                listsD = (CMeshGroupList *)((char *)listsD + base);
                for (int i = 0; i < numListsD; i++)
                    listsD[i].Relocate();
            }
            if (materialsA) {
                materialsA = (CMaterial *)((char *)materialsA + base);
                for (int i = 0; i < numMaterialsA; i++) {
                    materialsA[i].slots[0].Relocate();
                    if (materialsA[i].flags & MATERIAL_SLOT1)
                        materialsA[i].slots[1].Relocate();
                    if (materialsA[i].flags & MATERIAL_SLOT2)
                        materialsA[i].slots[2].Relocate();
                }
            }
            if (materialsB) {
                materialsB = (CMaterial *)((char *)materialsB + base);
                for (int i = 0; i < numMaterialsB; i++) {
                    materialsB[i].slots[0].Relocate();
                    if (materialsB[i].flags & MATERIAL_SLOT1)
                        materialsB[i].slots[1].Relocate();
                    if (materialsB[i].flags & MATERIAL_SLOT2)
                        materialsB[i].slots[2].Relocate();
                }
            }
            if (tablesA) {
                tmp3 = tablesA;
                tablesA = (char * *)((char *)tmp3 + base);
                for (int i = 0; i < numTables; i++) {
                    char *&p = tablesA[i];
                    if (p)
                        p += base;
                }
            }
        }
    }
    if (tablesB) {
        tablesB = (char * **)((char *)tablesB + base);
        {
            i_1 = 0;
            while (i_1 < numTables) {
                if (tablesB[i_1]) {
                    char ***tmp8 = tablesB;
                    tmp8[i_1] = (char * *)((char *)tablesB[i_1] + base);
                    for (int j = 0; j < numMaterialsB; j++) {
                        if (tablesB[i_1][j])
                            tablesB[i_1][j] += base;
                    }
                }
                i_1++;
            }
        }
    }
    if (data44)
        data44 += base;
    if (data48)
        data48 += base;
    if (data58)
        data58 += base;
    if (data5C)
        data5C += base;
}
