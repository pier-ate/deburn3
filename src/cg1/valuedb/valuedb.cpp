// The registry of tuning values (ValueDB): registering a variable by name, looking it up and filling the variables from
// the disc's vdb.xml.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include <stdio.h>
#include <string.h>
#include "core/valuedb.h"
#include "cg1/hddfile.h"
CValueDB *g_valueDB = 0;                                 // 0x004A1E94 (game/gameobj.cpp sets it)

// Data of files whose code is gone; they stood between world/entitymgr and cg1/fs/filedevice. The PS2 version has g_appCallback as
// CGtPerfMon::mfpDisplayCallback. Nothing in the game touches the memory without a name.
int g_unknown4A1E98[3] = { 0 };                          // 0x004A1E98
char g_unknown499D28[0x120];                             // 0x00499D28
int g_499E48;                                            // 0x00499E48 only cleared, by CB3Game::Init
void (__cdecl *g_appCallback)(const char *, float, float, float, bool); // 0x00499E4C (app/appstate.cpp sets it to DebugReadout; nothing reads it)
char g_unknown499E50[0x228C];                            // 0x00499E50
int g_valueDBCrcTable[256] = {                           // 0x003F7700 (must not be const)
    0, 1996959894, -301047508, -1727442502, 124634137, 1886057615, -379345611, -1637575261, 249268274, 2044508324,
    -522852066, -1747789432, 162941995, 2125561021, -407360249, -1866523247, 498536548, 1789927666, -205950648,
    -2067906082, 450548861, 1843258603, -187386543, -2083289657, 325883990, 1684777152, -43845254, -1973040660,
    335633487, 1661365465, -99664541, -1928851979, 997073096, 1281953886, -715111964, -1570279054, 1006888145,
    1258607687, -770865667, -1526024853, 901097722, 1119000684, -608450090, -1396901568, 853044451, 1172266101,
    -589951537, -1412350631, 651767980, 1373503546, -925412992, -1076862698, 565507253, 1454621731, -809855591,
    -1195530993, 671266974, 1594198024, -972236366, -1324619484, 795835527, 1483230225, -1050600021, -1234817731,
    1994146192, 31158534, -1731059524, -271249366, 1907459465, 112637215, -1614814043, -390540237, 2013776290,
    251722036, -1777751922, -519137256, 2137656763, 141376813, -1855689577, -429695999, 1802195444, 476864866,
    -2056965928, -228458418, 1812370925, 453092731, -2113342271, -183516073, 1706088902, 314042704, -1950435094,
    -54949764, 1658658271, 366619977, -1932296973, -69972891, 1303535960, 984961486, -1547960204, -725929758,
    1256170817, 1037604311, -1529756563, -740887301, 1131014506, 879679996, -1385723834, -631195440, 1141124467,
    855842277, -1442165665, -586318647, 1342533948, 654459306, -1106571248, -921952122, 1466479909, 544179635,
    -1184443383, -832445281, 1591671054, 702138776, -1328506846, -942167884, 1504918807, 783551873, -1212326853,
    -1061524307, -306674912, -1698712650, 62317068, 1957810842, -355121351, -1647151185, 81470997, 1943803523,
    -480048366, -1805370492, 225274430, 2053790376, -468791541, -1828061283, 167816743, 2097651377, -267414716,
    -2029476910, 503444072, 1762050814, -144550051, -2140837941, 426522225, 1852507879, -19653770, -1982649376,
    282753626, 1742555852, -105259153, -1900089351, 397917763, 1622183637, -690576408, -1580100738, 953729732,
    1340076626, -776247311, -1497606297, 1068828381, 1219638859, -670225446, -1358292148, 906185462, 1090812512,
    -547295293, -1469587627, 829329135, 1181335161, -882789492, -1134132454, 628085408, 1382605366, -871598187,
    -1156888829, 570562233, 1426400815, -977650754, -1296233688, 733239954, 1555261956, -1026031705, -1244606671,
    752459403, 1541320221, -1687895376, -328994266, 1969922972, 40735498, -1677130071, -351390145, 1913087877, 83908371,
    -1782625662, -491226604, 2075208622, 213261112, -1831694693, -438977011, 2094854071, 198958881, -2032938284,
    -237706686, 1759359992, 534414190, -2118248755, -155638181, 1873836001, 414664567, -2012718362, -15766928,
    1711684554, 285281116, -1889165569, -127750551, 1634467795, 376229701, -1609899400, -686959890, 1308918612,
    956543938, -1486412191, -799009033, 1231636301, 1047427035, -1362007478, -640263460, 1088359270, 936918000,
    -1447252397, -558129467, 1202900863, 817233897, -1111625188, -893730166, 1404277552, 615818150, -1160759803,
    -841546093, 1423857449, 601450431, -1285129682, -1000256840, 1567103746, 711928724, -1274298825, -1022587231,
    1510334235, 755167117,
};


// FUNCTION: 0x001aed70
// Ring search for a free slot, starting at the cursor. It never ends when all VALUEDB_CAPACITY slots are taken.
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
// Registers a tuning value: `var` gets its value from Data/vdb.xml, where it stands under the names of `cfg`, `group` and `name`, and
// keeps its own if there is none. The entry is dropped at once when IsFileEnabled says no.
// The order of the parameters must stay: with it the callers load flags before name, as the game does
// (rumbletuning 0x1F7C0, aituning 0x16AFD0).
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
// The key: CRC of name + group + "/" + cfg path; no "/" of its own when the group ends with one.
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
// Gives a registered variable the value from the disc, if the disc has one for its key.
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

// Not in the game's code, and what it did is not known: the game has the text "\n" at 0x3B12BC, in front of "GtCommVa%04d" (0x3B12C0,
// Register above), so a function of this file behind Register had it, or an early one of valuedb/cgsid. The linker dropped the function; the text
// stayed because D3D's debug output reads the same one (0x357155). This stands in for that function.
void ValueDBEndLine(char *line)
{
    strcat(line, "\n");
}
