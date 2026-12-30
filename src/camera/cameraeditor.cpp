// Loading the camera moves (.kfs) of the intro, the aftermath and the replay, and the names that the developers' camera editor used. That
// it is a file behind cameratuning.cpp shows in the order of their texts (0x3AF4DC-0x3AF5D3).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/inobject.h"
#include <xmmintrin.h>
#include "core/rdataconst.h"
#include "audio/sound3d.h"
#include "camera/cameratuning.h"
#include "camera/pathcamera.h"
#include "camera/orbitcamera.h"
#include "camera/followcamera.h"
#include "camera/roadsidecamera.h"
#include "race/flowrecord.h"
#include "world/trafficsystem.h"
#include "traffic/trafficcar.h"
#include "render/viewrender.h"
#include "core/maths.h"
#include "core/byval.h"                 // Get
#include "core/conv.h"
#include "score/scoregate.h"           // CMoveSegment::RecipExtent
#include <string.h>
#include "core/valuedb.h"
#include "cg1/cgsid.h"
#include "vehicle/vehiclesim.h"
#include "game/b3game.h"
#include "ai/aiavoidance.h"
#include "ai/airoad.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"
#include "game/racers.h"
#include "input/options.h"
#include "vehicle/surfacetypes.h"
#include <stdio.h>

int FindCrashEventIndex(CgsID id);         // 0x00157720 (include/assets/progressiondata.h)
#define g_tourEvent IN_OBJECT(g_eventRequest, 0x140, CgsID *)  // 0x00463C30 (include/frontend/online/lobbypage.h)

float g_camDeadZoneSide = 0.2f;                              // 0x003F7228
float g_camDeadZoneUp = 0.3f;                               // 0x003F722C
// Names for the camera editor of the developers, which the retail game does not have: nothing reads them.
const char *g_camShotKindNames[3] = { "Static", "Rig Position", "Rig Orientation" }; // 0x003F7230
const char *g_camBlendNames[4] = { "Cut", "Linear", "Smooth In/Out", "Catmull" }; // 0x003F723C
const char *g_camFreezeNames[3] = { "Normal", "World Freeze", "World Unfreeze" }; // 0x003F724C
const char *g_camRecordNames[3] = { "Normal", "Recording Start", "Recording End" }; // 0x003F7258
const char *g_camSequenceNames[4] = { "Replay", "Intro", "Video", "Aftermath" }; // 0x003F7264
const char *g_camKeyFrameFile = "KeyFrames.dat";         // 0x003F7274

// An entry in the directory at the start of a .kfs file: the camera move that belongs to an event, where it lies and its size.
struct CKfsRec { CgsID id; int size; int offset; };

// The work of the loader's current state. Must stay an inline helper.
static __forceinline int KfsRunState(CB3CameraEditor *ld, void *buf, int mode)
{
    char path[64];
    char name[16];
    switch (ld->m_state) {
    case KFSSTATE_OPEN: {
        if (mode == KFS_INTRO)
            memcpy(path, "Data\\Intro.kfs", 15);
        else if (mode == KFS_AFTER)
            memcpy(path, "Data\\After.kfs", 15);
        else
            memcpy(path, "Data\\Replay.kfs", 16);
        ld->m_file = g_fileDevice->OpenFile(path, FILEOPEN_READ | FILEOPEN_ASYNC);
        ld->m_state = KFSSTATE_READ_DIRECTORY;
        break;
    }
    case KFSSTATE_READ_DIRECTORY:
        if (!ld->m_file) {
            ld->m_state = KFSSTATE_OPEN;
            return KFS_NONE;
        }
        ld->m_file->Read(buf, 0x800);
        ld->m_state = KFSSTATE_FIND;
        break;
    case KFSSTATE_FIND: {
        const CKfsRec *rec = (const CKfsRec *)((int *)buf + 2);
        int count = ((const int *)rec)[-2];     // the record count stands in the 8 bytes in front of the records
        CgsID id;                               // the crash event by its number, another event, or the track
        if (mode == KFS_AFTER) {
            sprintf(name, "%012d", FindCrashEventIndex(g_tourEvent) + 1);
            id = CgsIDFromString(name);
        } else if (mode == KFS_INTRO) {
            id = g_tourEvent;
        } else {
            id = *(CgsID *)&g_raceState.trackIdLo;
        }
        bool found = false;
        int i;
        for (i = 0; i < count; i++) {
            if (id == rec[i].id) {
                found = true;
                break;
            }
        }
        if (!found) {
            memset(buf, 0, 0x800);
            ld->m_file->Close();
            ld->m_file = 0;
            ld->m_state = KFSSTATE_OPEN;
            return KFS_NONE;
        }
        // ONLY-MATCHING: equal arms, for the choice of registers; no test is left in the code
        ld->m_file->Seek(i < count ? rec[i].offset : rec[i].offset, 1);
        ld->m_size = rec[i].size;
        ld->m_state = KFSSTATE_READ_CLIP;
        return KFS_WORKING;
    }
    case KFSSTATE_READ_CLIP:
        ld->m_file->Read(buf, ld->m_size);
        ld->m_state = KFSSTATE_CLOSE;
        break;
    case KFSSTATE_CLOSE:
        ld->m_file->Close();
        ld->m_file = 0;
        ld->m_state = KFSSTATE_OPEN;
        return KFS_LOADED;
    }
    return KFS_WORKING;
}

// FUNCTION: 0x00161de0
// One step of the loading of a camera move, a call per frame: opens the file, reads its 0x800-byte directory into buf, finds the
// record that belongs to the event or the track, and reads the clip over the directory.
int __stdcall KfsLoadStep(CB3CameraEditor *ld, void *buf, int mode)
{
    CONV_STACK_ASM(ld);
    if (ld->m_file) {
        switch (ld->m_file->Poll()) {
        case FILESTATE_ERROR:
            ld->m_state = KFSSTATE_OPEN;
            return KFS_NONE;
        case FILESTATE_CLOSED:
        case FILESTATE_BUSY:
            return KFS_WORKING;
        }
    }
    return KfsRunState(ld, buf, mode);
}
#include "core/vec4init.h"
