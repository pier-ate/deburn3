// Static-world relocation (config/tu_split.csv tu 505, 0x19B440-0x19B890, .CRT$XCU segment 486;
// header blocks H1 H2 H3 H5 H4). Turns the offsets of a freshly loaded block into pointers.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "world/staticworld.h"

// FUNCTION: 0x0019b440
void CMeshBatch::Relocate()
{
    if (numParts > 0) {
        ref.Relocate();
        parts = (CMeshPart *)((char *)parts + (int)this);
        for (int i = 0; i < numParts; i++) {
            CMeshPart *part = &parts[i];
            part->data += (int)part;
        }
    }
}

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

// FUNCTION: 0x0019b4e0  (NONMATCHING: base/index operand order in the two material loops is swapped, and the tablesB loop copies the relocated table pointer through ESI)
void CStaticWorld::Relocate()
{
    int base = (int)this;
    if (data10)
        data10 += base;
    if (instances) {
        instances = (CStaticInstance *)((char *)instances + base);
        for (int i = 0; i < numInstances; i++) {
            CStaticInstance *inst = &instances[i];
            if (inst->refs) {
                inst->refs = (char **)((char *)inst->refs + (int)inst);
                for (int j = 0; j < inst->numRefs; j++)
                    inst->refs[j] += (int)inst;
            }
        }
    }
    if (objects) {
        objects = (CWorldObject **)((char *)objects + base);
        for (int i = 0; i < numObjects; i++) {
            objects[i] = (CWorldObject *)((char *)objects[i] + base);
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
    if (listsC) {
        listsC = (CMeshGroupList *)((char *)listsC + base);
        for (int i = 0; i < numListsC; i++)
            listsC[i].Relocate();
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
        tablesA = (char **)((char *)tablesA + base);
        for (int i = 0; i < numTables; i++) {
            char *&p = tablesA[i];
            if (p)
                p += base;
        }
    }
    if (tablesB) {
        tablesB = (char ***)((char *)tablesB + base);
        for (int i = 0; i < numTables; i++) {
            if (tablesB[i]) {
                tablesB[i] = (char **)((char *)tablesB[i] + base);
                for (int j = 0; j < numMaterialsB; j++) {
                    if (tablesB[i][j])
                        tablesB[i][j] += base;
                }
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
