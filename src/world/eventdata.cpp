// The data of the event about to be played (CB3GameData): loads the start grid, checkpoints, pickups, ramps, traffic, road splines
// and track data from the track's file, one read per step, and keeps the pickups and checkpoints up to date.
#include "core/consts/barrier.h"
#include "core/consts/randomfloat.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/frametime.h"
#include "core/consts/fifty.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/screen.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "world/eventdata.h"
#include "core/rdataconst.h"
#include "game/memorymanager.h"
#include "game/racers.h"
#include "world/entitymgr.h"           // g_worldTime
#include "track/texdict.h"
#include "hud/hudwidget.h"
#include "ai/airoad.h"
#include "world/trafficsystem.h"
#include "world/trafficlight.h"
#include "camera/trackscene.h"
#include "camera/trackdata.h"
#include "game/memoryblock.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"
#include "vehicle/snapshotbuffer.h"
#include "gamemodes/memorymanagerxbox.h"

// The file's own constants, in the game's order.
const float krPickupFull      = 1.0f;
const float krPickupStep      = 0.12f;
const float krPickupSmallStep = 0.025f;
const float krPickupScale     = 1.0f;
const float krPickupShade     = 0.8f;
const float krPickupHalf      = 0.5f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants484(float r) { return r * krPickupFull + r * krPickupStep + r * krPickupSmallStep + r * krPickupScale + r * krPickupShade + r * krPickupHalf + r * krTwoPi + r * krHalfFrame; }


// Empties the marker of a start or finish line, as CLineMarker::Reset does in another order. (Nothing here is a timer.)
static inline void ClearLineMarker(CLineMarker *t)
{
    t->m_checkTexture = 0;
    t->m_place = 0;
    t->m_texture = 0;
    t->m_isFinish = false;
}

// ---- 0x0018B250 CB3GameData::Prepare: the load state machine ---------------------------------
// The start of the track's event file: which events it holds and where.
struct CEventIndex
{
    int     pad00[2];                   // +0x000 the same two numbers in every track's file (9 and 0x320178); nothing reads them
    __int64 ids[50];                    // +0x008 (CgsID)
    int     offsets[50];                // +0x198 of each event's CEventHeader
    int     count;                      // +0x260
    char    pad264[0x800 - 0x264];
};
typedef char CheckSize_CEventIndex[sizeof(CEventIndex) == 0x800 ? 1 : -1];
// Behind it in the file: what the single races and the multiplayer races of the track share, which have no such data of their own: the
// rivals for each class of the player's car (CB3GameData::m_rivalSet) and the traffic (by m_trafficSet, which is always 0).
struct CEventShared
{
    char profiles[9][0x390];            // +0x0000 per class, 0 to 5 used: as CEventHeader::profiles
    int  numProfiles[9];                // +0x2010
    int  trafficSize[3];                // +0x2034 per m_trafficSet
    int  trafficOffset[3];              // +0x2040
    char pad204C[0x2800 - 0x204C];
};
typedef char CheckSize_CEventShared[sizeof(CEventShared) == 0x2800 ? 1 : -1];

// 0x003F7344: the texture of each pickup kind.
const char *g_pickupNames[9] = {
    "pickup_boost", "pickup_score01", "pickup_score02", "pickup_score03", "pickup_multiplier_skull",
    "pickup_multiplierx2", "pickup_multiplierx4", "pickup_gamebreaker", "pickup_stealer",
};


#define g_numTrafficPaths IN_OBJECT(g_world, 0x12b760, int *)  // 0x0073A160 how many of g_trafficPaths there are

// Takes the next free slot for a pickup record. The three calls below must stay, not one call behind a joined test.
static __forceinline void AddSlot(CB3GameData *e, CB3CrashModePickupStruct *rec)
{
    CB3CrashPickup *s = &e->m_pickups[e->m_numPickups];
    s->m_rec = rec;
    s->m_taken = 0;
    s->m_justTaken = 0;
    s->m_takenBy = -1;
    s->m_texture = e->m_pickupTextures[rec->m_kind];
    e->m_numPickups++;
}

