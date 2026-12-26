// Audio TU (config/tu_split.csv tu 417, 0x155FD0-0x156400, .CRT$XCU segment 398).
// Not yet attempted: 0x155FD0 CProximityAudio::Update (0x321 bytes, this on the stack, ret 4);
// it needs stand-ins for 0x1AD4A0, 0x19D360 (ray cast), 0x13BD0 and 0x116A0 first.
#include "core/consts/barrier.h"
#include "core/consts/frametime.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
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
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/oldnames.h"
#include "audio/soundmgr.h"
#include "audio/proximityaudio.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/sound3d.h"
#include "world/worldstream.h"
#include "vehicle/vehiclesim.h"
#include "game/racers.h"
#include "debug/entitymgr.h"
#include "core/conv.h"

// The file's own constants, in the game's order (row 413 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const CgsID kProximitySound = 0xB9268EAB393CD7C0ui64;
const float krWhooshPitchLow   = 0.8f;
const float krWhooshPitchHigh  = 1.2f;
const float krWhooshInterval   = 0.5f;                                  // seconds
const float krWhooshRepeatTime = 0.5f;
const float krWhooshMinSpeed   = 25.0f;

const float krWhooshPitchSpread = krWhooshPitchHigh - krWhooshPitchLow; // 0x005A8A40 0.4


// FUNCTION: 0x00155fd0 ?Update@CProximityAudio@@QAEXXZ (MATCH k2a 6 -> 0: the racer pointer is walked (racer++ in the for clause) and only
// the stream is indexed; with both indexed VC sets the spilled stream pointer before EDI. h9a 34 -> 6: `reach` is a
// const reference bound to the scaled direction, a plain CVec4 gives 34. f9c 58 -> 34, see below)
// (f9c 58 -> 34: (1) seg[0] is loaded with `_mm_load_ps` (58 -> 37): an intrinsic load is a different IL op from
// the `pos->v` reads of the two ray adds, so VC keeps the game's two loads of *pos (one for the seg[0] copy, one
// shared by the adds) instead of one; the reverse (operator= for seg[0], `_mm_load_ps` in both adds) is also 37.
// (2) a `CWorldStream *ws` local declared before rv (37 -> 34: the loop-end stream advance uses EDX as the game).
// Left: the game loads *pos for the first add after the dirA * 20 product and dirB after the 0.1 scale (ours
// hoists both loads above the temp stores), XMM1/XMM2 follow; the entry sets EDI before the stream slot (ours
// after). No change: a Vec4Sum(a, b) reference helper, named `ahead` / `side` products, seg[1] through CVec4(m);
// worse: operator= for seg[0] with any add form (55-58), a `CVec4 t = *pos; t += ..` temp (173), a named dirA
// copy (201), pos computed first with rv derived from it (113), ws declared after rv / at its first use (37).
// f42g, no change (34): the Query 0x1AF980 stand-in reading through `a` instead of keeping it (ptrescape
// ESCAPES-OURS row), a named `__m128 pv = pos->v` after a named dirA product with a named 0.1 scale. The pos
// load position follows the register: the game's splat of 20.0 takes XMM0, so pos (XMM0) loads after the mulps.)
// (esc509 170 -> 102: a named `const CVec4 *pos = &rv->pos` local used for WorldSectionAt, the ray adds and both p copies makes LTCG strength-reduce on the position pointer (edi = racer+0x40, car at [edi+0x2400]) as the game; seg[0] = rv->pos or *pos: same; left: frame 0x114 vs 0x104 (hit 0x10 higher in the game), the game re-loads *pos for the first ray add after the 20.0f temp store (ours CSEs one load) and loads dirB later; older: logic, calls, SSE ops and the block layout follow the game (174 of ~200 lines differ only through the induction base: the game strength-reduces on the racer+0x40 position pointer (edi, the WorldSectionAt arg) with the car at [edi+0x2400], ours bases on the active byte (raw offsets) or on the car field (SRacerView); also frame 0x104 vs 0x114; tried: raw byte pointer, SRacerView struct; not tried: named CVec4 *pos local as the base, separate seg temporaries)
// (h4h, 34 holds after 925 generated forms: ten ways to write the scaled add, copy forms of *pos, pos as pointer /
// reference / member, the scale factor in a local, the stream pointer's place, every order of the segment statements.)
// Per-frame proximity whoosh (this on the stack, ret 4): for every local racer fast enough (25+) it casts
// a short ray from the car (ahead along its velocity, scaled by the slot car's speed factor) into the
// world; a hit on an ordinary surface starts the whoosh once (debounced through m_nextTime) and
// remembers the time, no hit after a hit plays it once more if the last hit is more than half a second old.
void CProximityAudio::Update()
{
    CONV_STACK_THIS();
    struct SQueryHit { char pad00[0x60]; const unsigned short *surface; char pad64[0x70 - 0x64]; };
    struct SRacerView
    {
        char  pad00[0x10];
        CVec4 dirB;                     // +0x10
        char  pad20[0x10];
        CVec4 dirA;                     // +0x30 velocity
        CVec4 pos;                      // +0x40
        char  pad50[0x11EE - 0x50];
        bool  active;                   // +0x11EE
        char  pad11EF[0x19BC - 0x11EF];
        signed char slot;               // +0x19BC
        char  pad19BD[0x2440 - 0x19BD];
        const char *car;                // +0x2440
    };
    const CRacer *racer = g_raceState.racerPool;    // walked, not indexed: its start value is set before the stream's (k2a)
    for (int i = 0; i < g_raceState.numLocal; i++, racer++) {
        CWorldStream *ws = &g_worldStreams[i];
        const SRacerView *rv = (const SRacerView *)racer;
        const CVec4 *pos = &rv->pos;
        if (!rv->car || !rv->active)
            continue;
        float speed = ((const CVec4 *)(rv->car + 0xB0))->Length();
        if (krWhooshMinSpeed > speed)
            continue;
        int section = WorldSectionAt(ws, pos);
        CVec4 seg[2];
        seg[0].v = _mm_load_ps(&pos->x);
        const CVec4 &reach = rv->dirA * 20.0f;      // h9a: bound to a reference, not a value (34)
        seg[1].v = _mm_add_ps(pos->v, reach.v);
        const char *slotCar = (const char *)g_slotCars[rv->slot].car;
        seg[1].v = _mm_add_ps(pos->v,(rv->dirB * (*(const float *)(slotCar + 0x1164) * 0.1f)).v);
        seg[0].y += 5.0f;
        seg[1].y += 15.0f;
        SQueryHit hit;
        if (ws->QueryB(section, seg, &hit)) {
            unsigned short flags = hit.surface[2];
            if (flags & 0x100)
                continue;
            if ((flags & 0xFF) == 0x21 || (flags & 0xFF) == 0x20)
                continue;
            if (g_worldTime > m_nextTime && m_lastTime == 0.0f) {
                CVec4 p;
                p = *pos;
                p += rv->dirA * 10.0f;
                PlaySound(p, 1.0f, ((const float *)((char *)&g_vehicleAudioMgr + 0x1F0))[i] + 1.0f);
                m_nextTime = g_worldTime + krWhooshInterval;
                m_lastTime = g_worldTime;
            }
        } else {
            if (m_lastTime != 0.0f && g_worldTime - m_lastTime > krWhooshRepeatTime) {
                CVec4 p;
                p = *pos;
                p += rv->dirA * 10.0f;
                PlaySound(p, 1.0f, *(const float *)((char *)&g_vehicleAudioMgr + 0x1F0) + 1.0f);
            }
            m_lastTime = 0.0f;
        }
    }
}

