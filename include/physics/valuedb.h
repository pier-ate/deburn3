// The ValueDB tuning registry (docs/research/subsystems.md section 5). The registry lives at
// [0x4A1E94]+0x10 inside the game object (0x4A71A0+0x83F0); game code registers globals and
// struct members with it and reads them directly afterwards. Names are placeholders.
//
// MERGE ITEM: this belongs in include/core/valuedb.h (used by score, AI, sound, camera, rumble,
// vehicle physics); it lives here because wave 2 agents may only create headers in their own
// subsystems.
#ifndef PHYSICS_VALUEDB_H
#define PHYSICS_VALUEDB_H

enum EValueType
{
    VALUE_FREE   = 0,
    VALUE_INT    = 1,
    VALUE_FLOAT  = 2,
    VALUE_BOOL   = 3,
    VALUE_VECTOR = 5
};

enum { VALUEFLAG_RANGE = 1 };

struct CValueEntry                      // 32 bytes
{
    void          *var;                 // +0x00
    float          max;                 // +0x04
    float          min;                 // +0x08
    const char    *name;                // +0x0C
    const char    *group;               // +0x10
    const char    *cfg;                 // +0x14
    unsigned       hash;                // +0x18
    unsigned char  count;               // +0x1C (0/1 scalar, >1 array)
    unsigned char  flags;               // +0x1D
    unsigned char  type;                // +0x1E (EValueType; 0 = free slot)
    unsigned char  pad;
};

// Vtable 0x3A9FA4.
class CValueRegistry
{
public:
    virtual void Notify(CValueEntry *e);                // 0x249B0 (no-op in retail)
    virtual void Remove(CValueEntry *e);                // 0x1AEFD0
    virtual void Apply(CValueEntry *e);                 // 0x1AF040
    virtual bool IsFileEnabled(const char *cfg);        // 0x1AF180

    // 0x1AEDB0: this in EDI, cfg in EBX, the rest on the stack (ret 0xC).
    CValueEntry *Register(const char *cfg, const char *name, const char *group, int flags);
    // 0x1AEF80: the live entry for a variable, or 0 (this in EDI, var on the stack, ret 4).
    CValueEntry *Find(void *var);

    int          m_cursor;              // +0x04
    int          m_count;               // +0x08
    CValueEntry *m_entries;             // +0x0C
    int          m_capacity;            // +0x10 (1736)
};

struct CValueDB
{
    char           m_pad00[0x10];
    CValueRegistry m_registry;          // +0x10
};

extern CValueDB *g_valueDB;             // 0x004A1E94 (= g_raceObj+0x83E0)

// Drops the registration of a variable (the unregister functions are runs of this).
inline void UnregisterValue(void *var)
{
    CValueRegistry *r = &g_valueDB->m_registry;
    CValueEntry *e = r->Find(var);
    if (e)
        r->Remove(e);
}

#endif
