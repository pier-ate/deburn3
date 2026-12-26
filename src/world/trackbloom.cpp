// Track bloom record helpers (config/tu_split.csv 0x19AE10-0x19B1B0).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/loadqueue.h"
#include "frontend/screenload.h"
#include "core/valuedb.h"
#include "app/racetask.h"
#include "world/trackbloom.h"
#include "world/staticworld.h"
#include "assets/idlist.h"
#include "game/locks.h"
#include "game/racers.h"
#include "game/raceobj.h"               // g_race.trackList
#include "cg1/cgsid.h"
#include <string.h>
#include "gamemodes/statustable_aae48.h"

// Config path prefix (char *, 0x003F762C) and the config path buffer (0x004A1E30), placeholder names.
extern const char *g_cfgPathPrefix;
extern char g_cfgPath[100];

// The three per-owner lock/buffer slots (g_statusTable.m_rec934, g_statusTable.m_rec494, g_statusTable.m_rec174 are their first words).
static inline CLock *BloomLock()
{
    return g_statusTable.mode == 0 ? &g_statusTable.m_rec934 : g_statusTable.mode == 2 ? &g_statusTable.m_rec494 : &g_statusTable.m_rec174;
}

// FUNCTION: 0x0019ae10
// (history: was NONMATCHING; matches with real CLock-sized lock slots and the real CStaticWorld::Relocate in the harness (dds1); the game pushes ESI lazily (only around the inlined strcat/copy, at +0x8C, pop at +0x141) while mine pushes ESI at entry; frame size and trimmed[20] now match; tried: trimmed 16/20/24, size hoisted vs in block, path before trimmed, TryAcquire per arm (kept, 73->56), size via one CLock local (113), Load per arm (78), int owner local (56), ternary, CgsID cast; suspect: ESI shrink-wrap of the copy loop; best score 56)
// Per-frame state machine of the track bloom: registers the settings, claims the owner's buffer,
// streams "<track>static.dat" and relocates it. Returns true when the state is settled.
bool __stdcall UpdateTrackBloom(CTrackBloom *bloom)
{
    char trimmed[20];
    char path[256];
    switch (bloom->m_state) {
    case 1:
    case 0x18:
        if (bloom->m_loadId > 0 || bloom->m_00 == true)
            return true;
        CgsIDToTrimmedString(*(CgsID *)&g_raceState.f0c, trimmed);
        strcpy(g_cfgPath, g_cfgPathPrefix);
        strcat(g_cfgPath, trimmed);
        strcat(g_cfgPath, ".cfg");
        bloom->m_value0 = 0.75f;
        bloom->m_value1 = 1.0f;
        g_valueDB->m_registry.RegisterFloat("Threshold", "Bloom Parameters", &bloom->m_value0, g_cfgPath, 0.0f, 1.0f, 0, 2);
        g_valueDB->m_registry.RegisterFloat("Intensity", "Bloom Parameters", &bloom->m_value1, g_cfgPath, 0.0f, 1.0f, 0, 2);
        bloom->pad01[0] = 0;
        bloom->m_00 = false;
        bloom->m_state = 2;
        // fall through
    case 2: {
        if (g_statusTable.mode == 0)
            bloom->m_04 = g_statusTable.m_rec934.TryAcquire(g_statusTable.mode);
        else if (g_statusTable.mode == 2)
            bloom->m_04 = g_statusTable.m_rec494.TryAcquire(g_statusTable.mode);
        else
            bloom->m_04 = g_statusTable.m_rec174.TryAcquire(g_statusTable.mode);
        if (!bloom->m_04)
            return false;
        if ((g_raceState.f10 | g_raceState.f0c) == 0)
            g_game.trackList.GetTrackPath(path, 0xC4BD5916359D4000ui64);
        else
            g_game.trackList.GetTrackPath(path, g_game.trackList.ids[g_game.trackList.Find(*(CgsID *)&g_raceState.f0c)]);
        strcat(path, "static.dat");
        int size;
        if (g_statusTable.mode == 0)
            size = g_statusTable.m_rec934.size;
        else if (g_statusTable.mode == 2)
            size = g_statusTable.m_rec494.size;
        else
            size = g_statusTable.m_rec174.size;
        bloom->m_loadId = g_loadQueue.Load(path, &bloom->m_00, (void *)bloom->m_04, size);
        bloom->m_state = 3;
        return false;
    }
    case 3:
        if (bloom->m_00) {
            bloom->m_state = 0x16;
            return false;
        }
        return false;
    case 0x16:
        bloom->m_loadId = 0;
        if (!bloom->pad01[0]) {
            ((CStaticWorld *)bloom->m_04)->Relocate();
            bloom->pad01[0] = 1;
        }
        bloom->m_state = 0x17;
        return true;
    case 0x17: {
        for (int i = 0; i < ((CStaticWorld *)bloom->m_04)->pad0E; i++) {
            char *inst = (char *)((CStaticWorld *)bloom->m_04)->instances + ((short *)((CStaticWorld *)bloom->m_04)->data10)[i] * 0x28;
            inst[0x10] = 0;
            *(float *)(inst + 0x1C) = 0.0f;
        }
        return true;
    }
    }
    return false;
}

// FUNCTION: 0x0019b110
void __stdcall ResetTrackBloom(CTrackBloom *bloom)
{
    if (bloom->m_loadId > 0) {
        g_loadQueue.Cancel(bloom->m_loadId);
        bloom->m_loadId = 0;
    }
    bloom->m_00 = false;
    bloom->m_04 = 0;
    if (g_statusTable.mode == 0)
        g_statusTable.m_rec934.busy = 2;
    else if (g_statusTable.mode == 2)
        g_statusTable.m_rec494.busy = 2;
    else
        g_statusTable.m_rec174.busy = 2;
    UnregisterValue(&bloom->m_value0);
    UnregisterValue(&bloom->m_value1);
    bloom->m_state = 0x18;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
const char *g_cfgPathPrefix = "../export/ValueDB/TrackBloom/"; // 0x003F762C
char g_cfgPath[100] = { 0 };                             // 0x004A1E30
// ==== end of data ====
