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

// The three per-owner lock/buffer slots (g_memoryManager.m_menuStaticTrack, g_memoryManager.m_splitStaticTrack, g_memoryManager.m_raceStaticTrack are their first words).
static inline CLock *BloomLock()
{
    return g_memoryManager.mode == MEMMODE_FRONT_END ? &g_memoryManager.m_menuStaticTrack
         : g_memoryManager.mode == MEMMODE_SPLIT_SCREEN ? &g_memoryManager.m_splitStaticTrack
         : &g_memoryManager.m_raceStaticTrack;
}

// FUNCTION: 0x0019ae10
// Loads the track's fixed part, one step a frame: registers the bloom settings, claims the owner's buffer,
// streams "<track>static.dat" and relocates it. Returns true when the state is settled.
bool __stdcall PrepareStaticTrack(CB3StaticTrack *staticTrack)
{
    char trimmed[20];
    char path[256];
    switch (staticTrack->m_state) {
    case LOADSTEP_BEGIN:
    case LOADSTEP_RELEASED:
        if (staticTrack->m_loadId > 0 || staticTrack->m_loaded == true)
            return true;
        CgsIDToTrimmedString(*(CgsID *)&g_raceState.trackIdLo, trimmed);
        strcpy(g_cfgPath, g_cfgPathPrefix);
        strcat(g_cfgPath, trimmed);
        strcat(g_cfgPath, ".cfg");
        staticTrack->m_bloomThreshold = 0.75f;
        staticTrack->m_bloomIntensity = 1.0f;
        g_valueDB->m_registry.RegisterFloat("Threshold", "Bloom Parameters", &staticTrack->m_bloomThreshold, g_cfgPath, 0.0f, 1.0f, 0, 2);
        g_valueDB->m_registry.RegisterFloat("Intensity", "Bloom Parameters", &staticTrack->m_bloomIntensity, g_cfgPath, 0.0f, 1.0f, 0, 2);
        staticTrack->m_relocated = false;
        staticTrack->m_loaded = false;
        staticTrack->m_state = STATICSTEP_QUEUE;
        // fall through
    case STATICSTEP_QUEUE: {
        if (g_memoryManager.mode == MEMMODE_FRONT_END)
            staticTrack->m_data = g_memoryManager.m_menuStaticTrack.TryAcquire(g_memoryManager.mode);
        else if (g_memoryManager.mode == MEMMODE_SPLIT_SCREEN)
            staticTrack->m_data = g_memoryManager.m_splitStaticTrack.TryAcquire(g_memoryManager.mode);
        else
            staticTrack->m_data = g_memoryManager.m_raceStaticTrack.TryAcquire(g_memoryManager.mode);
        if (!staticTrack->m_data)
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
            size = g_memoryManager.m_splitStaticTrack.size;
        else
            size = g_memoryManager.m_raceStaticTrack.size;
        staticTrack->m_loadId = g_loadQueue.Load(path, &staticTrack->m_loaded, (void *)staticTrack->m_data, size);
        staticTrack->m_state = STATICSTEP_WAIT;
        return false;
    }
    case STATICSTEP_WAIT:
        if (staticTrack->m_loaded) {
            staticTrack->m_state = STATICSTEP_RELOCATE;
            return false;
        }
        return false;
    case STATICSTEP_RELOCATE:
        staticTrack->m_loadId = 0;
        if (!staticTrack->m_relocated) {
            ((CStaticWorld *)staticTrack->m_data)->Relocate();
            staticTrack->m_relocated = true;
        }
        staticTrack->m_state = LOADSTEP_READY;
        return true;
    case LOADSTEP_READY: {
        // the head of the static world is also its set of animated textures
        for (int i = 0; i < ((CTexAnimSet *)staticTrack->m_data)->numActive; i++) {
            CTexAnim *anim = &((CTexAnimSet *)staticTrack->m_data)->anims[((CTexAnimSet *)staticTrack->m_data)->active[i]];
            anim->current = 0;
            anim->lastTime = 0.0f;
        }
        return true;
    }
    }
    return false;
}

// FUNCTION: 0x0019b110
void __stdcall ReleaseStaticTrack(CB3StaticTrack *staticTrack)
{
    if (staticTrack->m_loadId > 0) {
        g_loadQueue.Cancel(staticTrack->m_loadId);
        staticTrack->m_loadId = 0;
    }
    staticTrack->m_loaded = false;
    staticTrack->m_data = 0;
    if (g_memoryManager.mode == MEMMODE_FRONT_END)
        g_memoryManager.m_menuStaticTrack.busy = 2;
    else if (g_memoryManager.mode == MEMMODE_SPLIT_SCREEN)
        g_memoryManager.m_splitStaticTrack.busy = 2;
    else
        g_memoryManager.m_raceStaticTrack.busy = 2;
    UnregisterValue(&staticTrack->m_bloomThreshold);
    UnregisterValue(&staticTrack->m_bloomIntensity);
    staticTrack->m_state = LOADSTEP_RELEASED;
}
