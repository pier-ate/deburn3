// C_vt_003AD130. Part of vehicleaudio.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include <string.h>
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "core/rdataconst.h"
#include "core/conv.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/vehiclesoundpool.h"
#include "audio/soundmgr.h"
#include "audio/sound3d.h"
#include "core/maths.h"
#include "debug/entitymgr.h"
#include "audio/sfxplayer.h"
#include "audio/trackaudio.h"
#include "cg1/audioengine.h"
#include <stdio.h>
#include "core/valuedb.h"
#include "cg1/cgsid.h"
#include "game/input.h"
#include "score/boostbar.h"
#include "game/racers.h"

// The file's own constants, in the game's order (row 388 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
extern const CgsID g_engineSoundIds[39] = {              // 0x0039BBF8
    0x0000000000000000ui64, 0xBC43F177F0000000ui64, 0xBC43F177F0000000ui64, 0xBC43F177F0000000ui64,
    0x73A1281E40000000ui64, 0x73A1281E40000000ui64, 0xCFC1692A08000000ui64, 0xCFC1692A08000000ui64,
    0xBC43F177F0000000ui64, 0xCFC1692A08000000ui64, 0x941C524134000000ui64, 0xB85422C37B000000ui64,
    0xBC43F177F0000000ui64, 0xBC43F177F0000000ui64, 0x73A1281E40000000ui64, 0x73A1281E40000000ui64,
    0x73A1281E40000000ui64, 0xBC43F177F0000000ui64, 0x73A1281E40000000ui64, 0xB85422C37B000000ui64,
    0xCFC1692A08000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64,
};
const CgsID kEngineSoundId = 0x711E55A786FFF9C0ui64;  // the engine sound in the generic bank, 0x0039BD30
const float krEngineMixFrontLeft  = 1.0f;
const float krEngineMixFrontRight = 1.0f;
const float krEngineMixCentre     = 0.0f;
const float krEngineMixSub        = 0.0f;
const float krEngineMixRearLeft   = 0.708f;
const float krEngineMixRearRight  = 0.708f;
const float krGearVolumeScale     = 1.2f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants388(float r) { return r * krEngineMixFrontLeft + r * krEngineMixFrontRight + r * krEngineMixCentre + r * krEngineMixSub + r * krEngineMixRearLeft + r * krEngineMixRearRight; }

// The file's own data (q37x: in front of the code, as its texts stand behind those of the functions in the game).
const char *g_engineMiscCfg = "../export/ValueDB/Sound/Misc.cfg"; // 0x003EC06C (q27x: this copy of the two names is not read)
const char *g_engineMiscGroup = "Sound/Misc";       // 0x003EC070
float g_engineStepForward = 5.5f;                   // 0x003EC074
float g_engineStepRight = 5.5f;                     // 0x003EC078

// Takes a free sound set: the wave-dictionary bank first, then the five slots (inlined at 0x135F40).
static __forceinline CVehicleSoundSet *AllocSoundSet()
{
    CVehicleSoundPool *pool = VehicleSoundPool();
    for (unsigned i = 0; i < 1; i++) {
        if (!(&pool->m_bank)[i].m_inUse) {
            (&pool->m_bank)[i].m_inUse = true;
            return &(&pool->m_bank)[i];
        }
    }
    for (unsigned i = 0; i < 5; i++) {
        if (!pool->m_slots[i].m_inUse) {
            pool->m_slots[i].m_inUse = true;
            return &pool->m_slots[i];
        }
    }
    return 0;
}
extern bool g_surroundTuned;
extern bool g_boostVolumesRegistered;
extern bool g_skidTuned;

