// ValueDB tuning registry (config/tu_split.csv tu 519): registration, lookup and the vdb.xml image.
#include <stdio.h>
#include <string.h>
#include "core/valuedb.h"
#include "cg1/hddfile.h"

// FUNCTION: 0x001aed70
// Ring search for a free slot, starting at the cursor.
int CValueRegistry::FindFreeSlot()
{
    int i = m_cursor;
    while (m_entries[i].type != VALUE_FREE) {
        if (++i >= m_capacity)
            i = 0;
    }
    m_cursor = i;
    return i;
}

// FUNCTION: 0x001aedb0
CValueEntry *CValueRegistry::Register(const char *name, const char *group, const char *cfg, int flags)
{
    char tag[16];
    unsigned hash = ValueDBMakeKey(name, group, cfg);
    int slot = FindFreeSlot();
    sprintf(tag, "GtCommVa%04d", slot);     // GtComm tweak-tool variable name (unused in retail)

    CValueEntry *e = &m_entries[slot];
    e->name  = name;
    e->group = group;
    e->cfg   = cfg;
    e->hash  = hash;
    e->flags = (unsigned char)flags;
    m_count++;
    return e;
}

// FUNCTION: 0x001aee20
// Declared (name, group, var, cfg, min, max, count, flags): the registers are the same as in any
// other order (flags EAX, group ECX, name EDX), but with this order the callers load flags before
// name, as the game does (rumbletuning 0x1F7C0, aituning 0x16AFD0; wave3-gameplay.md).
void CValueRegistry::RegisterFloat(const char *name, const char *group, float *var, const char *cfg,
                                   float min, float max, unsigned char count, int flags)
{
    CValueEntry *e = Register(name, group, cfg, flags);
    e->var   = var;
    e->type  = VALUE_FLOAT;
    e->count = count;
    e->min   = min;
    e->max   = max;
    if (max != 0.0f || min != 0.0f)
        e->flags |= VALUEFLAG_RANGE;
    Apply(e);
    if (IsFileEnabled(cfg) == true) {
        Notify(e);
    } else {
        e->type = VALUE_FREE;
        m_count--;
    }
}

// FUNCTION: 0x001aeeb0
// The key: CRC of name + group + "/" + cfg path.
unsigned ValueDBMakeKey(const char *name, const char *group, const char *cfg)
{
    char buf[512];
    strcpy(buf, name);
    strcat(buf, group);
    if (buf[strlen(buf) - 1] != '/')
        strcat(buf, "/");
    strcat(buf, cfg);
    return ValueDBCrc(buf, strlen(buf));
}

// FUNCTION: 0x001aef80
CValueEntry *CValueRegistry::Find(void *var)
{
    int count = m_count;
    int i = 0;
    for (int live = 0; live < count; i++) {
        if (i >= m_capacity)
            break;
        CValueEntry *e = &m_entries[i];
        if (e->type != VALUE_FREE) {
            if (e->var == var)
                return &m_entries[i];
            live++;
        }
    }
    return 0;
}

// FUNCTION: 0x001aefd0
void CValueRegistry::Remove(CValueEntry *e)
{
    e->type = VALUE_FREE;
    m_count--;
}

// FUNCTION: 0x001aefe0
CValueRec *CValueRegistry::FindValue(int hash)
{
    int lo = -1;
    int hi = m_numValues;
    while (hi - lo > 1) {
        int mid = (lo + hi) / 2;
        CValueRec *r = &m_values[mid];
        if (r->hash == hash)
            return r;
        if (r->hash > hash)
            hi = mid;
        else
            lo = mid;
    }
    return 0;
}

// FUNCTION: 0x001af040
void CValueRegistry::Apply(CValueEntry *e)
{
    CValueRec *r = FindValue(e->hash);
    if (r == 0)
        return;
    if (e->count > 1) {
        memcpy(e->var, &m_image[r->value], e->count * 4);
        return;
    }
    switch (e->type) {
    case VALUE_INT:
    case VALUE_FLOAT:
        *(int *)e->var = r->value;
        break;
    case VALUE_BOOL:
        *(bool *)e->var = r->value != 0;
        break;
    case VALUE_VECTOR:
        *(CVec4 *)e->var = *(const CVec4 *)&m_image[r->value];
        break;
    }
}

// FUNCTION: 0x001af0f0
// After loading the image: point the tables into it and re-apply every live registration.
void CValueRegistry::ReapplyAll()
{
    CValueImageHeader *header = (CValueImageHeader *)m_image;
    m_numValues = ((CValueImageHeader *)m_image)->m_numValues;
    m_values    = (CValueRec *)(header + 1);
    m_numFiles  = header->m_numFiles;
    m_files     = (CValueFileRec *)((char *)header + header->m_filesOffset);

    int count = m_count;
    int live = 0;
    for (int i = 0; live < count; i++) {
        if (i >= m_capacity)
            break;
        CValueEntry *e = &m_entryArray[i];
        if (e->type != VALUE_FREE) {
            Apply(e);
            if (!IsFileEnabled(e->cfg)) {
                e->type = VALUE_FREE;
                m_count--;
            }
            live++;
        }
    }
}

// FUNCTION: 0x001af180
// A cfg file absent from the image is enabled.
bool CValueRegistry::IsFileEnabled(const char *cfg)
{
    int hash = ValueDBCrc(cfg, strlen(cfg));
    int lo = -1;
    int hi = m_numFiles;
    while (hi - lo > 1) {
        int mid = (lo + hi) / 2;
        if (m_files[mid].hash == hash)
            return m_files[mid].present ? true : false;
        if (m_files[mid].hash > hash)
            hi = mid;
        else
            lo = mid;
    }
    return true;
}

// FUNCTION: 0x001af200
bool CValueDB::Load(CFileDevice *device, const char *path)
{
    IFile *file = device->OpenFile(path, FILEOPEN_READ);
    if (file == 0)
        return false;
    file->Read(m_registry.m_image, ((DWORD)((CFile *)file)->m_size + 0x7FF) & ~0x7FF);
    m_registry.ReapplyAll();
    file->Close();
    return true;
}

// FUNCTION: 0x001af250
int ValueDBCrc(const char *buf, int len)
{
    int crc = -1;
    for (; len > 0; len--) {
        crc = (crc >> 8) ^ g_valueDBCrcTable[(crc & 0xFF) ^ *buf];
        buf++;
    }
    return crc;
}
