// Event/course lookups by region (config/tu_split.csv tu 428, 0x157940-0x157C20).
//
// The entries of g_vehicleIds (0x39D870) are named like "1G0000USC3V1": characters 6-7 are the
// region (US, EU, AS) and 8-9 the course; "US" + "_" + "C3" is the course ID, found in the
// per-region course table at 0x39DD38 (US_C3 US_C1 US_C2, EU_C1..EU_C4, AS_C3 AS_C1 AS_C2).
#include "assets/idlist.h"
#include "assets/vehicledb.h"
#include "cg1/cgsid.h"
#include "frontend/randomunlock.h"

// 0x0039D870: the vehicle ids by save/unlock slot. Defined nowhere before esc682, so every reader was
// unresolved in the whole-program link. The values come from the XBE through tools/gentables.py.
extern const CgsID g_vehicleIds[kNumVehicleIds] = {
#include "vehicleids.inc"
};

extern const CgsID g_courseIds[10];     // 0x0039DD38, grouped by region

// Course ID of an entry: "RR_CC" from characters 6-9 of its name.
static __forceinline CgsID CourseOf(int entry)
{
    char name[16];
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
    char name[16];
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

// IsInRegion's inline twin in GetCourseStatus (an `if` per case: no shared sete tail).
static __forceinline bool IsInRegionB(int entry, int region)
{
    char name[16];
    CgsIDToString(g_vehicleIds[entry], name);
    switch (region) {
    case REGION_US:
        if (name[6] == 'U')
            return true;
        break;
    case REGION_EU:
        if (name[6] == 'E')
            return true;
        break;
    case REGION_AS:
        if (name[6] == 'A')
            return true;
        break;
    }
    return false;
}

// Placeholder: the profile's per-entry completion counts (signed bytes at +0x3CF).
static inline bool HasCompleted(SProfileRecord *profile, int entry)
{
    if (entry == -1)
        return true;
    if (((signed char *)profile)[0x3CF + entry] > 0)
        return true;
    return false;
}

int  Func_1E050();                                              // 0x0001E050 (profile_001)
bool __stdcall Func_1E2B0(SProfileRecord *profile, int entry, int x); // 0x0001E2B0 (profile_001)

// FUNCTION: 0x00157b40 GetCourseStatus (NONMATCHING allocation: the original keeps profile in EBX (caller sets ebx; not a declared register param) and region/course on the stack ([+4],[+8]); ours homes region in EBX and the inlined IsInRegion bool tail-merges into sete/test where the game branches on the switch. tried: CONV_STACK on region / course / both (both and region-only 100, course-only 77 = kept), a named region copy and a profile copy (77 each), nested IsInRegion guard (77); esc265: every test as its own nested if (ddc's shape), no CONV_STACK, Func_1E2B0's result in a local: 77 -> 40 (ddc's 36 tests `status != 2` before the Func_1E2B0 result: not the game's logic, which sets 2 whenever 0x1E2B0 is true (0x157BE7), not ported); an int local for the +0x3CF byte (for the game's movsx) also 40, reverted; suspect: the switch in IsInRegion is branch-tested in the game but tail-merged here; best score 40. esc331: the IsInRegionB twin (each case an `if ... return true; break;`) branches like the game: 40 -> 37 (the shared IsInRegion body in that form breaks the out-of-line 0x157940: 39). Left: register-param choice only: LTCG gives region EBX (ours) where the game gives profile EBX and reloads region from [esp+0x2c] each iteration; declaration order (region, course, profile) with the driver updated 37 (no effect = body cause, esc224), CONV_STACK region+course 62 (region still cached in EBX), int local for the +0x3CF byte 37. Class: param-register tie. f9c (37 holds, no source form tried): the conv line reports SAME (regs[ebx]) but EBX is profile in the game and region in ours; the game's `movsx eax, byte [esi+ebx+0x3cf]; test eax,eax; jg` (ours `mov cl; test cl,cl`) says the completed byte is used as an int. tools/variants.py cannot build this TU (the scratch copy does not find the relative `vehicleids.inc` include))
// Status of a course over the entries that run on it: 0 none, 1 some open, 2 one complete,
// 4 all done (placeholder reading).
int GetCourseStatus(SProfileRecord *profile, int region, int course)
{
    int status = 0;
    int x = Func_1E050();
    for (int i = 0; i < kNumUnlockables; i++) {
        if (IsInRegionB(i, region)) {
            if (IsOnCourse(region, i, course)) {
                if (!IsLocked(i)) {
                    if (!HasCompleted(profile, i)) {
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