// FUNCTION: 0x00135f40
// Sets the player car's engine sound up: sound set, deceleration bank and engine sound.
bool CVehicleAudio::Init(CgsID id, int c)
{
    // matching (permuter_near1103b; the plain form scores 4, ECX/EDX for the game's EAX/ECX in the release loop):
    // the surround test negated with the reset arm first, the bank in a local for FindBankSound, a short counter
    bool ok = InitCommon(id, c);
    if (!(g_soundMgr.m_surround && !m_boostBoosted)) {
        m_boostBoosted = false;
    } else {
        m_cfg->m_gearVolume *= krGearVolumeScale;
        if (m_cfg->m_gearVolume > 1.0f)
            m_cfg->m_gearVolume = 1.0f;
        m_boostBoosted = true;
    }
    if (ok) {
        if (!m_slot)
            m_slot = (CVehicleSoundSlot *)AllocSoundSet();
        char kind = m_kind;
        ok = m_slot->Play(kind, id, c);
        if (ok) {
            ok = m_decel.Init(m_slot->m_bank->m_name);
            CBankHandle *bank = m_slot->m_bank;
            m_sound18C = FindBankSound(bank, &kEngineSoundId, 0);
            if (!m_sound18C)
                m_sound18C = g_soundMgr.m_banks.FindSound(&kEngineSoundId, 0);
        }
    }
    m_prevGear = 0;
    m_voice190 = 0;
    for (short i = 0; i < 4; i++) {
        m_ids[i] = 0;
        CSfxVoice *voice = (CSfxVoice *)m_voices[i];
        if (voice) {
            RwSoundStop(voice->sound, 0);
            RwSoundSetCallback(voice->sound, 0);
            voice->active = false;
            voice->level = 0.0f;
            voice->flags = voice->flags & 1;
            m_voices[i] = 0;
        }
    }
    return ok;
}

// FUNCTION: 0x00136120
// Per-frame update of the player car's engine sound.
void CVehicleAudio::Update(int a)
{
    CRacer *racer = (CRacer *)a;
    UpdateCommon(racer);
    UpdateEngine(racer);
    UpdateGearSound(racer);
    m_decel.Update(racer, (const CEngineDecelCfg *)m_cfg);
}

// Unloads the deceleration bank and forgets its sound (inlined in Stop 0x136160).
static __forceinline void ReleaseDecel(CEngineDecel *decel)
{
    if (decel->m_bank)
        g_soundMgr.m_banks.Unload(decel->m_bank);
    decel->m_bank = 0;
    decel->m_sound = 0;
}

// FUNCTION: 0x00136160
// esc85: the m_decel zero stores sit above the vtable load for Release() only when made through the
// CEngineDecel pointer of an inline helper (esc83 rule, reverse direction).
// Stops the car's voices and releases the deceleration bank, the layers and the sound slot.
void CVehicleAudio::Stop()
{
    for (int i = 0; i < 4; i++) {
        CSfxVoice *voice = (CSfxVoice *)m_voices[i];
        m_ids[i] = 0;
        if (voice) {
            RwSoundStop(voice->sound, 0);
            RwSoundSetCallback(voice->sound, 0);
            voice->active = false;
            voice->level = 0.0f;
            voice->flags &= 1;
            m_voices[i] = 0;
        }
    }
    ReleaseDecel(&m_decel);
    this->Release();
    m_layers.Stop();
    if (m_slot) {
        m_slot->Update();
        if (m_slot)
            m_slot->m_inUse = false;
        m_slot = 0;
    }
}

