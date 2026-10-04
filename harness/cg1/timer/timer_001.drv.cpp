// Harness driver for src/cg1/timer/timer_001.cpp.
#include <xtl.h>
#include "cg1/raceclock.h"
#include "common/pin.h"

int   g_frameCount;
float g_frameStep;
int   g_sink;

// XAPI (non-LTCG library code): plain WINAPI, pinned, clobbering the scratch registers.
static void (*volatile g_xapi)(int);
extern "C" {
DWORD WINAPI XGetLanguage() { g_xapi(1); return g_sink; }
DWORD WINAPI XGetGameRegion() { g_xapi(2); return g_sink + 1; }
BOOL WINAPI SystemTimeToFileTime(const SYSTEMTIME *st, LPFILETIME ft) { g_xapi(3); ft->dwLowDateTime = st->wYear; return TRUE; }
BOOL WINAPI FileTimeToLocalFileTime(const FILETIME *ft, LPFILETIME local) { g_xapi(4); *local = *ft; return TRUE; }
BOOL WINAPI FileTimeToSystemTime(const FILETIME *ft, LPSYSTEMTIME st) { g_xapi(5); st->wYear = (WORD)ft->dwLowDateTime; return TRUE; }
}
PIN_FUNC(XGetLanguage);
PIN_FUNC(XGetGameRegion);
PIN_FUNC(SystemTimeToFileTime);
PIN_FUNC(FileTimeToLocalFileTime);
PIN_FUNC(FileTimeToSystemTime);

typedef bool (CRaceClock::*ClockFn)();
PIN_METHOD(CRaceClock, Init, ClockFn);

struct CGhostStub { CRaceClock m_clock; char m_pad[0x100]; int m_state; };
struct CRaceStub { char m_pad[0x7040]; CRaceClock m_clock; };
static void (*volatile g_fp)();

// 0x1AA156: `mov ecx, ebp; call` (the ghost car, after a virtual call).
extern "C" __declspec(dllexport) void HarnessInit(CGhostStub *ghost)
{
    g_fp();
    ghost->m_clock.Init();
    ghost->m_state = 0;
}

// 0x165F0: bump the frame counters, then `lea ecx, [ebp + 0x7040]; call`.
extern "C" __declspec(dllexport) void HarnessUpdate(CRaceStub *race)
{
    g_frameCount++;
    race->m_clock.Update();
    g_fp();
    race->m_clock.Update();
}

// 0xD2020: `push seconds; lea esi, [esp + N]; call FromSeconds; call ToLocalTime`.
extern "C" __declspec(dllexport) int HarnessDate(const unsigned *seconds)
{
    CDateTime date;
    date.FromSeconds(*seconds);
    date.ToLocalTime();
    return date.m_year + date.m_month + date.m_day + date.m_hour + date.m_minute + date.m_second;
}

// 0x207CB / 0x77534.
extern "C" __declspec(dllexport) void HarnessLanguage(int *out)
{
    *out = GetGameLanguage();
}
