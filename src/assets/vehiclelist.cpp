// Vehicle and track list queries (config/tu_split.csv tu 424, 0x1572C0-0x1575A0).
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
#include <string.h>
#include "assets/idlist.h"
#include "cg1/cgsid.h"
#include "assets/vehicledb.h"
#include "frontend/randomunlock.h"

// ---- assets_006.cpp before the merge (tools/filemerge.py) ----
// Five sub-tables carved out of one vehicle data block (0x157190, called on owner+0x220 at
// 0x12EB61). Placeholder names.
struct CVehicleTables
{
    char *t0;                           // +0x00 -> +0x01C
    char *t1;                           // +0x04 -> +0x0A0
    char *t2;                           // +0x08 -> +0x320
    char *t3;                           // +0x0C -> +0x480
    char *t4;                           // +0x10 -> +0x4F8
    char  data[0x4F8 - 0x14];

    void Init();
};

// FUNCTION: 0x00157190
void CVehicleTables::Init()
{
    t1 = &data[0xA0 - 0x14];
    t0 = &data[0x1C - 0x14];
    t2 = &data[0x320 - 0x14];
    t3 = &data[0x480 - 0x14];
    t4 = &data[0x4F8 - 0x14];
}

// FUNCTION: 0x001571c0
bool CIdList::Contains(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return true;
    }
    return false;
}

// FUNCTION: 0x00157210
// "pveh/" + the class (first four characters) + "/" + the rest of the name.
void CIdList::GetVehiclePath(char *out, CgsID id)
{
    char name[16];
    strcpy(out, "pveh/");
    CgsIDToString(id, name);
    for (int i = 4; i < CGSID_MAX_CHARS; i++) {
        if (name[i] == ' ') {
            name[i] = 0;
            break;
        }
    }
    strncat(out, name, 4);
    strcat(out, "/");
    strcat(out, name + 4);
}
// ---- end of it ----

// FUNCTION: 0x001572c0
int CIdList::IndexOf(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return i;
    }
    return 0;
}

// FUNCTION: 0x00157300
// The vehicle class is the first four characters of the vehicle's ID.
int GetVehicleClass(CgsID id)
{
    char name[16];
    CgsIDToString(id, name);
    // b3x: 0x157321..0x157425 call 0x244BB1 = _strnicmp (the harness masks it; strncmp is 0x2439B0)
    if (_strnicmp(name, "COMP", 4) == 0)
        return VCLASS_COMP;
    if (_strnicmp(name, "MSCL", 4) == 0)
        return VCLASS_MSCL;
    if (_strnicmp(name, "CUPE", 4) == 0)
        return VCLASS_CUPE;
    if (_strnicmp(name, "SPRT", 4) == 0)
        return VCLASS_SPRT;
    if (_strnicmp(name, "SUPR", 4) == 0)
        return VCLASS_SUPR;
    if (_strnicmp(name, "HSPC", 4) == 0)
        return VCLASS_HSPC;
    if (_strnicmp(name, "HEVY", 4) == 0)
        return VCLASS_HEVY;
    if (_strnicmp(name, "TRAF", 4) == 0)
        return VCLASS_TRAF;
    if (_strnicmp(name, "TSPC", 4) == 0)
        return VCLASS_TSPC;
    return VCLASS_NONE;
}

// FUNCTION: 0x00157440
// The n-th (0-based) vehicle of a class, or 0.
CgsID CIdList::GetNthOfClass(int cls, int n)
{
    for (int i = 0; i < count; i++) {
        CgsID id = ids[i];
        if (GetVehicleClass(id) == cls) {
            if (n == 0)
                return id;
            n--;
        }
    }
    return 0;
}

// FUNCTION: 0x001574a0
int CIdList::CountOfClass(int cls)
{
    int n = 0;
    for (int i = 0; i < count; i++) {
        CgsID id = ids[i];
        if (GetVehicleClass(id) == cls)
            n++;
    }
    return n;
}

// FUNCTION: 0x001574f0
// "tracks/" + region + "/" + track + "_" + variant + "/", from an ID like "US_C1_V1".
void CIdList::GetTrackPath(char *out, CgsID id)
{
    char name[16];
    strcpy(out, "tracks/");
    CgsIDToString(id, name);
    strncat(out, name, 2);
    strcat(out, "/");
    strncat(out, name + 3, 2);
    strcat(out, "_");
    strncat(out, name + 6, 2);
    strcat(out, "/");
}