// FUNCTION: 0x0018b250 ?Prepare@CB3GameData@@
// One step of loading the event's data; true once everything is there (or nothing is to be loaded). The file starts with a table
// of event ids and offsets; the event's own header then gives the size and offset of each part. Each case waits until the read
// before it is done. With m_sharedTraffic the AI rivals' profiles (by m_rivalSet) and the traffic (by m_trafficSet) come from the shared table
// instead of the event's own.
// The last step hands out the grid, the checkpoint and finish markers, the pickups of this mode and the ramps.
bool CB3GameData::Prepare()
{
    CB3GameData *e = this;
    if (!e->m_trackSet || !e->m_eventSet)
        return true;
    switch (e->m_loadStep) {
    case LOADSTEP_BEGIN:
    case LOADSTEP_RELEASED:
        e->m_588 = false;
        e->m_index = 0;
        e->m_index = (CEventIndex *)(g_memoryManager.mode == MEMMODE_SPLIT_SCREEN ? g_memoryManager.m_splitEventData.TryAcquire(g_memoryManager.mode)
                                               : g_memoryManager.m_raceEventData.TryAcquire(g_memoryManager.mode));
        if (!e->m_index)
            return false;
        e->m_loadStep = EVENTSTEP_OPEN;
    case EVENTSTEP_OPEN:                // first the file's tables, then the event's header
        e->m_file = (CEventDataReader *)g_fileDevice->OpenFile(e->m_filePath, FILEOPEN_READ | FILEOPEN_ASYNC);
        if (!e->m_file)
            return false;
        e->m_loadStep = EVENTSTEP_READ_INDEX;
    case EVENTSTEP_READ_INDEX:
        if (!IsIdle())
            return false;
        e->m_file->Read(e->m_index, sizeof(CEventIndex));
        e->m_loadStep = EVENTSTEP_READ_SHARED;
    case EVENTSTEP_READ_SHARED:
        if (!IsIdle())
            return false;
        e->m_shared = (CEventShared *)(e->m_index + 1);
        e->m_file->Read(e->m_shared, sizeof(CEventShared));
        e->m_loadStep = EVENTSTEP_FIND_EVENT;
    case EVENTSTEP_FIND_EVENT:
        {
            if (!IsIdle())
                return false;
            const CEventIndex *tab = e->m_index;
            int offset = 0;
            // The count must stay read through e->m_index at each pass, and the ids compared as 64-bit numbers.
            for (int i = 0; i < e->m_index->count; i++) {
                if (tab->ids[i] == *(__int64 *)e->m_eventId) {
                    offset = tab->offsets[i];
                    break;
                }
            }
            e->m_header = (CEventHeader *)(e->m_shared + 1);
            e->m_file->Seek(offset, 0);
            e->m_loadStep = EVENTSTEP_READ_HEADER;
        }
    case EVENTSTEP_READ_HEADER:
        if (e->m_file->Poll() - 1 != 0)
            return false;
        e->m_file->Read(e->m_header, sizeof(CEventHeader));
        e->m_loadStep = EVENTSTEP_SEEK_PLACES;
    case EVENTSTEP_SEEK_PLACES:
        if (!IsIdle())
            return false;
        if (e->m_sharedTraffic) {
            g_trackDataTables[3] = (int)e->m_shared->profiles[e->m_rivalSet];
            g_trackDataTables[7] = e->m_shared->numProfiles[e->m_rivalSet];
        } else {
            g_trackDataTables[3] = (int)e->m_header;
            g_trackDataTables[7] = e->m_header->numProfiles;
        }
        e->m_places = (CEventPlaces *)(e->m_header + 1);
        {
            int off = e->m_header->dataOffset;
            e->m_file->Seek(off, 0);
        }
        e->m_loadStep = EVENTSTEP_READ_PLACES;
    case EVENTSTEP_READ_PLACES:         // the event's places (grid, markers, pickups, ramps)
        if (!IsIdle())
            return false;
        e->m_file->Read(e->m_places, e->m_header->dataSize);
        e->m_loadStep = EVENTSTEP_SEEK_TRAFFIC;
    case EVENTSTEP_SEEK_TRAFFIC:
        if (!IsIdle())
            return false;
        {
            CEventPlaces *d = e->m_places;
            *(int *)&d->m_pickups += (int)d;
            *(int *)&d->m_ramps += (int)d;
        }
        *(int *)&g_trafficSystem = e->m_header->dataSize + (int)e->m_places;
        // Here and in the next step each arm must keep its own whole call.
        if (e->m_sharedTraffic)
            e->m_file->Seek(e->m_shared->trafficOffset[e->m_trafficSet], 0);
        else
            e->m_file->Seek(e->m_header->trafficOffset, 0);
        e->m_loadStep = EVENTSTEP_READ_TRAFFIC;
    case EVENTSTEP_READ_TRAFFIC:
        if (!IsIdle())
            return false;
        if (e->m_sharedTraffic)
            e->m_file->Read((void *)*(int *)&g_trafficSystem, e->m_shared->trafficSize[e->m_trafficSet]);
        else
            e->m_file->Read((void *)*(int *)&g_trafficSystem, e->m_header->trafficSize);
        e->m_loadStep = EVENTSTEP_SEEK_SPLINES;
    case EVENTSTEP_SEEK_SPLINES:
        if (!IsIdle())
            return false;
        ((CTrackScene *)*(int *)&g_trafficSystem)->Relocate(*(int *)&g_trafficSystem);
        {
            char *end = (char *)*(int *)&g_trafficSystem;   // must stay a local, stored once below
            if (e->m_sharedTraffic)
                end += e->m_shared->trafficSize[e->m_trafficSet];
            else
                end += e->m_header->trafficSize;
            e->m_splines = (CTrackSplines *)end;
        }
        {
            int off = e->m_header->splinesOffset;
            e->m_file->Seek(off, 0);
        }
        e->m_loadStep = EVENTSTEP_READ_SPLINES;
    case EVENTSTEP_READ_SPLINES:        // the splines of the traffic's paths
        if (!IsIdle())
            return false;
        e->m_file->Read(e->m_splines, e->m_header->splinesSize);
        e->m_loadStep = EVENTSTEP_SEEK_ROAD;
    case EVENTSTEP_SEEK_ROAD:
        if (!IsIdle())
            return false;
        e->m_splines->Relocate((int)e->m_splines);
        for (int i = 0; i < e->m_splines->numRecs; i++)
            *(char **)&g_trafficPaths[i] = (char *)e->m_splines->recs + i * 0x14;
        g_numTrafficPaths = e->m_splines->numRecs;
        e->m_trackData = (CTrackData *)((char *)e->m_splines + e->m_header->splinesSize);
        {
            int off = e->m_header->trackOffset;
            e->m_file->Seek(off, 0);
        }
        e->m_loadStep = EVENTSTEP_READ_ROAD;
    case EVENTSTEP_READ_ROAD:           // the road segments that the computer drivers and the race positions use
        if (!IsIdle())
            return false;
        e->m_file->Read(e->m_trackData, e->m_header->trackSize);
        e->m_loadStep = EVENTSTEP_SET_UP_ROAD;
    case EVENTSTEP_SET_UP_ROAD:
        if (!IsIdle())
            return false;
        e->m_file->Close();
        e->m_file = 0;
        e->m_trackData->Relocate();
        g_trackDataTables[0] = (int)e->m_trackData;
        g_trackDataTables[4] = (int)e->m_trackData->roadPoints;
        g_trackDataTables[1] = (int)e->m_trackData->entries;
        g_trackDataTables[2] = (int)e->m_trackData->corners;
        g_trackDataTables[8] = (int)e->m_trackData->splits;
        g_trackDataTables[5] = e->m_trackData->numEntries;
        g_trackDataTables[6] = e->m_trackData->numCorners;
        g_trackDataTables[9] = e->m_trackData->numSplits;
        for (int i = 0; i < e->m_trackData->numEntries; i++)
            g_roadSegs[i].m_track = (CRoadTrack *)(g_trackDataTables[1] + i * 0x10);
        e->m_loadStep = LOADSTEP_READY;
        return false;
    case LOADSTEP_READY:                // everything is there: hand it out
        for (int k = 0; k < 6; k++)
            e->m_startPlaces[k] = &e->m_places->m_grid[k];
        int i;      // must stay one counter for the three loops
        for (i = 0; i < 2; i++) {
            int n = 0;
            if (e->m_index)
                n = e->m_places->m_numChecks;
            if (i < n) {
                CLineMarker *b = &e->m_lineMarkers[i];
                CScoreGate *rec = &e->m_places->m_checks[i];
                b->m_isFinish = false;
                if (!b->m_checkTexture)
                    b->m_checkTexture = g_hudTextures->Find("check");
                b->m_place = rec;
            }
        }
        for (i = 0; i < 2; i++) {
            int n = 0;
            if (e->m_index)
                n = e->m_places->m_numFinishes;
            if (i < n) {
                CLineMarker *b = &e->m_lineMarkers[2 + i];
                CScoreGate *rec = &e->m_places->m_finishes[i];
                b->m_isFinish = true;
                if (!b->m_texture)
                    b->m_texture = g_hudTextures->Find("finish");
                if (!b->m_checkTexture)
                    b->m_checkTexture = g_hudTextures->Find("check");
                b->m_place = rec;
            }
        }
        for (i = 0; i < 12; i++) {
            int n = 0;
            if (e->m_index)
                n = e->m_places->m_numSplitMarkers;
            if (i < n) {
                CScoreGate *rec = &e->m_places->m_splitMarkers[i];
                if (!e->m_splitMarkers[i].m_texture)
                    e->m_splitMarkers[i].m_texture = g_hudTextures->Find("check");
                e->m_splitMarkers[i].m_place = rec;
            }
        }
        e->m_numPickups = 0;
        {
            CStageBase *session = g_session;
            if (!session)
                return true;
            CB3StageLogic *mode = session->mode;
            if (!mode)
                return true;
            if (mode->GetOfflineGameModeType() != OFFLINETYPE_CRASH && mode->GetOnlineGameModeType() != ONLINETYPE_CRASH_TURNS && mode->GetOnlineGameModeType() != ONLINETYPE_CRASH_COMPETITIVE
                && mode->GetOnlineGameModeType() != ONLINETYPE_CRASH_COOPERATIVE)
                return true;
            mode = g_session->mode;
            bool battle = mode->IsCrashBattle();
            bool cooperative = mode->IsCooperative();
            bool plain = !battle && !cooperative;
            for (int i = 0; i < 9; i++)
                e->m_pickupTextures[i] = g_hudTextures->Find(g_pickupNames[i]);
            for (int i = 0; i < e->m_places->m_numPickups; i++) {
                CB3CrashModePickupStruct *rec = &e->m_places->m_pickups[i];
                if (plain && (rec->m_modes & 1)) {
                    AddSlot(e, rec);
                } else if (battle && (rec->m_modes & 4)) {
                    AddSlot(e, rec);
                } else if (cooperative && (rec->m_modes & 2)) {
                    AddSlot(e, rec);
                }
            }
            e->m_rampTexture = g_hudTextures->Find("ramp");
            for (int i = 0; i < e->m_places->m_numRamps; i++)
                e->m_ramps[i].Setup((const char *)&e->m_places->m_ramps[i]);
            e->m_nearRampKinds[0] = 4;
            e->m_nearRampKinds[1] = 4;
        }
        return true;
    default:
        return true;
    }
}

