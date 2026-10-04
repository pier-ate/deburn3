// Entity table maintenance and crash-state helpers (config/tu_split.csv tu 376, 0x115FC0-0x116E30).
#include "core/defs.h"
#include "core/conv.h"
#include "vehicle/entitytable.h"
#include "vehicle/debugdisplay.h"
#include "assets/skeldebug.h"

extern CEntitySlot g_entitySlots[];     // 0x0064B380
struct CContact { CEntitySlot *a, *b; char pad08[0x30 - 8]; };   // 0x30 bytes, array at 0x00731FC4
extern CContact g_contacts[];           // 0x00731FC4
extern float g_debugPlaneY;             // 0x0073A214
void DrawEntityBoxes();                 // 0x00116310

extern int g_numEntities;               // 0x00667E80 slot count of the entity table
extern int g_numContacts;                 // 0x00734FA0 contact count
extern int g_numSlotsC;                 // 0x00731F9C
extern unsigned __int64 g_maskA;        // 0x00734FB0
extern unsigned __int64 g_maskB;        // 0x00734FA8
extern int g_maxEntities;               // 0x004A1DAC
extern int g_maxContacts;                 // 0x004A1DB0
extern int g_maxSlotsC;                 // 0x004A1DB4
extern int g_maxMaskA;                  // 0x004A1DB8
extern int g_maxMaskB;                  // 0x004A1DBC
void UpdateDebugMaxima();               // 0x00116110



// FUNCTION: 0x00116080
// this in EAX. Turns every debug display flag off.
void ResetDebugDisplay(CDebugDisplay *d)
{
    d->f18 = 1.5f;
    d->f1C = 0.3f;
    d->enabled = false;
    d->show07 = false;
    d->show08 = false;
    d->b09 = false;
    d->b0B = false;
    d->show06 = false;
    d->b0A = false;
    d->showCollisionTris = false;
    d->b0D = false;
    d->b0E = false;
    d->b0F = false;
    d->showHulls = false;
    d->b11 = false;
    d->b12 = true;
    d->b13 = true;
    d->i14 = 0;
    d->numTriCars = 0;
    d->numHulls = 0;
    d->b01 = false;
    d->b02 = false;
    d->i20 = 0;
    d->i24 = 0;
    d->i28 = 0;
    d->i2C = 150;
    d->b03 = false;
    d->showSkeletons = false;
    d->b05 = false;
    g_debugDisplay5A7F9C = 5.0f / 6.0f;
}

// FUNCTION: 0x00115fc0 ?ResetRacerSlot@CEntityTable@@ (NONMATCHING table/racer registers swapped (EBP/EDI) and the type byte is reloaded for the ==7 test; tried: &slots[i], s++, IsCarType(char), member IsCar())
// Table on the stack (ret 4), slot index in EAX.
void CEntityTable::ResetRacerSlot(int index)
{
    CONV_STACK_THIS();
    CCarObject *racer = slots[index].obj;
    for (int i = 0; i < Count(); i++) {
        CEntitySlot *s = &slots[i];
        if (s->IsCar() && s->type == 7 && s->obj->target == racer) {
            s->obj->Reset();
            s->dirty = 1;
        }
    }
    for (int i = 0; i < racer->model->parts->count; i++) {
        if (racer->partState->state[i] == 3)
            racer->partState->state[i] = 4;
    }
}

#define COUNT_BIT(mask) { if ((mask) & bit) count++; bit <<= 1; }

// FUNCTION: 0x00116110
// Debug statistics: remembers the highest entity/slot counts and populated mask bits seen so far.
void UpdateDebugMaxima()
{
    if (g_numEntities > g_maxEntities)
        g_maxEntities = g_numEntities;
    if (g_numContacts > g_maxContacts)
        g_maxContacts = g_numContacts;
    if (g_numSlotsC > g_maxSlotsC)
        g_maxSlotsC = g_numSlotsC;

    int count = 0;
    unsigned __int64 bit = 1;
    for (int i = 0; i < 8; i++) {
        COUNT_BIT(g_maskA);
        COUNT_BIT(g_maskA);
        COUNT_BIT(g_maskA);
        COUNT_BIT(g_maskA);
    }
    if (count > g_maxMaskA)
        g_maxMaskA = count;

    count = 0;
    bit = 1;
    for (int i = 0; i < 16; i++) {
        COUNT_BIT(g_maskB);
        COUNT_BIT(g_maskB);
        COUNT_BIT(g_maskB);
        COUNT_BIT(g_maskB);
    }
    if (count > g_maxMaskB)
        g_maxMaskB = count;
}

// FUNCTION: 0x00116270
// Debug pass: draws every car's collision skeleton and mesh normals. `d` is on the stack (ret 4).
void CDebugDisplay::DrawSkeletons()
{
    for (int i = 0; i < g_numEntities; i++) {
        CEntitySlot *s = &g_entitySlots[i];
        CDebugShape *shape;
        if (s->type == 3) {
            if (!s->obj->body)
                continue;
            shape = &s->obj->body->shape;
        } else if (s->IsCar()) {
            shape = s->obj->shape;
        } else {
            continue;
        }
        if (shape) {
            ((CSkeleton *)shape)->DrawDebug(s->model, showSkeletons);
            DrawMeshNormals((CDebugMesh *)shape, s->model, shape->normals, shape->verts, showSkeletons);
        }
    }
}

// FUNCTION: 0x00116310  (NONMATCHING: the game stores 0.0 to colour.a before r/b/a=1.0 (dead store VC drops here); loop/lines otherwise identical; tried: store orders)
// Debug pass: outlines each entity's bounding rectangle (white, or magenta when it appears in the
// contact list).
void DrawEntityBoxes()
{
    __declspec(align(16)) CColourF colour;
    CLine3D line;
    CVec4 c[4];
    colour.r = 1.0f;
    colour.b = 1.0f;
    colour.a = 1.0f;
    c[0].y = g_debugPlaneY;
    c[1].y = g_debugPlaneY;
    c[2].y = g_debugPlaneY;
    c[3].y = g_debugPlaneY;
    for (int i = 0; i < g_numEntities; i++) {
        CEntitySlot *s = &g_entitySlots[i];
        colour.g = 0.0f;
        for (int j = 0; j < g_numContacts; j++) {
            if (g_contacts[j].a == s || g_contacts[j].b == s)
                colour.g = 1.0f;
        }
        c[0].x = s->x0;
        c[0].z = s->z0;
        c[1].x = s->x1;
        c[1].z = s->z0;
        c[2].x = s->x1;
        c[2].z = s->z1;
        c[3].x = s->x0;
        c[3].z = s->z1;
        line.a = c[0];
        line.b = c[1];
        line.Draw(&colour);
        line.a = c[1];
        line.b = c[2];
        line.Draw(&colour);
        line.a = c[2];
        line.b = c[3];
        line.Draw(&colour);
        line.a = c[3];
        line.b = c[0];
        line.Draw(&colour);
    }
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
float g_debugDisplay5A7F9C;                              // 0x005a7f9c
// ==== end datadefs ====