// ---- assets_007.cpp before the merge (tools/filemerge.py) ----
// FUNCTION: 0x001575a0
// IDs that are not in the list count as enabled.
bool CIdList::IsEnabled(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return enabled[i] != 0;
    }
    return true;
}

// FUNCTION: 0x001575f0
int CIdList::Find(CgsID id)
{
    for (int i = 0; i < count; i++) {
        if (ids[i] == id)
            return i;
    }
    return -1;
}

// FUNCTION: 0x00157630
// The region is the first letter of a track ID: "AS...", "EU...", "US...".
int CIdList::GetRegion(CgsID id)
{
    char name[16];
    CgsIDToString(id, name);
    switch (name[0]) {
    case 'A':
        return REGION_AS;
    case 'E':
        return REGION_EU;
    case 'U':
        return REGION_US;
    }
    return REGION_NONE;
}

// ---- assets_008.cpp before the merge (tools/filemerge.py) ----
// FUNCTION: 0x00157680
// Start-up consistency check of the player-vehicle group (group 1). The results only fed
// asserts, which are compiled out of the retail build; the loops remain.
void CheckVehicleDb()
{
    CVehicleGroup *groups = g_vehicleDb->groups;
    for (int i = 0; i < kNumVehicleIds; i++) {
        int n = i;
        for (int c = 0; c < groups[1].numClasses; c++) {
            if (n < groups[1].classes[c].numVehicles)
                break;
            n -= groups[1].classes[c].numVehicles;
        }
    }
    CVehicleGroup *g1 = &groups[1];
    for (int c = 0; c < g1->numClasses; c++) {
        CVehicleClass *cls = &g1->classes[c];
        for (int v = 0; v < cls->numVehicles; v++) {
            CgsID id = cls->vehicles[v].info->id;
            for (const CgsID *p = g_vehicleIds; (int)p < (int)(g_vehicleIds + kNumVehicleIds); p++)
                if (*p == id)
                    break;
        }
    }
}

// FUNCTION: 0x00157720
// A plain function in the game, not the out-of-line copy of an inline: its callers know which
// registers it leaves alone (0xE1CA0 keeps XMM0 across the call; f40a). The two lookups that
// expand the search use VehicleIdIndex (assets/vehicledb.h). The loop is written out here:
// `return VehicleIdIndex(id)` is expanded only in a small harness program, the whole-program link
// calls it (inliner budget).
int FindVehicleIndex(CgsID id)
{
    for (int i = 0; i < kNumVehicleIds; i++)
        if (g_vehicleIds[i] == id)
            return i;
    return -1;
}

// FUNCTION: 0x00157760
CVehicle *FindVehicle(int index)
{
    for (int g = 0; g < g_vehicleDb->numGroups; g++) {
        CVehicleGroup *group = &g_vehicleDb->groups[g];
        for (int c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            for (int v = 0; v < cls->numVehicles; v++) {
                CVehicle *veh = &cls->vehicles[v];
                CgsID id = veh->info->id;
                if (VehicleIdIndex(id) == index)
                    return veh;
            }
        }
    }
    return 0;
}

// (q22x) assets_009.cpp before the merge: it reads g_vehicleIds, which this file owns (row 416).
// FUNCTION: 0x00157850
CVehicleClass *FindVehicleClass(int index)
{
    for (int g = 0; g < g_vehicleDb->numGroups; g++) {
        CVehicleGroup *group = &g_vehicleDb->groups[g];
        for (int c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            for (int v = 0; v < cls->numVehicles; v++) {
                CgsID id = cls->vehicles[v].info->id;
                if (VehicleIdIndex(id) == index)
                    return cls;
            }
        }
    }
    return 0;
}

