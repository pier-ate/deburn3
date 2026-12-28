// The track's fixed part ("<track>static.dat": the world that is not streamed) and its bloom settings: loading and release.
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
#include "world/statictrack.h"
#include "world/staticworld.h"
#include "world/texanim.h"
#include "assets/idlist.h"
#include "game/locks.h"
#include "game/racers.h"
#include "game/b3game.h"                // g_game.trackList
#include "cg1/cgsid.h"
#include <string.h>
#include "gamemodes/memorytable.h"

// The path of the track's bloom settings file. The two must stay in front of the code.
const char *g_cfgPathPrefix = "../export/ValueDB/TrackBloom/"; // 0x003F762C
char g_cfgPath[100] = { 0 };                             // 0x004A1E30

// The three per-owner lock/buffer slots (g_memoryManager.m_menuStaticTrack, g_memoryManager.m_crashStaticTrack, g_memoryManager.m_raceStaticTrack are their first words).
static inline CLock *BloomLock()
{
    return g_memoryManager.mode == MEMMODE_FRONT_END ? &g_memoryManager.m_menuStaticTrack
         : g_memoryManager.mode == MEMMODE_SPLIT_SCREEN ? &g_memoryManager.m_crashStaticTrack
         : &g_memoryManager.m_raceStaticTrack;
}

// FUNCTION: 0x0019ae10
// Loads the track's fixed part, one step a frame: registers the bloom settings, claims the owner's buffer,
// streams "<track>static.dat" and relocates it. Returns true when the state is settled.
bool __stdcall PrepareStaticTrack(CB3StaticTrack *bloom)
{
    char trimmed[20];
    char path[256];
    switch (bloom->m_state) {
    case LOADSTEP_BEGIN:
    case LOADSTEP_RELEASED:
        if (bloom->m_loadId > 0 || bloom->m_loaded == true)
            return true;
        CgsIDToTrimmedString(*(CgsID *)&g_raceState.trackIdLo, trimmed);
        strcpy(g_cfgPath, g_cfgPathPrefix);
        strcat(g_cfgPath, trimmed);
        strcat(g_cfgPath, ".cfg");
        bloom->m_bloomThreshold = 0.75f;
        bloom->m_bloomIntensity = 1.0f;
        g_valueDB->m_registry.RegisterFloat("Threshold", "Bloom Parameters", &bloom->m_bloomThreshold, g_cfgPath, 0.0f, 1.0f, 0, 2);
        g_valueDB->m_registry.RegisterFloat("Intensity", "Bloom Parameters", &bloom->m_bloomIntensity, g_cfgPath, 0.0f, 1.0f, 0, 2);
        bloom->pad01[0] = 0;
        bloom->m_loaded = false;
        bloom->m_state = STATICSTEP_QUEUE;
        // fall through
    case STATICSTEP_QUEUE: {
        if (g_memoryManager.mode == MEMMODE_FRONT_END)
            bloom->m_data = g_memoryManager.m_menuStaticTrack.TryAcquire(g_memoryManager.mode);
        else if (g_memoryManager.mode == MEMMODE_SPLIT_SCREEN)
            bloom->m_data = g_memoryManager.m_crashStaticTrack.TryAcquire(g_memoryManager.mode);
        else
            bloom->m_data = g_memoryManager.m_raceStaticTrack.TryAcquire(g_memoryManager.mode);
        if (!bloom->m_data)
            return false;
        if ((g_raceState.trackIdHi | g_raceState.trackIdLo) == 0)
            g_game.trackList.GetTrackPath(path, 0xC4BD5916359D4000ui64);
        else
            g_game.trackList.GetTrackPath(path, g_game.trackList.ids[g_game.trackList.Find(*(CgsID *)&g_raceState.trackIdLo)]);
        strcat(path, "static.dat");
        int size;
        if (g_memoryManager.mode == MEMMODE_FRONT_END)
            size = g_memoryManager.m_menuStaticTrack.size;
        else if (g_memoryManager.mode == MEMMODE_SPLIT_SCREEN)
            size = g_memoryManager.m_crashStaticTrack.size;
        else
            size = g_memoryManager.m_raceStaticTrack.size;
        bloom->m_loadId = g_loadQueue.Load(path, &bloom->m_loaded, (void *)bloom->m_data, size);
        bloom->m_state = STATICSTEP_WAIT;
        return false;
    }
    case STATICSTEP_WAIT:
        if (bloom->m_loaded) {
            bloom->m_state = STATICSTEP_RELOCATE;
            return false;
        }
        return false;
    case STATICSTEP_RELOCATE:
        bloom->m_loadId = 0;
        if (!bloom->pad01[0]) {
            ((CStaticWorld *)bloom->m_data)->Relocate();
            bloom->pad01[0] = 1;
        }
        bloom->m_state = LOADSTEP_READY;
        return true;
    case LOADSTEP_READY: {
        // the head of the static world is also its set of animated textures
        for (int i = 0; i < ((CTexAnimSet *)bloom->m_data)->numActive; i++) {
            CTexAnim *anim = &((CTexAnimSet *)bloom->m_data)->anims[((CTexAnimSet *)bloom->m_data)->active[i]];
            anim->current = 0;
            anim->lastTime = 0.0f;
        }
        return true;
    }
    }
    return false;
}

// FUNCTION: 0x0019b110
void __stdcall ReleaseStaticTrack(CB3StaticTrack *bloom)
{
    if (bloom->m_loadId > 0) {
        g_loadQueue.Cancel(bloom->m_loadId);
        bloom->m_loadId = 0;
    }
    bloom->m_loaded = false;
    bloom->m_data = 0;
    if (g_memoryManager.mode == MEMMODE_FRONT_END)
        g_memoryManager.m_menuStaticTrack.busy = 2;
    else if (g_memoryManager.mode == MEMMODE_SPLIT_SCREEN)
        g_memoryManager.m_crashStaticTrack.busy = 2;
    else
        g_memoryManager.m_raceStaticTrack.busy = 2;
    UnregisterValue(&bloom->m_bloomThreshold);
    UnregisterValue(&bloom->m_bloomIntensity);
    bloom->m_state = LOADSTEP_RELEASED;
}
