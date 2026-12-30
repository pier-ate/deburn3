// The sixteen slots for the sounds of traffic cars near the players (CAmbientSlots): which car has one, and its horn. One car's sounds
// are in trafficaudio.cpp and ambientvoice.cpp. The files are the game's by their constants; which of these functions belongs to which is a guess.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/fifty.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include "core/rdataconst.h"
#include "audio/trafficaudio.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"
#include "camera/enginedsp.h"
#include "audio/carscrape.h"
#include "audio/trackaudio.h"             // ClampedDot
#include "audio/listener.h"
// enginesoundcfg.h's curve record shares its name with trafficaudio.h's CSoundCurve: rename it here.
#define CSoundCurve CSoundCurveCfg
#include "audio/engineaudio.h"
#undef CSoundCurve
#include "fx/effectsmanager.h"
#include "cg1/audioengine.h"
#include "core/conv.h"
#include "core/assign.h"
#include "gamemodes/onlinemodeglobals.h"
#include "core/maths.h"
#include "cg1/raceclock.h"
#include "world/entitymgr.h"
#include "audio/musicplayerdata.h"
#include "game/b3game.h"
#include <stdio.h>
#include <stdlib.h>
#include "audio/engineemitter.h"
#include "cg1/cgsid.h"
#include "core/valuedb.h"
#include "game/racers.h"
#include "traffic/trafficcar.h"
#include "vehicle/poolcar.h"
#define g_aiNearCarIds IN_OBJECT(g_world, 0x3aff8, unsigned char (*)[][25])  // 0x006499F8 (ai/aiavoidance.h)
#define g_aiNearCarCount IN_OBJECT(g_world, 0x3b136, unsigned char (*)[])  // 0x00649B36
#include "game/gameobj.h"
#include <stdio.h>

// Slot lookup of CAmbientSlotsPlace::Update: the first slot following `carId` for `racer`.
static __forceinline int FindAmbientSlot(const CAmbientSlot *slots, int carId, signed char racer)
{
    for (int i = 0; i < 16; i++) {
        const CAmbientSlot *s = &slots[i];
        if (s->m_carId == carId && s->m_racer == racer)
            return i;
    }
    return -1;
}

// FUNCTION: 0x00145f00
bool CAmbientSlots::Reset()
{
    for (int i = 0; i < 16; i++) {
        m_slots[i].Reset();
        m_loops[i].Init();
    }
    m_cycleHigh = 0;
    m_cycleLow = 0;
    m_isMuted = false;
    return true;
}

// The slot must stay the first parameter: the order of the parameters decides the caller's registers.
void AssignAmbientSlot(CAmbientSlot *slot, CB3TrafficVehicle *driver, int carId, int racer);

// FUNCTION: 0x00145f60 ?Update@CAmbientSlotsPlace@@QAEXXZ
// Per-frame update of the ambient traffic sounds: fades the per-racer levels towards 1 while the racer is boosting and
// towards 0 otherwise, gives every near traffic car of each local racer (up to 25 within 100 m, trafficvehicle.cpp) a slot while
// there are free ones, retires the slots whose car is no longer near, counts the horns and updates the slots and loops.
// The search for cars no longer near reads the list of the slot's racer once per local racer, but with the count of the loop's:
// with two players a slot can live on from a stale end of the list. Probably a mistake of the game.
// `j` must be set at the top of the racer loop, and `found |= boosting` must stay although nothing reads it.
void CAmbientSlotsPlace::Update()
{
    CONV_STACK_THIS();
    CAmbientSlots *r = (CAmbientSlots *)this;
    if (r->m_isMuted) {
        for (int i = 0; i < 16; i++) {
            if (r->m_slots[i].m_driver)
                r->m_slots[i].Retire();
        }
        return;
    }
    bool found = false;
    CONV_EXPOSE_BYTE(found);
    r->m_numNearCars = 0;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        int j = 0;
        const CRacer *racer = &g_raceState.racerPool[i];
        float *level = &r->m_racerLevels[i];
        int racerSlot = (signed char)racer->progress.slot;
        int count = g_aiNearCarCount[racerSlot];
        r->m_numNearCars += count;
        bool boosting = racer->progress.boostBar.m_boosting;
        found |= boosting;
        if (boosting) {
            if (*level < 1.0f) {
                *level += 0.01f;
                if (*level > 1.0f)
                    *level = 1.0f;
            }
        } else {
            if (*level > 0.0f) {
                *level -= 0.1f;
                if (*level < 0.0f)
                    *level = 0.0f;
            }
        }
        for (j = 0; j < count; j++) {
            int id = g_aiNearCarIds[racerSlot][j];
            if (FindAmbientSlot(r->m_slots, id, (signed char)racerSlot) == -1) {
                int freeIdx = FindAmbientSlot(r->m_slots, -1, -1);
                if (freeIdx != -1)
                    AssignAmbientSlot(&r->m_slots[freeIdx], &g_trafficDrivers[id], id, racerSlot);
            }
        }
    }
    for (int s = 0; s < 16; s++) {
        // Must be one pointer for the reads and the Retire call.
        CAmbientSlot *slot = &r->m_slots[s];
        found = false;
        int carId = slot->m_carId;
        if (carId != -1) {
            for (int i = 0; i < g_raceState.numLocal; i++) {
                const CRacer *racer = &g_raceState.racerPool[i];
                int count = g_aiNearCarCount[(signed char)racer->progress.slot];
                for (int k = 0; k < count; k++) {
                    if (g_aiNearCarIds[slot->m_racer][k] == carId) {
                        found = true;
                        break;
                    }
                }
            }
            if (!found)
                slot->Retire();
        }
    }
    r->m_numHorns = 0;
    for (int i = 0; i < 16; i++) {
        if (r->m_slots[i].m_hornVoice)
            r->m_numHorns++;
    }
    for (int i = 0; i < 16; i++) {
        if (r->m_slots[i].m_driver)
            r->m_slots[i].UpdateSlot(r->m_racerLevels[0]);
    }
    for (int i = 0; i < 16; i++) {
        if (r->m_loops[i].m_owner)
            r->m_loops[i].Update();
    }
}