// ---- assets_010.cpp before the merge (tools/filemerge.py) ----
// 0x0039D870: the vehicle ids by save/unlock slot. Defined nowhere before esc682, so every reader was
// unresolved in the whole-program link. The values come from the XBE through tools/gentables.py.
extern const CgsID g_vehicleIds[kNumVehicleIds] = {
#include "vehicleids.inc"
};
// The rest of the file's own constants, in the game's order (row 416 of config/xcu/header_profiles.csv; q7x).
extern const int g_vehicleRegion[kNumVehicleIds] = {     // 0x0039DB90 region of each vehicle, 1 US, 2 EU, 3 AS; no reader found
#include "vehicleregion.inc"
};
extern const signed char g_rankTable[20] = {             // 0x0039DD20
    0, 1, 1, 2, 2, 3, 4, 5, 5, 6, 6, 7, 7, 8, 9, 10, 10, 11, 11, 12,
};
extern const CgsID g_courseIds[10] = {                   // 0x0039DD38 the crash courses, grouped by region
    0xC4BD58A3E8C00000ui64, 0xC4BD58579D800000ui64, 0xC4BD587DC3200000ui64, 0x67E5FE341D800000ui64,
    0x67E5FE5A43200000ui64, 0x67E5FE8068C00000ui64, 0x67E5FEA68E600000ui64, 0x5053061BE8C00000ui64,
    0x505305CF9D800000ui64, 0x505305F5C3200000ui64,
};
extern const int g_courseVehicles[10] = {                // 0x0039DD88 ten numbers with the sum 100, vehicles per course?; no reader found
    9, 10, 11, 11, 9, 10, 10, 11, 11, 8,
};
#ifndef FRONTEND_C_VT_003AB4D0_H                         // a harness that includes this file and the picker's header has no use for the paths
#include "assets/uipaths.h"
extern SPickList2 g_uiPaths419A20[46];
SPickList2 g_uiPaths419A20[46] = {                       // 0x00419A20 paths on the navigation screen; no reader found
#include "uipathlist.inc"
};
extern SPickList5 g_fe_419B90[kNumVehicleIds];
SPickList5 g_fe_419B90[kNumVehicleIds] = {               // 0x00419B90 the marker's path to each vehicle (frontend/widgets/C_vt_003AB4D0.cpp)
#include "vehiclepaths.inc"
};
#endif
// (q33x) Two objects of the vehicle picker (read in C_vt_003AB4D0.cpp only) that the game has among this file's constants.
#include "core/vec2.h"
CVec2 g_fe4131C0(144.0f, 108.0f);                        // 0x004131C0 the unit an entry is scaled with
CVec2 g_fe4131C8[4] = {                                  // 0x004131C8 the panel's place per picker kind
    CVec2(120.0f, 180.0f), CVec2(290.0f, 180.0f), CVec2(120.0f, 310.0f), CVec2(290.0f, 310.0f),
};

// m56x: the three helpers below name the buffer through a pointer, as IsRegionAvailable 0x158920 does (h5f). It makes no code, but for the callers
// LTCG then counts these functions as possible writers of any memory: 0xD8530 reads its region again after IsOnCourse, and 0x1E5C0's
// `flag` is a value of its own in front of 0x1E3D0, which reaches IsInRegion (whole-program link: 158 and 8 with a plain array).

// Course ID of an entry: "RR_CC" from characters 6-9 of its name.
static __forceinline CgsID CourseOf(int entry)
{
    char buf[16];
    char *name = buf;
    char course[12];
    CgsIDToString(g_vehicleIds[entry], name);
    course[0] = name[6];
    course[1] = name[7];
    course[2] = '_';
    course[3] = name[8];
    course[4] = name[9];
    course[5] = 0;
    return CgsIDFromString(course);
}

// FUNCTION: 0x00157940
// Other modules call this copy (entry=EAX); GetCourseStatus below expands IsInRegionB, its twin
// with each case as an `if` (esc331: the game branches straight to the loop's continue).
// Returns char, not bool: a bool return zero-extends (xor eax,eax before sete) here.
char IsInRegion(int entry, int region)
{
    char buf[16];
    char *name = buf;
    CgsIDToString(g_vehicleIds[entry], name);
    switch (region) {
    case REGION_US:
        return name[6] == 'U';
    case REGION_EU:
        return name[6] == 'E';
    case REGION_AS:
        return name[6] == 'A';
    }
    return false;
}

// FUNCTION: 0x001579a0
// Whether the entry runs on course `course` of the region (courses are numbered across
// regions: AS 4-6, US 6-8, EU 8-11).
bool IsOnCourse(int region, int entry, int course)
{
    int start, first;
    switch (region) {
    case REGION_US:
        start = 0;
        first = 6;
        break;
    case REGION_EU:
        start = 3;
        first = 8;
        break;
    case REGION_AS:
        start = 7;
        first = 4;
        break;
    }
    CgsID id = CourseOf(entry);
    if (id == g_courseIds[start - first + course])
        return true;
    return false;
}

// FUNCTION: 0x00157a60
// The course number of an entry within its region, or -1.
int GetCourse(int region, int entry)
{
    int start, first, count;
    switch (region) {
    case REGION_US:
        start = 0;
        first = 6;
        count = 3;
        break;
    case REGION_EU:
        start = 3;
        first = 8;
        count = 4;
        break;
    case REGION_AS:
        start = 7;
        first = 4;
        count = 3;
        break;
    }
    CgsID id = CourseOf(entry);
    for (int i = 0; i < count; i++) {
        if (id == g_courseIds[start + i])
            return i + first;
    }
    return -1;
}

