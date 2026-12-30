// Skid marks: strips of up to 16 points laid behind the wheels, drawn as immediate-mode triangle
// strips through the D3D push buffer (src/render/skids.cpp).
//
// The manager is CB3EffectsManager::skidMgr (fx/effectsmanager.h, +0x3A370), whose Construct 0x17E8A0, PrepareEffectsManager 0x17EE00,
// EndUpdate 0x17F290 and Render 0x17F770 set it up, empty it for a race, update it and draw it. FxWheelEffect 0x1807C0 (effectsmanager.cpp)
// lays the points. Each skid owns one 16-point slot in each of two point buffers;
// after drawing, every skid swaps its two slot pointers and the whole live buffer is copied over
// the other (the GPU may still read the one just drawn).
#ifndef RENDER_SKIDS_H
#define RENDER_SKIDS_H

#include "world/entitymgr.h"

#include "core/vec4.h"
#include "core/matrix.h"

enum
{
    SKID_MAX_POINTS = 16,
    SKID_MAX_SKIDS  = 128,
    SKID_NUM_TYPES  = 5,
};

// How a trail on the road or on a wall is mixed with what is behind it (CSkidType::blend, CScrapeType::blend).
enum EMarkBlend
{
    MARKBLEND_ALPHA    = 1,
    MARKBLEND_ADD      = 2,
    MARKBLEND_SUBTRACT = 3
};

// The skid types that are used, the index of g_skidTypes. Nothing asks for 0, and 4 is empty.
enum ESkidKind
{
    SKIDKIND_ROAD = 1,                  // the usual mark
    SKIDKIND_DIRT = 2,
    SKIDKIND_SNOW = 3
};

// One skid type (table at 0x003E7BC8, 0x50 bytes each, all named "fxskid").
struct CSkidType
{
    char  texName[0x20];        // +0x00
    int   blend;                // +0x20: EMarkBlend
    float width;                // +0x24: width when new, metres
    float endWidth;             // +0x28: width when faded
    float colour[4];            // +0x2C: when new, 0-255. The last is alpha; the other three are always the same grey
    float endColour[4];         // +0x3C: when faded
    float fadeTime;             // +0x4C: seconds from the last point until the skid is freed
};

extern CSkidType g_skidTypes[SKID_NUM_TYPES];       // 0x003E7BC8

// One point (0x20 bytes): position, and the strip's sideways direction with the time the point was
// laid in w.
struct __declspec(align(16)) CSkidPoint
{
    CVec4 pos;                  // +0x00
    CVec4 side;                 // +0x10 (w = time)
};

// d.xyz = s.xyz, leaving d.w.
inline void CopyXYZ(CVec4 &d, const CVec4 &s)
{
    d.x = s.x;
    d.y = s.y;
    d.z = s.z;
}

enum
{
    SKID_CONTINUED = 0x02,      // the first point was copied from a full skid
};

// One skid (0x14 bytes): the strip that one tyre leaves on the road. A strip that is full goes on in a new one.
struct CSkid
{
    float            time;          // +0x00: time of the last point (-1 when new)
    const CSkidType *type;          // +0x04
    CSkidPoint      *points;        // +0x08: this frame's slot
    CSkidPoint      *backPoints;    // +0x0C: the other buffer's slot
    char             numPoints;     // +0x10
    char             typeIndex;     // +0x11 (-1 when free)
    unsigned char    flags;         // +0x12 (SKID_*)

    // 0x3B430: this in ESI, pos in ECX, mat in EAX, normal on the stack (ret 4).
    bool AddPoint(const CVec4 &pos, const CMatrix *mat, const CVec4 &normal);
};

// The live skids of one type (0x208 bytes).
struct CSkidList
{
    CSkid *skids[SKID_MAX_SKIDS];   // +0x000
    int    count;                   // +0x200
    int    max;                     // +0x204

    void Add(CSkid *s) { skids[count] = s; count++; }
    // Removes entry i, moving the last entry into its place.
    void RemoveAt(int i)
    {
        if (i == count - 1) {
            skids[i] = 0;
        } else {
            skids[i] = skids[count - 1];
            skids[count - 1] = 0;
        }
        count--;
    }
};

// A stack of free skids (pointer to the storage, count).
struct CSkidStack
{
    CSkid **items;
    int     count;
    int     max;

    bool   IsEmpty() const { return count == 0; }
    void   Push(CSkid *s) { items[count] = s; count++; }
    CSkid *Pop() { count--; return items[count]; }
};

struct CSkidTrail;

// All skid marks on the track. The points exist twice: the game writes one half while the other is being drawn.
struct CSkidMgr
{
    CSkidPoint  points[2][SKID_MAX_SKIDS][SKID_MAX_POINTS];   // +0x00000
    CSkid       skids[SKID_MAX_SKIDS];                        // +0x20000
    CSkidStack  free;                                         // +0x20A00
    CSkid      *freeItems[SKID_MAX_SKIDS];                    // +0x20A0C: the storage of `free`
    CSkidList   lists[SKID_NUM_TYPES];                        // +0x20C0C
    int         buffer;                                       // +0x21634: which half of points is live
    int         m_prepareStage;                                      // +0x21638

    void  CopyPoint(CSkidPoint *dst, int to, const CSkidPoint *src, int from);  // 0x3B0B0
    bool  Init();                                   // 0x3B0E0 (this in EDX)
    void  Update();                                 // 0x3B180 (this in EDI)
    CSkid *Alloc(int type);                         // 0x3B240 (this in ECX, type in EDX)
    // 0x3B350: trail in EDI, type in EDX, this and the rest on the stack (ret 0x10).
    void  AddPoint(CSkidTrail *trail, int type, const CVec4 &pos, const CVec4 &normal, const CMatrix *mat);
    void  Render();                                 // 0x3B2B0 (this on the stack, ret 4)
};

// Per-wheel skid state: CWheelRec::m_skidTrail and what follows it (vehicle/carfields.h).
struct CSkidTrail
{
    char   _pad00[0x10];
    CSkid *skid;                    // +0x10: the skid being laid
    float  time;                    // +0x14: when the last point was added (-1: none)

};

void BeginSkids();                                                  // 0x3B6B0
void EndSkids();                                                    // 0x3B920
void DrawSkids(const CSkidType *type, CSkid **skids, int count, int typeIndex);    // 0x3BA10 (type in EDI)

// The world clock, g_frameTime / g_worldTime: include/world/entitymgr.h (members of the world object at 0x0060EA00).

#endif
