// Stand-ins and data for RaiseGoalCounter (0x7B4D0) in src/frontend/screens/awarddebug.cpp.
#include "frontend/flowviews.h"
#include "game/savegame.h"
#include "gamemodes/racestats.h"
#include "profile/calculateddata.h"

static void (*volatile g_gdClob)();
SProfileRecord *g_profile;
extern const int g_goalTypes[20];
extern const int g_goalTargets[20];
const int g_goalTypes[20] = { 0, 1, 10, 6, 11, 12, 13, 2, 3 };
const int g_goalTargets[20] = { 2, 1, 1, 5, 1, 1, 1, 1, 2 };
SProfileUnlocks g_profileCopyB;
void *volatile g_gdEscape[] = { &g_profile, &g_profileCopyB };
// 0x1BE60 ApplyProfile: record=EAX.
static SProfileRecord *volatile g_gdRec;
void ApplyProfile(SProfileRecord *record)
{
    g_gdRec = record;
    g_gdClob();
}

// ---- BuildItems (0x7B320): data and the non-LTCG / LTCG callees.
#include "cg1/wstring.h"
#include "common/conv.h"
#include "common/pin.h"
extern const int g_takedownTargetTextIds[];
extern const int g_signatureShortTextIds[];
const int g_takedownTargetTextIds[] = { 0xB3D, 0xB3E, 0xB3F, 0xB40 };
const int g_signatureShortTextIds[20] = {     // q18x: camera/tracklookup.cpp has it
    1688, 1690, 1692, 1694, 1696, 1698, 1700, 1702, 1704, 1706, 1708, 1710, 1712, 1714, 1716, 1718, 1720, 1722, 1724, 1726,
};
extern unsigned g_dnasError;
void *volatile g_gdEscape2[] = { &g_dnasError };
static void *volatile g_gdEsc[4];
static volatile int g_gdSz;
// 0x243816 _snprintf (CRT, outside LTCG): pointers escape, writes the buffer.
extern "C" int __cdecl _snprintf(char *buf, unsigned int n, const char *fmt, ...)
{
    g_gdEsc[0] = buf;
    g_gdEsc[1] = (void *)fmt;
    buf[0] = fmt[0];
    buf[n - 1] = 0;
    return 0;
}
PIN_FUNC(_snprintf);
// 0x1B2EA0 WStrNCat: dst=EAX, src=ECX, size on the stack.
UTF16 *WStrNCat(UTF16 *dst, int size, const UTF16 *src)
{
    CONV_STACK(size);
    g_gdEsc[2] = (void *)src;
    g_gdEsc[3] = dst;
    dst[0] = 1;
    g_gdSz = size;
    g_gdClob();
    return (UTF16 *)g_gdEsc[2];
}