struct SProfileRecord;

// IsInRegion's inline twin in GetCourseStatus (an `if` per case: no shared sete tail; cases in AS, EU, US
// order, g9).
static __forceinline bool IsInRegionB(int entry, int region)
{
    char buf[16];
    char *name = buf;
    CgsIDToString(g_vehicleIds[entry], name);
    switch (region) {
    case REGION_AS:
        if (name[6] == 'A')
            return true;
        break;
    case REGION_EU:
        if (name[6] == 'E')
            return true;
        break;
    case REGION_US:
        if (name[6] == 'U')
            return true;
        break;
    }
    return false;
}

// Placeholder: the profile's per-entry completion counts (signed bytes at +0x3CF).
// The int-returning form with its own guard, as assets_011's EventResult (esc376).
static __forceinline int CompletedCount(SProfileRecord *profile, int entry)
{
    if (entry == -1)
        return 3;
    return ((signed char *)profile)[0x3CF + entry];
}

int  Func_1E050();                                              // 0x0001E050 (profile_001)
bool __stdcall Func_1E2B0(SProfileRecord *profile, int entry, int x); // 0x0001E2B0 (profile_001)

// FUNCTION: 0x00157b40 GetCourseStatus
// g9: MATCH (37 -> 0) with three changes that only work together: the int-returning CompletedCount with its own
// guard (esc376, as assets_011's EventResult: the game's `movsx eax,..; test eax,eax; jg`), the sibling
// GetRegionCourseStatus's parameter order (region, course, profile) (alone it changed nothing, with the accessor
// profile takes EBX and region is reloaded from its slot every iteration), and IsInRegionB's cases written
// AS, EU, US (the game's `cmp 'A'; je; jmp`: in US, EU, AS order the AS test jumps into the US case's jne).
// Earlier note (formerly not matching: the original keeps profile in EBX (caller sets ebx; not a declared register param) and region/course on the stack ([+4],[+8]); ours homes region in EBX and the inlined IsInRegion bool tail-merges into sete/test where the game branches on the switch. tried: CONV_STACK on region / course / both (both and region-only 100, course-only 77 = kept), a named region copy and a profile copy (77 each), nested IsInRegion guard (77); esc265: every test as its own nested if (ddc's shape), no CONV_STACK, Func_1E2B0's result in a local: 77 -> 40 (ddc's 36 tests `status != 2` before the Func_1E2B0 result: not the game's logic, which sets 2 whenever 0x1E2B0 is true (0x157BE7), not ported); an int local for the +0x3CF byte (for the game's movsx) also 40, reverted; suspect: the switch in IsInRegion is branch-tested in the game but tail-merged here; best score 40. esc331: the IsInRegionB twin (each case an `if ... return true; break;`) branches like the game: 40 -> 37 (the shared IsInRegion body in that form breaks the out-of-line 0x157940: 39). Left: register-param choice only: LTCG gives region EBX (ours) where the game gives profile EBX and reloads region from [esp+0x2c] each iteration; declaration order (region, course, profile) with the driver updated 37 (no effect = body cause, esc224), CONV_STACK region+course 62 (region still cached in EBX), int local for the +0x3CF byte 37. Class: param-register tie. f9c (37 holds, no source form tried): the conv line reports SAME (regs[ebx]) but EBX is profile in the game and region in ours; the game's `movsx eax, byte [esi+ebx+0x3cf]; test eax,eax; jg` (ours `mov cl; test cl,cl`) says the completed byte is used as an int. tools/variants.py cannot build this TU (the scratch copy does not find the relative `vehicleids.inc` include))
// Status of a course over the entries that run on it: 0 none, 1 some open, 2 one complete,
// 4 all done (placeholder reading).
int GetCourseStatus(int region, int course, SProfileRecord *profile)
{
    int status = 0;
    int x = Func_1E050();
    for (int i = 0; i < kNumUnlockables; i++) {
        if (IsInRegionB(i, region)) {
            if (IsOnCourse(region, i, course)) {
                if (!IsLocked(i)) {
                    if (!(CompletedCount(profile, i) > 0)) {
                        bool open = Func_1E2B0(profile, i, x);
                        if (open) {
                            status = 2;
                        } else if (status != 2) {
                            status = 1;
                        }
                    } else {
                        if (status == 0) {
                            status = 4;
                        }
                    }
                }
            }
        }
    }
    return status;
}
