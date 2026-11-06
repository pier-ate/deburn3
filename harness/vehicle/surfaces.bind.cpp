// esc510: the real BindMgrObj 0x1069C0 (matched in src/vehicle/C_vt_003B1108.cpp) as the callee of CarMgrFind
// 0x111340, replacing the driver's sink stand-in (conv DIFF: the game's body copies part EAX->EBX and car ECX->EDI
// inside an aligned frame, obj in ESI). Copied verbatim with its private structs; callees: Func_109270 (stand-in in
// surfaces.crashobj.cpp), CHull::MakeBox (real, assets_002 via surfaces.crashobj.cpp), CVehicle::Func_109BB0
// (stand-in in surfaces.drv.cpp).
#include "core/defs.h"
#include "core/conv.h"
#include "core/maths.h"
#include "core/rdataconst.h"            // g_k3A69C4
#include "assets/hull.h"
#include "vehicle/vehiclesim.h"

struct CRumbleSlot;
bool __stdcall Func_109270(CRumbleSlot *s);     // 0x00109270
struct CRumbleTable
{
    char *m_0;                          // +0x00 (+0x1C)
    char *m_4;                          // +0x04 (+0x40)
    char *m_8;                          // +0x08 (+0x100)
    char *m_c;                          // +0x0C (+0x180)
    char *m_10;                         // +0x10 (+0x1A4)
    char  m_data[0x210 - 20];
};
struct CBindWheel { float m_00; char pad04[0xC0 - 4]; };            // 0xC0 per wheel at car+0x870
struct CBindPartRec { char pad00[0x0C]; signed char m_0c; char pad0d[3]; CMatrix m_10; };   // 0x50 bytes
struct CBindRecTable { char pad00[8]; CBindPartRec *m_8; };
struct CBindDamage { char pad000[0x180]; CMatrix m_180[16]; char pad580[0x1024 - 0x580]; CBindRecTable *m_1024; };
struct CBindDef { char pad00[0x40]; unsigned char *m_40; };
struct CBindCar
{
    char          pad000[0x870];
    CBindWheel    m_870[4];
    char          padB70[0xCC0 - 0xB70];
    CBindDef     *m_def;                // +0xCC0
    CBindDamage  *m_damage;             // +0xCC4
    CMatrix      *m_cc8[4];             // +0xCC8
};
struct CBindObj
{
    char          pad000[0x1CC];
    float         m_1cc;                // +0x1CC extent length
    CVec4         m_1d0;                // +0x1D0 upper extents
    CVec4         m_1e0;                // +0x1E0 lower extents
    float         m_1f0;                // +0x1F0 mass
    float         pad1f4;
    float         m_1f8;                // +0x1F8
    char          pad1fc[8];
    CMatrix      *m_204;                // +0x204 the matrix the object follows
    CHull        *m_208;                // +0x208 its hull (the table at +0x2C0)
    char          m_20c;                // +0x20C
    char          pad20d[0x220 - 0x20D];
    CMatrix       m_220;                // +0x220
    CVec4         m_260;                // +0x260 offset of the centre
    char          pad270[0x2B0 - 0x270];
    CBindCar     *m_2b0;                // +0x2B0
    float         m_2b4;                // +0x2B4
    short         m_2b8;                // +0x2B8 part
    char          m_2ba;                // +0x2BA kind
    unsigned char m_2bb;                // +0x2BB
    char          pad2bc[4];
    CRumbleTable  m_2c0;                // +0x2C0
    char          m_4d0;                // +0x4D0
    char          pad4d1[0x4E0 - 0x4D1];
};
typedef char CheckSize_BindObj[sizeof(CBindObj) == 0x4E0 ? 1 : -1];

static __forceinline CVec4 BoxSum(const CVec4 &a, const CVec4 &b)
{
    CVec4 r;
    r.v = _mm_add_ps(a.v, b.v);
    return r;
}

template <class T> static __forceinline void InitBoxHull(T *o)
{
    CRumbleTable *b = &o->m_2c0;
    b->m_4 = (char *)b + 0x40;
    b->m_0 = (char *)b + 0x1C;
    b->m_8 = (char *)b + 0x100;
    b->m_c = (char *)b + 0x180;
    b->m_10 = (char *)b + 0x1A4;
    ((CHull *)b)->MakeBox(*(const CHullVec *)&o->m_1e0, *(const CHullVec *)&o->m_1d0);
}

// 0x001069C0: part=EAX, car=ECX, obj=ESI, kind on the stack, ret 4.
bool __stdcall BindMgrObj(struct CCarObject *car, int part, char kind, struct CMgrObj *obj)
{
    CBindObj *bound = (CBindObj *)obj;
    CBindCar *owner = (CBindCar *)car;
    Func_109270((CRumbleSlot *)bound);
    bound->m_2b0 = owner;
    bound->m_2b8 = (short)part;
    bound->m_2ba = kind;
    bound->m_2b4 = 0.0f;
    bound->m_2bb = 0xFF;
    bound->m_4d0 = 0;
    if (kind == 0) {
        bound->m_204 = owner->m_cc8[part];
        float radius = owner->m_870[part].m_00;
        bound->m_20c = 1;
        bound->m_208 = (CHull *)&bound->m_2c0;
        bound->m_1cc = radius;
        ((CHullVec *)&bound->m_1e0)->Set(-0.1f, 0.0f - radius, 0.0f - radius);
        ((CHullVec *)&bound->m_1d0)->Set(g_k3A69C4, radius, radius);
        InitBoxHull(bound);
        bound->m_260 = CVec4(_mm_setzero_ps());
        bound->m_1f8 = 0.7f;
    } else if (kind == 1) {
        bound->m_204 = &owner->m_damage->m_180[part];
        bound->m_20c = 1;
        bound->m_208 = (CHull *)&bound->m_2c0;
        const CVec4 *srcBox = (const CVec4 *)(owner->m_def->m_40 + (part + 0x75) * 32);
        CVec4 *ext = &bound->m_1d0;
        ext[0] = srcBox[0];
        ext[1] = srcBox[1];
        InitBoxHull(bound);
        bound->m_1cc = bound->m_1d0.Length();
        bound->m_260 = BoxSum(bound->m_1e0, bound->m_1d0) * 0.5f;
        int axisFlag = owner->m_def->m_40[bound->m_2b8 + 0xADC];
        if (axisFlag == 0) {
            bound->m_260.y = 0.0f;
        } else if (axisFlag == 1) {
            bound->m_260.x = 0.0f;
        } else if (axisFlag == 2) {
            bound->m_260.z = 0.0f;
            bound->m_260.y = 0.0f;
        }
    } else if (kind == 2) {
        CBindPartRec *rec = &owner->m_damage->m_1024->m_8[part];
        bound->m_220 = rec->m_10;
        bound->m_204 = &bound->m_220;
        bound->m_20c = 1;
        bound->m_208 = (CHull *)&bound->m_2c0;
        const CVec4 *srcBox = (const CVec4 *)(owner->m_def->m_40 + (rec->m_0c + 0x7B) * 32);
        CVec4 *ext = &bound->m_1d0;
        ext[0] = srcBox[0];
        ext[1] = srcBox[1];
        InitBoxHull(bound);
        bound->m_1cc = bound->m_1d0.Length();
    }
    bound->m_1f0 = 260.0f;
    ((CVehicle *)bound)->Func_109BB0();
    return true;
}