// FUNCTION: 0x00146280
void CAmbientSlots::ReleaseAll()
{
    for (int i = 0; i < 16; i++) {
        m_slots[i].Release();
        m_loops[i].Release();
    }
}

// FUNCTION: 0x001462b0
// Called in every frame for every crashed traffic car (FxCrashUpdate): keeps its loop going for five more frames, or gives it a
// free loop (which begins to sound with the next call). `snd` = g_ambientAudio.
void KeepWreckNoise(char *snd, CVehicle *car)
{
    CAmbientSlots *slots = (CAmbientSlots *)snd;
    int freeSlot = -1;
    int i;
    for (i = 0; i < 16; i++) {
        if (slots->m_loops[i].m_owner == (CPoolCar *)car)
            break;
        if (freeSlot == -1 && slots->m_loops[i].m_owner == 0)
            freeSlot = i;
    }
    if (i < 16) {
        slots->m_loops[i].m_framesLeft = 5;
        return;
    }
    if (freeSlot != -1 && freeSlot < 16)
        slots->m_loops[freeSlot].m_owner = (CPoolCar *)car;
}

// FUNCTION: 0x00146360
// Picks the next variant of a horn sound: the id's last character is the number of variants, the one before it is replaced
// by the counter (1 to 9, then A to Z). variantCount and variantChar stay unset for any other character, as in the game.
CgsID NextHornSoundId(bool high, CAmbientSlots *state)
{
    char name[CGSID_MAX_CHARS + 1];
    unsigned char variantCount;
    char variantChar;
    CgsIDToString(high ? 0xBEADD71AAF0A9F27ui64 : 0xBEC06656E82A9F25ui64, name);
    for (char *p = &name[CGSID_MAX_CHARS - 1]; *p == ' ' && p >= name; p--)
        *p = 0;
    char lastChar = name[CGSID_MAX_CHARS - 1];
    if (lastChar >= 'A' && lastChar <= 'Z')
        variantCount = lastChar - 'A' + 10;
    else if (lastChar >= 'a' && lastChar <= 'z')
        variantCount = lastChar - 'a' + 10;
    else if (lastChar >= '0' && lastChar <= '9')
        variantCount = lastChar - '0';
    unsigned char variant;
    if (high) {
        state->m_cycleHigh = (unsigned char)(state->m_cycleHigh + 1) % variantCount;
        variant = state->m_cycleHigh + 1;
        if (variant >= 10 && variant < 36) {
            name[CGSID_MAX_CHARS - 2] = (char)(variant + 'A' - 10);
            return CgsIDFromString(name);
        }
    } else {
        state->m_cycleLow = (unsigned char)(state->m_cycleLow + 1) % variantCount;
        variant = state->m_cycleLow + 1;
        if (variant >= 10 && variant < 36) {
            name[CGSID_MAX_CHARS - 2] = (char)(variant + 'A' - 10);
            return CgsIDFromString(name);
        }
    }
    if (variant <= 10)
        variantChar = (char)('0' + variant);
    name[CGSID_MAX_CHARS - 2] = variantChar;
    return CgsIDFromString(name);
}

// FUNCTION: 0x00146480
// True while the whoosh of a passing car has just begun (its first 8 frames) and is louder than a quarter.
bool CAmbientSlots::IsAnyAudible()
{
    float limit = 0.25f;
    for (int i = 0; i < 16; i++) {
        CAmbientSlot &slot = m_slots[i];
        if (slot.m_driver && slot.m_whoosh.m_voice && slot.m_whoosh.m_voice->IsPlaying() && slot.m_whoosh.m_count < 8) {
            float level = slot.m_whoosh.m_volume;
            if (level > limit)
                return true;
        }
    }
    return false;
}