// FUNCTION: 0x0018bc90
// Per-frame update: tests the pickups, and for each racer notes the kind of the nearest ramp within 20 m (4 = none). There are
// two distances, the first racer's and one that all others share, so it is right for two racers.
void CB3GameData::Update()
{
    if (!m_places)
        return;
    int numRacers = g_raceState.numRacers;
    float nearestFirst = kTwenty;
    float nearestOthers = kTwenty;
    float time = g_worldTime;
    for (int i = 0; i < m_numPickups; i++)
        m_pickups[i].Update(time);
    // Must stay set through a pointer.
    int *counts = m_nearRampKinds;
    counts[0] = 4;
    counts[1] = 4;
    for (int i = 0; i < m_places->m_numRamps; i++)
        m_ramps[i].Update(&nearestFirst, &nearestOthers, numRacers);
}

// FUNCTION: 0x0018bd60 ?Shutdown@CB3GameData@@
// The event is over: if a track and an event were set, clears everything and gives back the memory of the event's data.
void CB3GameData::Shutdown()
{
    if (!m_trackSet || !m_eventSet)
        return;
    m_index = 0;
    m_loadStep = LOADSTEP_RELEASED;
    m_trackSet = false;
    m_eventSet = false;
    g_trackDataTables[0] = 0;
    g_trackDataTables[4] = 0;
    g_trackDataTables[1] = 0;
    g_trackDataTables[2] = 0;
    g_trackDataTables[8] = 0;
    g_trackDataTables[3] = 0;
    g_trackDataTables[5] = 0;
    g_trackDataTables[6] = 0;
    g_trackDataTables[9] = 0;
    g_trackDataTables[7] = 0;
    m_startPlaces[0] = 0;
    m_startPlaces[1] = 0;
    m_startPlaces[2] = 0;
    m_startPlaces[3] = 0;
    m_startPlaces[4] = 0;
    m_startPlaces[5] = 0;
    for (int i = 0; i < 4; i++)
        ClearLineMarker(&m_lineMarkers[i]);
    for (int i = 0; i < 12; i++) {
        m_splitMarkers[i].m_texture = 0;
        m_splitMarkers[i].m_place = 0;
    }
    for (int i = 0; i < 20; i++) {
        m_pickups[i].m_rec = 0;
        m_pickups[i].m_taken = 0;
        m_pickups[i].m_justTaken = 0;
        m_pickups[i].m_takenBy = -1;
    }
    for (int i = 0; i < 5; i++)
        m_ramps[i].m_rec = 0;
    if (g_memoryManager.mode == MEMMODE_SPLIT_SCREEN)
        g_memoryManager.m_splitEventData.busy = kBlockGivenBack;
    else
        g_memoryManager.m_raceEventData.busy = kBlockGivenBack;
}

