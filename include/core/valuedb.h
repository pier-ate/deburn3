// The ValueDB tuning registry (src/cg1/valuedb/valuedb.cpp; docs/research/subsystems.md section 5): numbers that the
// designers could change. Game code (score, AI, sound, camera, rumble, vehicle physics) registers globals and
// struct members under a name; their values then come from the disc's Data/vdb.xml, and the code reads its variables
// directly. The registry lies inside the game object (0x4A71A0+0x83F0) at [0x4A1E94]+0x10. Names are ours.
#ifndef CORE_VALUEDB_H
#define CORE_VALUEDB_H

#include "core/vec4.h"

class CFileDevice;                      // include/cg1/hddfile.h

enum EValueType
{
    VALUE_FREE   = 0,
    VALUE_INT    = 1,
    VALUE_FLOAT  = 2,
    VALUE_BOOL   = 3,
    VALUE_4      = 4,       // ignored by Apply
    VALUE_VECTOR = 5
};

enum { VALUEFLAG_RANGE = 1 };
enum { VALUEDB_CAPACITY = 1736 };

// A registered variable. The game only reads the variable itself; the entry is there to find its value on the disc, and in the
// developers' version probably to change it while the game ran.
struct CValueEntry                      // 32 bytes
{
    void          *var;                 // +0x00
    float          max;                 // +0x04
    float          min;                 // +0x08
    const char    *name;                // +0x0C
    const char    *group;               // +0x10
    const char    *cfg;                 // +0x14
    unsigned       hash;                // +0x18
    unsigned char  count;               // +0x1C (0/1 scalar, >1 array of dwords)
    unsigned char  flags;               // +0x1D
    unsigned char  type;                // +0x1E (EValueType; 0 = free slot)
    unsigned char  pad;
};

// vdb.xml records: values are sorted by hash; scalars hold the value itself, arrays and vectors an
// offset into the image. Files are sorted by hash of the cfg path.
struct CValueRec { int value; int hash; };
// Whether the variables of a .cfg file stay registered; they do for a file that has no such record.
struct CValueFileRec { int present; int hash; };

// The head of Data/vdb.xml, which is a binary file in spite of its name.
struct CValueImageHeader
{
    int m_pad00;
    int m_numValues;                    // +0x04
    int m_pad08;
    int m_numFiles;                     // +0x0C
    int m_filesOffset;                  // +0x10
    // +0x14: CValueRec values[m_numValues]
};

// The list of all registered variables, and the values from the disc. A variable gets its value in the moment it is registered.
// Vtable 0x3A9FA4.
class CValueRegistry
{
public:
    virtual void Notify(CValueEntry *) {}               // 0x249B0 (no-op in retail)
    virtual void Remove(CValueEntry *e);                // 0x1AEFD0
    virtual void Apply(CValueEntry *e);                 // 0x1AF040
    virtual bool IsFileEnabled(const char *cfg);        // 0x1AF180

    int          FindFreeSlot();                        // 0x1AED70 (this=ECX)
    // 0x1AEDB0: this in EDI, cfg in EBX, the rest on the stack (ret 0xC).
    CValueEntry *Register(const char *name, const char *group, const char *cfg, int flags);
    // 0x1AEE20. The order of the parameters must stay: callers work out flags before name.
    void         RegisterFloat(const char *name, const char *group, float *var, const char *cfg,
                               float min, float max, unsigned char count, int flags);
    CValueEntry *Find(void *var);                       // 0x1AEF80 (this=EDI, ret 4)
    CValueRec   *FindValue(int hash);                   // 0x1AEFE0 (this=EAX, ret 4)
    void         ReapplyAll();                          // 0x1AF0F0 (this=ESI)

    int               m_cursor;         // +0x04
    int               m_count;          // +0x08
    CValueEntry      *m_entries;        // +0x0C (= m_entryArray)
    int               m_capacity;       // +0x10 (1736)
    char              m_pad14[0xC14 - 0x14];
    int               m_c14;            // +0xC14 this and the next two are cleared by CB3Game::Init; no reader known
    int               m_c18;            // +0xC18
    bool              m_c1c;            // +0xC1C
    char              m_padC1D[3];
    CValueEntry       m_entryArray[VALUEDB_CAPACITY];   // +0xC20
    int               m_numValues;      // +0xE520
    CValueRec        *m_values;         // +0xE524
    int               m_numFiles;       // +0xE528
    CValueFileRec    *m_files;          // +0xE52C
    unsigned char     m_image[1];       // +0xE530 raw Data/vdb.xml
};

// The registry with the loading of its file. There is one, inside g_game, reached through g_valueDB.
struct CValueDB
{
    // 0x1AF200: path=EAX, device=ECX, this=EBX.
    bool Load(CFileDevice *device, const char *path);

    char           m_pad00[0x10];
    CValueRegistry m_registry;          // +0x10
};

extern CValueDB *g_valueDB;             // 0x004A1E94 (a standalone global: below g_game 0x4A71A0, not inside it)

unsigned ValueDBMakeKey(const char *name, const char *group, const char *cfg);  // 0x1AEEB0 (name=EAX)
int      ValueDBCrc(const char *buf, int len);                                // 0x1AF250 (buf=ECX, len=EDX)

extern int g_valueDBCrcTable[256];          // 0x003F7700

// Drops the registration of a variable (the unregister functions are runs of this). Must be __forceinline: the
// game has no separate copy.
__forceinline void UnregisterValue(void *var)
{
    CValueRegistry *r = &g_valueDB->m_registry;
    CValueEntry *e = r->Find(var);
    if (e)
        r->Remove(e);
}

#endif
