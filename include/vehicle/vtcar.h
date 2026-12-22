// The vehicle object whose vtable is 0x3B1108 (C_vt_003B1108, src/vehicle/C_vt_003B1108.cpp,
// 0x106630-0x10A9D0; slots 2 and 3 are shared with C_vt_003B1120). Provisional view: only fields the
// decompiled functions touch are named. Placeholder names.
#ifndef VEHICLE_VTCAR_H
#define VEHICLE_VTCAR_H

#include "core/defs.h"
#include "core/matrix.h"
#include "world/worldstream.h"

// What the world-mesh callback sees of a triangle: its surface type, one byte at +4 of the record at +0x60.
struct CMeshSurface { char pad00[4]; unsigned char type; };
struct CMeshItem { char pad00[0x60]; CMeshSurface *surface; };

// A surface id word: surface type in the low byte, flags in the high byte. The setter is a masked clear and an or
// (h1c): `lea eax,[eax+edx*2]; mov byte ptr [eax],0x26` in 0x122D00 and `and byte ptr [m],0` in 0x11AEF0 are its two
// halves after constant folding; a bit-field or byte member store folds the address instead.
struct CSurfaceId
{
    unsigned short word;

    int  Type() const { return word & 0xFF; }
    void SetType(int type) { word &= 0xFF00; word |= type; }
};

// A list of up to 0x60 contact triangles at +0x200: count, matrix array, surface ids.
struct CContactList { int count; CMatrix *tris; short *ids; };

class CVtCar
{
public:
    // The real object has a vptr at +0 (vtable 0x3B1108); the 16-aligned members would make the
    // compiler pad it to 16 and shift every offset, so the methods below are declared non-virtual
    // (the harness pins them to their declared thiscall).
    void Func_106D00(float dt);                         // 0x106D00 (slot 0, this=ECX, ret 4)
    bool &Flag4D0() { return *(bool *)((char *)this + 0x4D0); }   // +0x4D0 lies in the derived object
    void ResetTarget();                                 // 0x106EF0 (slot 1, this=ECX)
    void Arm(char value, int unused);                   // 0x109E10 (slot 2, ret 8)
    void Reset();                                       // 0x109E40 (slot 3 of C_vt_003B1120, this=ECX)
    void SetFlagAndReset();                             // 0x107940 (slot 3 of C_vt_003B1108, this=ECX): sets +0x4D0, tail-jumps to Reset

    void CollectSurfaces();                             // 0x109D20 (this=EDI)
    void Func_1072A0();                                 // 0x1072A0 (slot 4, this=ECX; C_vt_003B1108.cpp): per-frame update
    void BodyContactStep();                             // 0x109EA0's body (forceinline, playercarrumble.cpp; esc681): the function is CVehicleBaseView::Func_109EA0 (vehiclesim.h)

    void         *m_vtable;                             // +0x00
    char          pad04[0x70 - 4];
    CMatrix       m_70;                                 // +0x70 copy of the world matrix
    char          padB0[0xBC - 0xB0];
    float         m_BC;                                 // +0xBC
    CVec4         m_C0;                                 // +0xC0
    char          padD0[0xE0 - 0xD0];
    CVec4         m_E0;                                 // +0xE0
    CVec4         m_F0;                                 // +0xF0
    char          pad100[0x150 - 0x100];
    CVec4         m_150;                                // +0x150
    CVec4         m_160;                                // +0x160 (the 0x60 bytes from here are cleared)
    CVec4         m_170;                                // +0x170
    char          pad180[0x190 - 0x180];
    short         m_190;                                // +0x190
    char          pad192[2];
    float         m_194;                                // +0x194
    int           m_198;                                // +0x198
    char          pad19C[0x1CC - 0x19C];
    float         m_1CC;                                // +0x1CC (copied into the query position's w)
    char          pad1D0[0x200 - 0x1D0];
    CContactList *m_contacts;                           // +0x200
    CMatrix      *m_matrix;                             // +0x204 world matrix (row 3 = position)
    char          pad208[0x20E - 0x208];
    bool          m_20E;                                // +0x20E
    char          pad20F;
    bool          m_armed;                              // +0x210
    char          pad211;
    bool          m_212;                                // +0x212
    char          pad213[0x215 - 0x213];
    char          m_control;                            // +0x215 1 = local human player
    char          m_section;                            // +0x216 section the car is in, -1 = none
    char          m_stream;                             // +0x217 index of the world streamer used
    char          m_armValue;                           // +0x218
    char          pad219[0x260 - 0x219];
    CVec4         m_260;                                // +0x260
    char          pad270[0x2B0 - 0x270];
    int           m_2B0;                                // +0x2B0
    float         m_2B4;                                // +0x2B4
    char          pad2B8[2];
    char          m_2BA;                                // +0x2BA
    char          m_2BB;                                // +0x2BB
    char          pad2BC[0x4D0 - 0x2BC];
};
typedef char CheckSize_CVtCar[sizeof(CVtCar) == 0x4D0 ? 1 : -1];

// 0x0010A440 (m=EAX, car=EDX): sets the car's world matrix and its copy at +0x70.
void SetCarMatrix(CVtCar *car, const CMatrix *m);
// 0x00109CE0 (item and car on the stack, caller-pop): world-mesh callback.
bool CollectSurfaceCallback(CMeshItem *item, CVtCar *car);
// 0x0010A8E0 (item=ECX, car=ESI): adds the triangle to the car's contact list.
bool AddContactTri(CMeshItem *item, CVtCar *car);

// 0x001073E0 (car on the stack, ret 4; not decompiled).
void __stdcall Func_1073E0(CVtCar *car);

#endif