// Which rivals and traffic the next event gets: `flag` (single races and multiplayer races, src/game/eventrecords.cpp) takes them from the
// shared table, by m_rivalSet and `value` (see Prepare). `kind` is the class of the player's car (EVehicleClass, assets/idlist.h).
// FUNCTION: 0x0018bed0 ?Configure@CB3GameData@@
void CB3GameData::Configure(int kind, int value, bool flag)
{
    m_trafficSet = value;
    m_sharedTraffic = flag;
    switch (kind) {
    case VCLASS_COMP:
        m_rivalSet = RIVALSET_COMPACT;
        return;
    case VCLASS_MSCL:
        m_rivalSet = RIVALSET_MUSCLE;
        return;
    case VCLASS_CUPE:
        m_rivalSet = RIVALSET_COUPE;
        return;
    case VCLASS_SPRT:
        m_rivalSet = RIVALSET_SPORTS;
        return;
    case VCLASS_SUPR:
        m_rivalSet = RIVALSET_SUPER;
        return;
    default:
        m_rivalSet = RIVALSET_OTHER;
        return;
    }
}

// FUNCTION: 0x0018bf50 ?IsIdle@CB3GameData@@
bool CB3GameData::IsIdle()
{
    switch (m_file->Poll()) {
    case FILESTATE_OPEN:
        return true;
    default:
        return false;
    }
}

// The same two vectors as in fx/effectsmanager.cpp, so they probably came from a header. They look like the factors of a pseudo-random
// function (8388608 is 2^23, the first float without a fraction). Nothing reads them.
#include "core/vec4init.h"
CVec4F g_unread416340(491.15646f, 721.33453f, 551.7273f, 301.12344f); // 0x00416340
CVec4F g_unread416350(8388608.0f, 8388608.0f, 8388608.0f, 8388608.0f); // 0x00416350