// An int variable registered by hand (0x1AEDB0 plus the entry set-up), as in ai/aituning.cpp.
// TODO(merge): belongs in core/valuedb.h.
static __forceinline void RegisterIntValue(int *var, const char *name, const char *group, const char *cfg)
{
    CValueRegistry *r = &g_valueDB->m_registry;
    CValueEntry *e = r->Register(name, group, cfg, 0);
    e->type = VALUE_INT;
    e->var = var;
    e->count = 0;
    *(int *)&e->min = 0;
    *(int *)&e->max = 0;
    r->Apply(e);
    if (r->IsFileEnabled(cfg) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}
extern const char *g_soundSurfaceCfg;
extern const char *g_soundSurfaceGroup[10];
#define REG_ROW_OUT(name, cv, sf, gi, fld) \
    g_valueDB->m_registry.RegisterFloat(name, g_soundSurfaceGroup[gi], &m_curves[cv].fld[sf], g_soundSurfaceCfg, 0.0f, 0.0f, 0, 0)
extern const char *g_skidCfg;
extern const char *g_skidGroup[7];
#define SKID_OUT(name, gi, var) \
    g_valueDB->m_registry.RegisterFloat(name, g_skidGroup[gi], var, g_skidCfg, 0.0f, 0.0f, 0, 0)

// FUNCTION: 0x00136210
// Picks the tuning block of the car model and registers its values with the ValueDB
// (../Export/ValueDB/VehicleAudio/<model>.cfg).
void CVehicleAudio::Load(CgsID id)
{
    FindConfig(id);
    if (m_registered) {
        char name[16];
        CgsIDToTrimmedString(id, name);
        sprintf(m_cfgPath, "../Export/ValueDB/VehicleAudio/%s.cfg", name);
        g_valueDB->m_registry.RegisterFloat("Car Volume", "VehicleAudio", &m_cfg->m_24, m_cfgPath, 0.0f, 0.0f, 0, 0);
        RegisterIntValue(&m_cfg->m_decel.m_offsetRange, "Wave Attack Offset", "VehicleAudio/Turbo", m_cfgPath);
        g_valueDB->m_registry.RegisterFloat("Rpm to Turbo Falloff Lag", "VehicleAudio/Turbo", &m_cfg->m_decel.m_minRise, m_cfgPath, 0.0f, 0.0f, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Rpm to Turbo Rising Lag", "VehicleAudio/Turbo", &m_cfg->m_decel.m_maxRise, m_cfgPath, 0.0f, 0.0f, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Rpm to Turbo Min Rpm", "VehicleAudio/Turbo", &m_cfg->m_decel.m_fadeStart, m_cfgPath, 0.0f, 0.0f, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Rpm to Turbo Max Rpm Volume", "VehicleAudio/Turbo", &m_cfg->m_decel.m_fadeEnd, m_cfgPath, 0.0f, 0.0f, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Dump Valve Kick-in Min Falloff", "VehicleAudio/Turbo", &m_cfg->m_decel.m_trigger, m_cfgPath, 0.0f, 0.0f, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Dump Valve Kick-in Max Falloff", "VehicleAudio/Turbo", &m_cfg->m_decel.m_maxFall, m_cfgPath, 0.0f, 0.0f, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Dump Valve Volume Min", "VehicleAudio/Turbo", &m_cfg->m_decel.m_volMin, m_cfgPath, 0.0f, 0.0f, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Dump Valve Volume Max", "VehicleAudio/Turbo", &m_cfg->m_decel.m_volMax, m_cfgPath, 0.0f, 0.0f, 0, 0);
        g_valueDB->m_registry.RegisterFloat("Gear Change Volume", "VehicleAudio", &m_cfg->m_gearVolume, m_cfgPath, 0.0f, 0.0f, 0, 0);
    }
}
extern int g_numVehicleCfgs;

// FUNCTION: 0x00136460
// Drops the ValueDB registrations of the car's tuning block and frees the block.
void CVehicleAudio::Release()
{
    if (m_registered) {
        UnregisterValue(&m_cfg->m_24);
        UnregisterValue(m_cfg);
        UnregisterValue(&m_cfg->m_decel.m_minRise);
        UnregisterValue(&m_cfg->m_decel.m_maxRise);
        UnregisterValue(&m_cfg->m_decel.m_fadeStart);
        UnregisterValue(&m_cfg->m_decel.m_fadeEnd);
        UnregisterValue(&m_cfg->m_decel.m_trigger);
        UnregisterValue(&m_cfg->m_decel.m_maxFall);
        UnregisterValue(&m_cfg->m_decel.m_volMin);
        UnregisterValue(&m_cfg->m_decel.m_volMax);
        UnregisterValue(&m_cfg->m_gearVolume);
        if (m_registered) {
            m_cfg->m_inUse = false;
            int numCfgs = g_numVehicleCfgs - 1;
            m_cfg = 0;
            g_numVehicleCfgs = numCfgs;
            m_registered = false;
        }
    }
}

// The racer and car fields read by CEngineLayers::Update (TODO(merge): game/racers.h's CRacer).
struct CRacerLayers
{
    char   pad00[0x10];
    CVec4  m_right;                     // +0x10
    char   pad20[0x10];
    CVec4  m_forward;                   // +0x30
    CVec4  m_pos;                       // +0x40
    char   pad50[0x18FA - 0x50];
    bool   m_18FA;                      // +0x18FA
    char   pad18FB[0x1920 - 0x18FB];
    int    m_kind;                      // +0x1920
    char   pad1924[0x19BC - 0x1924];
    signed char m_slot;                 // +0x19BC index into g_slotCars
};
struct CCarLayers
{
    char pad00[0xBC];
    float m_bc;                         // +0xBC
    char padC0[0x6A0 - 0xC0];
    char m_wheels[6][0xC0];             // +0x6A0 per-wheel records
    char padB20[0x1169 - 0xB20];
    signed char m_swap;                 // +0x1169
    char pad116A[0x14C8 - 0x116A];
    int  m_14C8;                        // +0x14C8
    char pad14CC[0x1540 - 0x14CC];
    bool m_1540;                        // +0x1540 (replay: starts the track alarm loop)
};

// The surface byte of a wheel record (+0xB0) as the game declares it: an 8-bit bitfield (esc557; w19c: the switch in
// 0x13DE10 reads it the same way, `movzx; and 0xff`).
struct CEngineWheelSurface {
    unsigned char pad00[0xB0];
    unsigned short kind : 8;            // +0xB0 surface kind (0x136610 reads xor/mov dl/and 0xff)
};

// Surfaces with no engine slip effect (table 0x136C2C/byte map 0x136C34 in 0x136610). A predicate the game
// inlines: as a switch in the caller the zero arm is laid out first, the game puts it after the slip arm (esc557).
static __forceinline bool EngineSurfaceNoSlip(int kind)
{
    switch (kind) {
    case 1: case 2: case 3: case 6: case 8: case 12: case 13: case 17:
        return true;
    }
    return false;
}

// The surface under a wheel, 0 while the wheel is off the ground (+0xB3 clear).
static __forceinline int EngineWheelKind(const unsigned char *wheel)
{
    int kind = ((const CEngineWheelSurface *)wheel)->kind;
    if (wheel[0xB3] == 0)
        kind = 0;
    return kind;
}
// Volume and pitch of a surface's response curve at a speed.
static __forceinline void EvalEngineCurves(const CEngineSurfaceCurves *c, int row, float speed, float &vol, float &pitch)
{
    float t = ClampF((speed - c->m_lo[row]) / (c->m_hi[row] - c->m_lo[row]), 0.0f, 1.0f);
    vol = (c->m_volHi[row] - c->m_volLo[row]) * t + c->m_volLo[row];
    pitch = (c->m_pitchHi[row] - c->m_pitchLo[row]) * t + c->m_pitchLo[row];
}

// FUNCTION: 0x00136610 (NONMATCHING 28; k1a unchanged, 8 wrappers of the bank lookup (bank before the id, references): 28 or 88; i3a unchanged, 127 generated forms; h12a unchanged, 9 forms: bank sound from a helper / local / wrapper 28, `i > 1` first 40; h9a 68 -> 28: the no-slip test indexes the wheel table with `i & 1` again instead of
// `w` (the game reloads the pointer; ~120 climbed forms, nothing else of them counts; left: the first `push 1` of the second
// sound choice and an ECX/EDX rotation after it); h6a 99 -> 68: the wheel's kind and the curve evaluation as inline helpers (94 with one of them;
// ~70 climbed forms). Before: f19a 192 -> 99, see the f19a note below; esc435: the pitch factor is 0x3B1BE4 = -0.14999998 = (0.85f - 1.0f), not -0.15f, and a named product keeps mulss [k] + addss 1.0: 281 -> 259 (the -0.15 note below is resolved); esc389 BEHAVIOUR FIX: the +0.24 pitch goes to voices m_name[0] and m_name[3] (the game compares 0x479DB0 / 0x479E70), not [2]; score 281 unchanged. structure, frame (0xc4) and prologue match; game keeps kind in ESI and the name pointer in memory, ours swaps them, the two step globals load into XMM5/XMM4 where ours uses XMM4/XMM5, and the -0.15 factor is a memory operand in the game but a hoisted XMM4 here; tried: pointer vs index loop, unrolled curve arms, signed pointer compares, per-component position copy, id access through the voice pointer; esc429: the game reads the surface kind as `xor edx,edx; mov dl,[eax+0xb0]; and edx,0xff`, the 0xB3 flag into DL then `test dl,dl`, and the switch as `movzx; and eax,0xff`; `((const char *)w)[0xB0] & 0xFF` and unsigned char kind/on locals both compile identically to ours, 281)
// esc557: 259 -> 192 (222 with the bitfield, 213 with the clamp into its own local `c` (the game's three paths
// leave the value in XMM0 for one add), 192 with the no-slip switch as an inlined bool predicate in an if/else);
// left: the loop index/name slots (game i at [esp+0x1c], name 0x18) and the two step globals in XMM5/XMM4
// (ours XMM4/XMM5). The wheel's surface kind (+0xB0) is an 8-bit bitfield in an unsigned short unit: the
// game reads it as `xor edx,edx; mov dl,[w+0xb0]; and edx,0xff` (and `movzx; and 0xff` for the switch); a
// plain unsigned char, `& 0xFF`, an unsigned char/char :8 bitfield or an inline (unsigned char) helper all
// give a bare movzx (259), `unsigned int kind : 8` a dword load + and (242).
// f19a 192 -> 99 (312 instructions as the game): (1) the sound lookup is two FindBankSound calls in an if/else
// (the game pushes the bank in each arm and hoists `push 1`), in both voice branches: 137; with the row store
// first and the position read through `const CVec4 *p = &pos[w]`: 122; (2) the loop is an index loop (the
// signed pointer compares are VC's strength reduction of `i <= 1` / `i == 0 || i == 3` / `i < 4`): 114, and
// i's slot is the game's; (3) `float stepRight = g_engineStepRight` read into a local before pos[] gives the
// game's XMM5/XMM4 (103; the forward step as a local alone changes nothing), volume product before the pitch
// product 101, volScale declared before pitchScale 99 (their slots). Left: w in EAX and the wheel pointer in
// ECX (game ECX/EAX), row in EDX (game EAX), the row store scheduled after the position copy. Tried: no `w`
// local (`i & 1` written out), unsigned w, `sel` initialised from the kind directly: no change; a `wheel`
// pointer local 118; `sel = flag ? kind : 0` 202; latch order name, i, vp in the old pointer loop 123.
// f20a (99, unchanged; 40 variants): every remaining row is one decision: the loop's first value (i reloaded
// and masked = w) takes ECX in the game and EAX in ours; row (EAX / EDX), the old voice (EDX / ECX), the bank
// loads and the row store's position (the game stores row right before EAX is reused for the pos pointer)
// follow from it. w stays in EAX whatever is done to it: `i % 2`, `w = i; w &= 1`, `(i & 1) != 0`, a function-
// scope w, `for (int i = 0, w; ..)`, w declared after the kind / flag reads (99), a `wheels + w` pointer (99 /
// 134), `CVoice **vp` / `char *name` locals at the loop top (199 / 99), `i != 4` (102), `unsigned i` (232),
// the flag test removed or the switch replaced by one compare (diagnostics: still EAX), extra integer
// temporaries before the loop (diagnostic: the pre-loop rotation does not reach the loop), the row store
// moved before the products or after the pos pointer (same code), `pos[w].x` without p (114).
// Drives the four engine-sound voices (two per wheel pair): the smoothed wheel slip picks the pitch
// and volume scales, the wheel's surface kind picks the sound and its response curve (racer=EAX,
// this on the stack).
void CVehicleAudio::UpdateEngine(CRacer *racer)
{
    const CRacerLayers *r = (const CRacerLayers *)racer;
    float volScale = 1.0f;
    float pitchScale = 1.0f;
    CCarLayers *car = (CCarLayers *)g_slotCars[r->m_slot].car;
    if (car->m_1540)
        g_trackAudio.Func_1512C0();
    const unsigned char *wheels[2];
    wheels[0] = (const unsigned char *)car->m_wheels[2];
    wheels[1] = (const unsigned char *)car->m_wheels[3];
    float stepRight = g_engineStepRight;
    float stepForward = g_engineStepForward;
    CVec4 pos[2];
    pos[0] = Vec4Sub(Vec4Sub(*(const CVec4 *)wheels[0], r->m_right * stepRight), r->m_forward * stepForward);
    pos[1] = Vec4Sub(Vec4Add(*(const CVec4 *)wheels[1], r->m_right * stepRight), r->m_forward * stepForward);
    CSoundParams params;
    float speed = car->m_bc;
    *(float *)((char *)&g_trackAudio + 0x8A8) = speed;
    // f19a: an index loop; VC strength-reduces m_name[i] to a walking pointer and turns `i <= 1`, `i == 0 ||
    // i == 3` and `i < 4` into (signed) compares of that pointer with m_name[1] / [0] / [3] / [4], as the game has.
    for (int i = 0; i < 4; i++) {
        int w = i & 1;
        int sel = EngineWheelKind(wheels[w]);
        // h9a: indexed with `i & 1` again: the game reloads the wheel pointer here (68 -> 28).
        if (!EngineSurfaceNoSlip(((const CEngineWheelSurface *)wheels[i & 1])->kind)) {
            float cur = m_smooth[w];
            float d = m_layers.m_slip[w] - cur;
            float c;
            if (d < -0.4f)
                c = -0.4f;
            else if (d > 0.15f)
                c = 0.15f;
            else
                c = d;
            m_smooth[w] = c + cur;
            float v = MinF(Abs(m_layers.m_slip[w]), 8.0f) * 0.125f;
            volScale = v * 4.0f + 1.0f;
            float pitchDrop = v * (0.85f - 1.0f);
            pitchScale = pitchDrop + 1.0f;
        } else {
            m_smooth[w] = 0.0f;
        }
        int row = g_soundMgr.m_vehicleAudio.m_set.m_row[sel];
        float vol, pitch;
        if (i <= 1)
            EvalEngineCurves(&g_soundMgr.m_vehicleAudio.m_set.m_curves[0], row, speed, vol, pitch);
        else
            EvalEngineCurves(&g_soundMgr.m_vehicleAudio.m_set.m_curves[1], row, speed, vol, pitch);
        if (i == 0 || i == 3)           // esc389: the game compares the name pointer with 0x479DB0 / 0x479E70
            pitch += 0.24f;
        if (row != *(int *)&m_voices[i + 4] || sel == 0) {
            CVoice *old = m_voices[i];
            if (old) {
                old->flags37 |= 4;
                old->m_fadeB = 0.5f;
                old->m_fadeA = 0.5f;
                m_voices[i] = 0;
            }
            if (sel == 0)
                continue;
        }
        params.m_volume = vol * volScale;
        float pitchMul = pitch * pitchScale;
        *(int *)&m_voices[i + 4] = row;
        const CVec4 *p = &pos[w];
        params.m_x = p->x;
        params.m_y = p->y;
        params.m_z = p->z;
        // The game pushes the bank in each arm of the sound choice (two calls sharing their tail), in both
        // branches (f19a: one call with a `?:` argument selects EAX only, 192 -> 137).
        if (!m_voices[i]) {
            if (i <= 1)
                params.m_sound = FindBankSound(g_soundMgr.m_engineBank, &g_engineSoundIds[1], 1);
            else
                params.m_sound = FindBankSound(g_soundMgr.m_engineBank, &g_engineSoundIds[sel], 1);
            if (params.m_sound) {
                params.m_looped = true;
                params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * pitchMul;
                params.m_priority = 0;
                m_voices[i] = g_soundMgr.m_player.Play(&params);
            }
        } else {
            if (i <= 1)
                params.m_sound = FindBankSound(g_soundMgr.m_engineBank, &g_engineSoundIds[1], 1);
            else
                params.m_sound = FindBankSound(g_soundMgr.m_engineBank, &g_engineSoundIds[sel], 1);
            if (params.m_sound) {
                params.m_looped = true;
                params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * pitchMul;
                sprintf(g_engineSoundDebug.m_name[i], "[%s]", *(const char **)((char *)params.m_sound->m_data + 4));
            }
            m_voices[i]->SetParams(&params);
            g_engineSoundDebug.m_freq[i] = params.m_frequency;
            g_engineSoundDebug.m_volume[i] = params.m_volume;
        }
    }
}
// ==== end datadefs ====

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CEngineSoundDebug g_engineSoundDebug;                    // 0x00479DA0