// FUNCTION: 0x00156300
// esc504: MATCH with an explicit `params.m_looped = false` after the position (the constructor's m_looped store is
// then dead, so m_46 is stored first, as the game); reordering the shared constructor instead lost 30 MATCHes in 10
// audio TUs. History: esc502 39 -> 2: PlaySound is an inline candidate (`inline`, still emitted out of line for Update's two call sites, as in the game), so the aligned Update 0x155FD0 no longer re-homes FindSound's EBX id (esc500): FindSound conv SAME (16), then the game's store order volume, x, y, z, priority, maxDistance (2); left: the CSoundParams constructor's m_46/m_looped byte stores in the other order ([esp+0x56] first in the game; shared header, ~110 users, not changed). Earlier: the harness FindSound stand-in re-homed its EBX id param on the stack, so PlaySound pushed the id and saved no EBX; tried: soundcore-shaped FindSound/Play stand-ins 52->48, no CVec4 locals in the driver, dropping the Update call; suspect: alignment class of PlaySound or the Play stand-in re-homes EBX, try including the real FindSound 0x1C9E50 body; best score 48; esc264: ddc's statement order (priority, volume, maxDistance, y, z, x; pitch * range) 48 -> 39; the harness FindSound takes id in EDI (game EBX); no change from: the real 0x1C9E50 body as the stand-in, a second FindSound caller, a use of id after the loop (ddc); ddc's own 37 stores m_priority to a dead copy, not portable)
// (older note: the game passes the sound id to FindSound in EBX (flags pushed) and Play gets this=ESI,
// params=EDI.)
// Position in EAX; volume and pitch on the stack. `this` is unused, so LTCG drops it, but the
// method keeps thiscall's callee-pop (ret 8).
inline void CProximityAudio::PlaySound(const CVec4 &pos, float volume, float pitch)
{
    CSoundParams params;
    params.m_volume = volume;
    params.m_x = pos.x;
    params.m_y = pos.y;
    params.m_z = pos.z;
    params.m_looped = false;
    params.m_priority = 10;
    params.m_maxDistance = 64.0f;
    params.m_sound = g_soundMgr.m_banks.FindSound(&kProximitySound, 1);
    params.m_frequency = (pitch * krWhooshPitchSpread + 0.8f) * params.m_sound->m_data->m_sampleRate;
    g_soundMgr.m_player.Play(&params);
}
