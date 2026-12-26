// Player-car engine sound and the shared engine-layer code (provisional; config/tu_split.csv
// tu 395, 0x135F40-0x13E640, .CRT$XCU segment 376; header blocks H1 H2 H3 H5 H4).
#include "core/inobject.h"
#include <string.h>
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "core/hconst.h"                // H1 H2 H3 H5 H4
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

// FUNCTION: 0x0013e4f0
// Stops every layer voice (this on the stack) and drops the bank.
void CEngineLayers::Stop()
{
    CONV_STACK_THIS();
    if (m_voices[0]) {
        for (int i = 0; i < 6; i++) {
            if (((CVoice *)m_voices[i])->IsPlaying()) {
                CSfxVoice *v = m_voices[i];
                RwSoundStop(v->sound, 0);
                RwSoundSetCallback(v->sound, 0);
                v->active = false;
                v->level = 0.0f;
                v->flags &= 1;
            }
            CSfxVoice *v = m_voices[i];
            RwSoundStop(v->sound, 0);
            RwSoundSetCallback(v->sound, 0);
            v->active = false;
            v->level = 0.0f;
            v->flags = 0;
            m_voices[i] = 0;
        }
    }
    memset(m_sounds, 0, sizeof(m_sounds));
    if (m_bank) {
        g_soundMgr.m_banks.Unload(m_bank);
        m_bank = 0;
    }
}

static const CgsID kEngineDecelId = 0x62072381C4000000ui64;    // sound looked up in the decel bank (0x0039C0A0)

// FUNCTION: 0x0013e5b0
// Loads the deceleration bank (name=EAX, this=EDI) and forgets the sound that was playing.
bool CEngineDecel::Init(const char *name)
{
    if (!m_bank && name) {
        m_bank = g_soundMgr.m_banks.Load(name, 0, 0x2000);
        if (!m_bank)
            return false;
        m_sound = FindBankSound(m_bank, &kEngineDecelId, 0);
    }
    m_rpm = 0.0f;
    m_level = 0.0f;
    CVoice *voice = m_voice;
    if (voice && voice->m_id == m_voiceId) {
        CSfxVoice *v = (CSfxVoice *)voice;
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
        m_voice = 0;
    }
    return true;
}

// Takes a voice record from the free list (inlined at 0x13DBC0).
// The voice pool inside g_soundMgr.m_player (0x0040B844): records at +4 (0x0040B848), the free
// stack at +0x2784 (0x0040DFC8) and its depth at +0x2884 (0x0040E0C8). One aggregate: the game
// reloads the depth after the flag store.
struct CSoundPlayerVoices
{
    char          pad0000[4];
    CVoiceRec     records[158];         // +0x0004
    unsigned char freeList[256];        // +0x2784
    unsigned int  numFree;              // +0x2884
    char          pad2888[0x2890 - 0x2888];
};

static inline CSfxVoice *AllocVoice()
{
    CSoundPlayerVoices *pool = (CSoundPlayerVoices *)&g_soundMgr.m_player;
    if (pool->numFree > 0) {
        pool->numFree--;
        CVoiceRec *rec = &pool->records[pool->freeList[pool->numFree]];
        rec->flags |= 1;
        return (CSfxVoice *)&pool->records[pool->freeList[pool->numFree]];
    }
    return 0;
}

// FUNCTION: 0x0013dbc0 (esc302 MATCH: the sound loop increments cfg then sound as separate statements
// (fixes the ESI/EDI swap), and the state is cleared by two pointer-increment loops of 4 and 6 (fully
// unrolled: ebp-direct stores, then a lea'd base with its own zero); memset forms gave 20-29)
// Loads the generic bank, takes six voices and looks up the three layer sounds (this on the stack).
bool CEngineLayers::Load()
{
    CONV_STACK_THIS();
    if (!m_bank) {
        m_bank = g_soundMgr.m_banks.Load(g_genericBankPath, 0, 0x2000);
        if (!m_bank)
            return false;
    }
    if (!m_voices[0]) {
        CSfxVoice **voice = m_voices;
        for (int n = 6; n != 0; n--)
            *voice++ = AllocVoice();
    }
    if (!m_sounds[0]) {
        CSound **sound = m_sounds;
        const CEngineLayerCfg *cfg = g_engineLayerCfg;
        for (int n = 3; n != 0; n--) {
            *sound = FindBankSound(m_bank, &cfg->id, 0);
            cfg++;
            sound++;
        }
    }
    int *st = m_state;
    for (int i = 4; i != 0; i--)
        *st++ = 0;
    int *rest = &m_state[4];
    for (int i = 6; i != 0; i--)
        *rest++ = 0;
    return true;
}

// The racer fields read here (TODO(merge): game/racers.h's CRacer).
struct CRacerVA
{
    char   pad0000[0x40];
    CVec3f m_soundPos;                  // +0x40
    char   pad004C[0x10B8 - 0x4C];
    int    m_gearCount;                 // +0x10B8 counts gear changes
    char   pad10BC[0x18FD - 0x10BC];
    bool   m_drifting;                  // +0x18FD
};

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

// FUNCTION: 0x0013dca0
// h1h 199 -> MATCH: assigned `pos[2]` elements instead of two initialised CVec4 locals; both side products taken into
// their own CVec4 first (their scale temps are stored early and keep distinct stack slots); an initialised
// `wheels[2][2]` indexed by the swap byte; `grounded` is UpdateLayerGroup's last parameter (evaluated first).
// Positions the two wheel-pair groups of the car at +-3 across and updates the layer voices of each
// (this=EBX, racer=EDI).
void CEngineLayers::Update(const CRacer *racer)
{
    const CRacerLayers *r = (const CRacerLayers *)racer;
    bool noKind = r->m_kind == 0;
    CCarLayers *car = (CCarLayers *)g_slotCars[r->m_slot].car;
    const void *wheels[2][2] = { { car->m_wheels[3], car->m_wheels[car->m_swap + 1] },
                                 { car->m_wheels[2], car->m_wheels[car->m_swap] } };
    CVec4 pos[2];
    CVec4 right = r->m_right * g_layerScaleB;
    CVec4 left = r->m_right * g_layerScaleB;
    pos[0] = Vec4Add(Vec4Add(r->m_pos, right), r->m_forward * g_layerScaleA);
    pos[1] = Vec4Add(Vec4Sub(r->m_pos, left), r->m_forward * g_layerScaleA);
    UpdateLayerGroup(wheels[0], this, car->m_bc, &m_voices[0], &pos[0], 1, m_slip, r->m_18FA, noKind, car->m_14C8 == -1);
    UpdateLayerGroup(wheels[1], this, car->m_bc, &m_voices[3], &pos[1], 0, &m_slip[2], r->m_18FA, noKind, car->m_14C8 == -1);
}


// The surface byte of a wheel record (+0xB0) as the game declares it: an 8-bit bitfield (esc557; w19c: the switch in
// 0x13DE10 reads it the same way, `movzx; and 0xff`).
struct CEngineWheelSurface {
    unsigned char pad00[0xB0];
    unsigned short kind : 8;            // +0xB0 surface kind (0x136610 reads xor/mov dl/and 0xff)
};

// Lookup of a one-segment piecewise-linear curve (x0, y0, x1, y1) at `level`.
// esc464: the game indexes the curve table (base in EBP) by curve and point, [ebp + (k*2 + j)*8],
// instead of folding a curve pointer: the curve index is a parameter, not a pre-added pointer.
struct SLayerCurvePt { float x, y; };
// The curves of one slip direction: volume, and one pitch curve per row (CEngineLayerCfg::m_cfg holds two: forward, backward).
struct SLayerSide { SLayerCurvePt vol[2]; SLayerCurvePt pitch[1][2]; };
struct SLayerCfgSides { CgsID id; SLayerSide side[2]; };        // forward, backward (m30s an array). m21s: CEngineLayerCfg with its curves typed (TODO(header): merge)
static __forceinline float LayerClamp(float v, float lo, float hi)
{
    if (lo > v)
        v = lo;
    else if (v > hi)
        v = hi;
    return v;
}

// Limits a wheel's slip to [-g_slipLimitLo, g_slipLimitHi].
static __forceinline void SlipClamp(float &v)
{
    if (v > 0.0f) {
        if (v > g_slipLimitHi)
            v = g_slipLimitHi;
    } else {
        float t = 0.0f - v;
        if (t < 0.0f)
            t = 0.0f;
        else if (t > g_slipLimitLo)
            t = g_slipLimitLo;
        v = 0.0f - t;
    }
}

static __forceinline void SetLayerPos(CSoundParams &params, const CVec4 &pos)
{
    params.m_pos.x = pos.x;
    params.m_pos.y = pos.y;
    params.m_pos.z = pos.z;
}

static __forceinline float SideVolume(const SLayerSide *s, float level)
{
    float v = LayerClamp(level, s->vol[0].x, s->vol[1].x);
    unsigned int j = 0;
    do {
        if (v >= s->vol[j].x && s->vol[j + 1].x > v)
            break;
        j++;
    } while (j < 1);
    float d = s->vol[j + 1].x - s->vol[j].x;
    if (d != 0.0f) {
        float y0 = s->vol[j].y;
        return ((v - s->vol[j].x) / d) * (s->vol[j + 1].y - y0) + y0;
    }
    return s->vol[j].y;
}

static __forceinline float SidePitch(const SLayerSide *s, signed char rowByte, float level)
{
    int row = rowByte;
    float v = LayerClamp(level, s->pitch[row][0].x, s->pitch[row][1].x);
    unsigned int j = 0;
    do {
        if (v >= s->pitch[row][j].x && s->pitch[row][j + 1].x > v)
            break;
        j++;
    } while (j < 1);
    float d = s->pitch[row][j + 1].x - s->pitch[row][j].x;
    if (d != 0.0f) {
        float y0 = s->pitch[row][j].y;
        return ((v - s->pitch[row][j].x) / d) * (s->pitch[row][j + 1].y - y0) + y0;
    }
    return s->pitch[row][j].y;
}

// A wheel that slips with the direction of travel counts more.
static __forceinline float SlipWithSign(float v, float sign)
{
    if (v > 0.0f)
        return v * g_slipPositiveScale * sign;
    return v;
}

// One step of the layers' additive generator (CEngineLayers::m_randA / m_randB).
struct SLayerRand { int a, b; };
static __forceinline int LayerRandStep(SLayerRand *r)
{
    r->a = (r->a << 16) + ((r->a >> 16) + r->b);
    r->b = r->a + r->b;
    return r->a;
}

// FUNCTION: 0x0013de10 (MATCH m30s 50 -> 0: m21s's scratch form (1) and a never-run copy of BOTH curve helpers in front of the arms (rule 185),
// which turns the last `lea`. History: m21s 56 -> 50: IsPlaying asked in each arm (0x13E3A4), typed config record; m5s 66 -> 56: the row byte goes through a short (`movsx ax,[m]; movsx ecx,ax`, the game's
// `mov al,[m]; movsx ecx,al`: same length, so the later alignment agrees). Volatile byte reads in four types 66, equal arms on the byte
// 66-117, the 2^-16 constant in a local or in equal arms before the call 66. i7a 76 -> 66: the sample rate is added to the pitch in each arm (rate's slot). The row byte:
// 45 forms (char / bit-field / struct / full path / reference parameters) all 66; the 2^-16 constant before the call only with a
// volatile read, which moves the level's reload after SetParams (same count), so not used; an index-based table 363. i5a 545 -> 76, all registers now the game's: the harness links the real IsPlaying (a leaf
// that keeps XMM), the result of each inlined curve helper goes through its own local, the slip scale is a helper with two
// returns, the generator steps in an inlined helper, and the side pointer itself walks the table. Left: the row byte is
// `mov al,[m]; movsx ecx,al` (ours one movsx; 24 forms; `(short)(signed char)` gives two loads, 66, but not the game's), the
// 2^-16 constant is loaded before the IsPlaying call, the rate's stack slot, one store order. Older notes:
// i2a 552 -> 545: `level` before the sign; about 500 forms in a micro harness
// (build/agent_i2a/m13de.py) moved it by 2% only, so its loop structure is what is wrong. h11a 569 -> 552, and the MATCH_VOLATILE on noKind is gone: the clamps, the slip limit and the
// position copy as inlined helpers, the priority as if / else, the row index in an int, a pointer to the layer's voice; w60d (no change, 569; tried: the config table as an overlay `struct { CgsID id; SLayerCurve c[4]; }` walked with `cfg++` and `p = cfg->c` (the IV base stays at p + 0x28, ours EBX; code identical to the m_cfg char-array form); the game's EBP base is exactly &cfg[i].m_cfg with unbiased [ebp + k*8] offsets, EBX = layers loaded in the prologue); w52h (no change, 569; tried: `v *= K; v *= sign` (identical code), the +0xB3 test through a bool member of CEngineWheelSurface (ours still `mov bl,[ecx+0xb3]; test bl,bl` where the game has `cmp byte ptr [ecx+0xb3],0`: the game's EBX is taken by `layers`, ours has it free), `params.m_pos = *(const CVec3f *)pos` (576); the game's EBX = layers / EBP = p / ESI = voices / pos in memory is the web-weight order, see w49e); w49e (no change, 569): regwebs.py shows the game's p web (EBP, the config pointer) at w=672 = 42 refs against ours 336 = 28 (the row-indexed curves: the game addresses `[edx+ebp+0x10]` / `[ebp+esi*8+0x18]` with the row index kept, ours folds `lea ecx,[ebx+edx*8-0x18]` into a pointer) and layers' web (EBX, w=57, loaded at entry) loses the 4th callee-saved register to `pos` in ours; the game never enregisters pos (one `mov eax,[esp+0xa0]` per iteration), the loop counter is [esp+0x28]=3 and `side + i` a memory induction ([esp+0x1c]++). Tried: index-based `p = (char *)g_engineLayerCfg + i * 0x48 + 8` 623; CurveAt over a flat point array (`pt[k + j]`, k = 2 * row) 581; both reverted. Also: RwSoundSetCallback's stand-in conv line is DIFF(stack?) (game reads two stack args, ours one): not the cause of the register homes; the game keeps layers in EBX and the config pointer in EBP with the zero constant in XMM4, ours has layers in memory, cfg in EBX and zero in XMM2, so every XMM/GPR home differs; tried: separate turn/radian products, volatile noKind (reloads it in the loop like the game))
// w19c 587 -> 569: the pitch curves are CurveAt(p + 1, row) / CurveAt(p + 3, row) (the game folds the +1/+3 curve into the
// displacement, `[edx+ebp+0x10]`; `1 + row` indexed gave `inc; shl` first: 587 -> 579), the switch reads the byte through
// CEngineWheelSurface::kind (8-bit bitfield, `movzx; and 0xff` as in 0x136610: -> 570), `noKind ? 5 : 7` (569; the game's
// `sete; lea [edx*2+5]` is not reproduced, ours narrows to neg/sbb/inc on AL). Left: the register homes (game layers EBX w=57
// 1+7L, p EBP w=672, voices walker EDI, pos NOT enregistered; ours p EBX biased by +0x28 w=336, walker EBP, pos EDI, layers in
// memory). tried w19c: layers copied to a local (no change), index-based `g_engineLayerCfg[i].m_cfg` (630), `& 0xFF`, `!noKind`, an
// int local for the priority (590).
// esc464 848 -> 587: CurveAt indexes the table by (curve, point) [ebp+(k*2+j)*8] with unsigned j, d != 0 arm first and
// y0 in a local; level >= 0 arm first; `v * scale * sign` one expression; pos copied per float component; stop arm
// (`k >= av`) first. Left: register homes only (game ebx=layers ebp=cfg edi=voices; ours ebx=cfg ebp=voices edi=pos).
// tried esc464: volatile pos (590, frees EDI but layers still not homed), u inline in each arm (647), `(int)!noKind*2+5` (same).
// Updates the voices of one wheel pair: the wheels' smoothed slip makes a level, three layers turn it
// into volume and pitch curves and start, retune or stop their voice (wheels=EAX, grounded=ECX).
void __stdcall UpdateLayerGroup(const void *const *wheels, CEngineLayers *layers, float speed, CSfxVoice **voices,
                                const CVec4 *pos, unsigned char side, float *state, bool human,
                                bool noKind, bool grounded)
{
    float level = 0.0f;
    float sign = grounded ? 0.0f - speed : speed;
    for (int w = 0; w < 2; w++) {
        const unsigned char *wh = (const unsigned char *)wheels[w];
        float v;
        if (((const bool *)wh)[0xB3]) {
            float radians = *(const float *)(wh + 0x50) * 6.2831855f;
            float turns = *(const float *)(wh + 0x5C) * 0.15915494f;
            v = SlipWithSign((sign - turns * radians) * g_wheelSlipScale[*(const int *)(wh + 0x78)], sign);
        } else {
            v = 0.0f;
        }
        float cur = state[w];
        float d = v - cur;
        if (d < g_slipRateLo)
            d = g_slipRateLo;
        else if (d > g_slipRateHi)
            d = g_slipRateHi;
        v = d + cur;
        SlipClamp(v);
        state[w] = v;
        float weight;
        switch (((const CEngineWheelSurface *)wheels[w])->kind) {
        case 1: case 2: case 3: case 6: case 8: case 9: case 12: case 13: case 17: case 20:
            weight = 1.0f;
            break;
        default:
            weight = 0.0f;
            break;
        case 7: case 10: case 11: case 19:
            weight = 0.5f;
            break;
        }
        level += weight * v;
    }
    SlipClamp(level);
    const SLayerCfgSides *cfg = (const SLayerCfgSides *)g_engineLayerCfg;       // m21s: typed record
    for (int i = 0; i < 3; i++, cfg++) {
        // m30s: the walking pointer stands on side[1] and is set last, as in the game (&cfg->side[0] first: 85).
        const SLayerSide *back = &cfg->side[1];
        const SLayerSide *fwd = back - 1;
        CSoundParams params;
        if (noKind)
            params.m_priority = 5;
        else
            params.m_priority = 7;
        float rate = (float)layers->m_sounds[i]->m_data->m_sampleRate;
        int u = (side + i) ? 0 : 3;
        float vol, pitch;
        // m30s: never runs. VC numbers the operands of an inlined helper at its first expansion; the game's code is that of later
        // ones. Both helpers have to stand here (SideVolume alone: 1, the lea at 0x13E197).
        if (0) {
            vol = SideVolume(fwd, level);
            pitch = SidePitch(fwd, layers->m_row[u], level);
        }
        if (level >= 0.0f) {
            float v = SideVolume(fwd, level);       // i5a: the helper's result in its own local, then the variable
            // m30s: the byte local with the border behind it gives the game's `mov al,[m]` and the later `movsx ecx,al`; each of
            // the two borders is needed for the match.
            signed char row = (signed char)layers->m_row[u];
            BLOCK_BORDER(row_fwd);
            vol = v;
            float f = SidePitch(fwd, row, level);
            pitch = f + rate;                       // i7a: added in each arm (once after the if: 76, rate's stack slot)
        } else {
            level = 0.0f - level;
            float v = SideVolume(back, level);
            signed char row = (signed char)layers->m_row[u];
            BLOCK_BORDER(row_back);
            vol = v;
            float f = SidePitch(back, row, level);
            pitch = f + rate;
        }
        float freq = (side ? g_layerPitchBase[0] : g_layerPitchBase[1]) + pitch;
        if (human)
            vol = g_humanLayerScale * vol;
        params.m_frequency = freq;
        params.m_volume = vol;
        SetLayerPos(params, *pos);
        float av = Abs(vol);
        // m21s: asked in each arm (56 -> 50); the compiler hoists the call behind the load of the limit, as in the game
        if (g_k384208 >= av) {
            if (((CVoice *)voices[i])->IsPlaying()) {
                CSfxVoice *sv = voices[i];
                RwSoundStop(sv->sound, 0);
                RwSoundSetCallback(sv->sound, 0);
                sv->active = false;
                sv->level = 0.0f;
                sv->flags &= 1;
            }
        } else {
            if (!((CVoice *)voices[i])->IsPlaying()) {
                params.m_sound = layers->m_sounds[i];
                LayerRandStep((SLayerRand *)&layers->m_randA);
                params.m_looped = true;
                CSoundFormat fmt = *(const CSoundFormat *)&params.m_sound->m_data->m_sampleRate;
                params.m_voice = (unsigned int)layers->m_randA % (unsigned int)((8.0f / fmt.m_bits) * (float)fmt.m_size);
                StartVoice((CVoice *)voices[i], &params);
            } else {
                ((CVoice *)voices[i])->SetParams(&params);
            }
        }
    }
}

// The game calls the audio engine's plain constructor out of line here (CgsSoundParams, 0x1CD180,
// this=EAX) and expands the inline CSoundParams() in UpdateVoiceD below (esc39).
// FUNCTION: 0x00137d90
// Moves the voice of the loop with the car, or stops it once it has finished (this=ECX, racer=EAX).
// esc78: three guard clauses with the SetParams path falling off the end; the null exit shares that
// fall-off epilogue (the nested if/else form sent it to the `m_voiceC = 0` epilogue instead).
void CVehicleAudio::UpdateVoiceC(CVehicleAudio *va, CRacer *racer)
{
    if (!va->m_voiceC)
        return;
    if (!((CVoice *)va->m_voiceC)->IsPlaying()) {
        if (va->m_idC == ((CVoice *)va->m_voiceC)->m_id)
            ((CVoice *)va->m_voiceC)->Stop();
        va->m_voiceC = 0;
        return;
    }
    if (va->m_idC != ((CVoice *)va->m_voiceC)->m_id) {
        va->m_voiceC = 0;
        return;
    }
    CgsSoundParams params;
    const CRacerVA *r = (const CRacerVA *)racer;
    params.m_x = r->m_soundPos.x;
    params.m_y = r->m_soundPos.y;
    params.m_z = r->m_soundPos.z;
    ((CVoice *)va->m_voiceC)->SetParams(&params);
}

// FUNCTION: 0x00137e20
// The drift loop: started while the racer drifts, moved with the car, faded out afterwards
// (this=EBX, racer=EAX).
void CVehicleAudio::UpdateVoiceD(CVehicleAudio *va, CRacer *racer)
{
    const CRacerVA *r = (const CRacerVA *)racer;
    if (r->m_drifting) {
        CSoundParams params;
        params.m_x = r->m_soundPos.x;
        params.m_y = r->m_soundPos.y;
        params.m_z = r->m_soundPos.z;
        if (!va->m_voiceD) {
            params.m_priority = 1;
            params.m_looped = true;
            params.m_volume = 0.0f;
            params.m_sound = va->m_soundD;
            if (va->m_soundD)
                va->m_voiceD = (CSfxVoice *)g_soundMgr.m_player.Play(&params);
        } else {
            ((CVoice *)va->m_voiceD)->SetParams(&params);
        }
    } else if (va->m_voiceD) {
        CVoice *voice = (CVoice *)va->m_voiceD;
        voice->flags37 |= 4;
        voice->m_fadeA = voice->m_fadeB = g_k3A69C4;
        va->m_voiceD = 0;
    }
}

// The racer fields read by CVehicleAudio::UpdateCommon (TODO(merge): game/racers.h's CRacer).
struct CRacerUC
{
    char  pad00[0x10C3];
    bool  m_10C3;                       // +0x10C3
    char  pad10C4[0x11EE - 0x10C4];
    bool  m_11EE;                       // +0x11EE
    char  pad11EF[0x1350 - 0x11EF];
    float m_1350;                       // +0x1350 time of the next event
    char  pad1354[0x1920 - 0x1354];
    int   m_kind;                       // +0x1920
};

// The racer fields read by 0x137AF0 (TODO(merge): game/racers.h's CRacer).
struct CRacerBoostVol
{
    char  pad00[0x40];
    CVec3f m_pos;                       // +0x40
    char  pad4C[0x11D4 - 0x4C];
    float m_boost;                      // +0x11D4
    char  pad11D8[0x19BC - 0x11D8];
    char  m_slot;                       // +0x19BC
};

// FUNCTION: 0x00137af0
// Moves the timed voice pair with the car and sets their volumes from the boost level
// (racer=ECX, va=ESI; the stack frame is realigned for the 16-byte velocity copy).
void VehicleAudioFunc137AF0(CRacer *racer, CVehicleAudio *va)
{
    const CRacerBoostVol *r = (const CRacerBoostVol *)racer;
    if (!va->m_voiceA)
        return;
    if (va->m_fade < 1.0f)
        va->m_fade += g_k3A69BC;
    CSound3DParams params;
    CVec4 vel;
    vel = g_slotCars[r->m_slot].car->velocity;
    params.vel.x = vel.x;
    params.vel.y = vel.y;
    params.vel.z = vel.z;
    params.pos.x = r->m_pos.x;
    params.pos.y = r->m_pos.y;
    params.pos.z = r->m_pos.z;
    float boost = r->m_boost / g_boostBarSizes[3];
    params.range = ((1.0f - boost) * 0.4f + 0.7f) * (float)va->m_soundA4->m_data->m_sampleRate;
    float v = 0.0f;
    if (!(boost < 0.125f)) {
        if (boost < 0.5f) {
            float t = (boost - 0.125f) * 2.666f;
            v = t * g_k3A55F8;
        } else if (boost < g_k3A55F8) {
            float t = (boost - 0.25f) * 2.0f;
            v = t * g_k3A55F8;
        } else {
            float t = (boost - g_k3A55F8) * 4.0f;
            v = t * 0.25f + g_k3A55F8;
        }
    }
    params.volume = v * va->m_fade;
    ((CSound3D *)va->m_voiceA)->SetParams(&params);
    if (boost < g_k3A7F38) {
        float t = boost * 2.666f;
        v = t * g_k39CC00;
        if (v < 0.3f)
            v = 0.3f;
    } else if (boost < g_k3A55F8) {
        float t = (boost - g_k3A7F38) * 2.666f;
        t = t * g_k39CC00;
        v = g_k39CC00 - t;
    } else {
        float t = (boost - g_k3A55F8) * 4.0f;
        v = t * g_k39CC00;
    }
    params.volume = v * va->m_fade;
    ((CSound3D *)va->m_voiceB)->SetParams(&params);
}

// FUNCTION: 0x001372f0
// Per-frame update shared by the player and AI engine sounds (this=ECX, racer on the stack): fades the
// gain in, runs the timed voice pair at +0x74/+0x78 and the layer and loop voices.
void CVehicleSound::Update(int a)
{
    CVehicleAudio *self = (CVehicleAudio *)this;       // the base is a view: the fields live in CVehicleAudio / CVehicleAudioAI
    CRacer *racer = (CRacer *)a;
    const CRacerUC *r = (const CRacerUC *)racer;
    self->m_layers.Update(racer);
    if (1.0f > self->m_gain)
        self->m_gain += g_timeStep * g_k3A69B4;
    if (r->m_11EE) {
        VehicleAudioFunc137460(self, racer);
        VehicleAudioFunc137AF0(racer, self);
        self->m_timer = 0.0f;
    } else {
        if (self->m_timer == 0.0f)
            ((CRacerSound *)racer)->Func137950(self);
        if (self->m_timer > g_worldTime) {
            if (self->m_voiceA)
                VehicleAudioFunc137AF0(racer, self);
        } else {
            if (self->m_voiceA) {
                CVoice *voice = (CVoice *)self->m_voiceA;
                voice->flags37 |= 4;
                voice->m_fadeA = voice->m_fadeB = 0.3f;
                self->m_voiceA = 0;
            }
            if (self->m_voiceB) {
                CVoice *voice = (CVoice *)self->m_voiceB;
                voice->flags37 |= 4;
                voice->m_fadeA = voice->m_fadeB = 0.3f;
                self->m_voiceB = 0;
            }
            self->m_timer = 0.0f;
        }
    }
    if (r->m_kind == 0 && r->m_10C3) {
        if (Abs(r->m_1350 - g_worldTime) < g_k3A7ED8) {
            self->m_timer = g_worldTime + 1.2f;
            VehicleAudioFunc137460(self, racer);
        }
    }
    if (!r->m_11EE)
        self->m_c4 = true;
    CVehicleAudio::UpdateVoiceC(self, racer);
    CVehicleAudio::UpdateVoiceD(self, racer);
}

// The racer fields read by 0x137460 and 0x137950 (TODO(merge): game/racers.h's CRacer).
struct CRacerStart
{
    char   pad00[0x40];
    CVec3f m_pos;                       // +0x40
    char   pad4C[0x11D4 - 0x4C];
    float  m_boost;                     // +0x11D4
    char   pad11D8[0x1920 - 0x11D8];
    int    m_kind;                      // +0x1920
};

// FUNCTION: 0x00137460
// Starts the pair of looped voices of the timed sound (va and racer on the stack, ret 8).
void __stdcall VehicleAudioFunc137460(CVehicleAudio *va, CRacer *racer)
{
    const CRacerStart *r = (const CRacerStart *)racer;
    if (va->m_voiceA)
        return;
    CSoundParams params;
    params.m_x = r->m_pos.x;
    params.m_y = r->m_pos.y;
    params.m_z = r->m_pos.z;
    if (r->m_kind == 0) {
        if (g_noFrontEndReturn == 1)
            return;
        va->m_fade = 0.0f;
        params.m_priority = 1;
        params.m_volume = 0.0f;
        params.m_looped = true;
        params.m_sound = va->m_soundA4;
        va->m_voiceA = (CSfxVoice *)g_soundMgr.m_player.Play(&params);
        if (!va->m_voiceA)
            return;
        ((CVoice *)va->m_voiceA)->SetMixLevels(1.0f, 1.0f, 1.0f, 0.39f, 1.0f, 1.0f, 1);
        va->m_idA = ((CVoice *)va->m_voiceA)->m_id;
        params.m_sound = va->m_soundA8;
        va->m_voiceB = (CSfxVoice *)g_soundMgr.m_player.Play(&params);
        if (!va->m_voiceB)
            return;
        ((CVoice *)va->m_voiceB)->SetMixLevels(1.0f, 1.0f, 1.0f, 0.39f, 1.0f, 1.0f, 1);
    }
    VehicleAudioFunc137600(racer, va);
}

// Engine-sound ducking: the vehicle sounds stay quiet until this world time (0x0040E12C).
#define g_engineDuckTime IN_OBJECT(g_vehicleAudioMgr, 0xc, float *)  // 0x0040E12C

// FUNCTION: 0x00137600
// The tail of 0x137460 (racer=EAX, va on the stack, ret 4): turns the racer's boost fill into the
// volumes of the "BoostSml" / sound AC / "BoostBig" one-shot layers and plays each twice
// (kind 0), or plays the AI boost-in sound once (kind 2).
void __stdcall VehicleAudioFunc137600(CRacer *racer, CVehicleAudio *va)
{
    const CRacerStart *r = (const CRacerStart *)racer;
    CSoundParams params;
    params.m_x = r->m_pos.x;
    params.m_y = r->m_pos.y;
    params.m_z = r->m_pos.z;
    float level;
    if (g_worldTime > va->m_timer)
        level = r->m_boost / g_boostBarSizes[3];
    else
        level = 0.6f;
    params.m_looped = false;
    params.m_sound = va->m_soundAC;
    if (r->m_kind == 0) {
        if (level > va->m_gain)
            level = va->m_gain;
        g_engineDuckTime = g_worldTime + g_k3A69C4;
        params.m_priority = 1;
        float sml, mid, big;
        if (level < 0.25f) {
            float t = level * 3.3333332008785725;     // esc62: the game's double (0x3B1D60), not 10/3
            sml = t * 0.179999992f + 0.24f;
            mid = 0.0f;
            big = 0.0f;
        } else if (level < 0.5f) {
            float t = (level - 0.25f) * 4.0;
            sml = t * g_k3A5A58 + g_k39D074;
            mid = t * 0.5f;
            big = 0.0f;
        } else if (level < g_k3A55F8) {
            float t = (level - 0.5f) * 4.0;
            sml = 0.7f - t * 0.7f;
            mid = 0.5f;
            big = 0.0f;
        } else {
            float t = (level - g_k3A55F8) * 4.0;
            sml = 0.0f;
            mid = t * -0.25f;
            mid += 0.5f;
            big = t * 0.6f;
        }
        if (sml != 0.0f) {
            CgsID id = CgsIDFromString("BoostSml");
            params.m_sound = g_soundMgr.m_banks.FindSound(&id, 0);
            if (params.m_sound) {
                params.m_volume = sml;
                g_soundMgr.m_player.PlayLooped(&params);
                g_soundMgr.m_player.PlayLooped(&params);
            }
        }
        if (mid != 0.0f) {
            params.m_sound = va->m_soundAC;
            if (params.m_sound) {
                params.m_volume = mid;
                g_soundMgr.m_player.PlayLooped(&params);
                g_soundMgr.m_player.PlayLooped(&params);
            }
        }
        if (big != 0.0f) {
            CgsID id = CgsIDFromString("BoostBig");
            params.m_sound = g_soundMgr.m_banks.FindSound(&id, 0);
            if (params.m_sound) {
                params.m_volume = big;
                g_soundMgr.m_player.PlayLooped(&params);
                g_soundMgr.m_player.PlayLooped(&params);
            }
        }
        va->m_gain = 0.0f;
    } else if (r->m_kind == 2) {
        if (va->m_c4) {
            params.m_priority = 1;
            params.m_volume = g_aiBoostInVolume;
            g_soundMgr.m_player.Play(&params);
            va->m_c4 = false;
        }
    }
}

// FUNCTION: 0x00137950
// Releases the timed voice pair and restarts the single drift-like voice at the racer's boost level
// (this=ECX is the racer, va on the stack, ret 4).
void CRacerSound::Func137950(CVehicleAudio *va)
{
    const CRacerStart *r = (const CRacerStart *)this;
    if (!va->m_voiceA && !va->m_voiceB)
        return;
    if (va->m_voiceA) {
        CVoice *voice = (CVoice *)va->m_voiceA;
        voice->flags37 |= 4;
        voice->m_fadeA = voice->m_fadeB = 0.3f;
        va->m_voiceA = 0;
    }
    if (va->m_voiceB) {
        CVoice *voice = (CVoice *)va->m_voiceB;
        voice->flags37 |= 4;
        voice->m_fadeA = voice->m_fadeB = 0.3f;
        va->m_voiceB = 0;
    }
    va->m_bc = 0;
    CSoundParams params;
    params.m_x = r->m_pos.x;
    params.m_y = r->m_pos.y;
    params.m_z = r->m_pos.z;
    params.m_sound = va->m_soundB0;
    float boost = r->m_boost / g_boostBarSizes[3];
    if (r->m_kind == 0) {
        float scaled = boost * 0.25f;
        params.m_volume = scaled + 0.25f;
        params.m_frequency = ((1.0f - boost) * g_k3A69B4 + g_k3A69C0) * (float)va->m_soundB0->m_data->m_sampleRate;
    } else {
        params.m_volume = g_audio47A020;
    }
    params.m_priority = 1;
    params.m_looped = false;
    va->m_voiceC = (CSfxVoice *)g_soundMgr.m_player.Play(&params);
    if (va->m_voiceC)
        va->m_idC = ((CVoice *)va->m_voiceC)->m_id;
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
        int row = g_vehicleAudioMgr.m_set.m_row[sel];
        float vol, pitch;
        if (i <= 1)
            EvalEngineCurves(&g_vehicleAudioMgr.m_set.m_curves[0], row, speed, vol, pitch);
        else
            EvalEngineCurves(&g_vehicleAudioMgr.m_set.m_curves[1], row, speed, vol, pitch);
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

// FUNCTION: 0x00136c50
// Plays the gear-change sound when the racer's gear counter has gone up, and keeps its voice with
// the car (this=EBX, racer on the stack).
void CVehicleAudio::UpdateGearSound(CRacer *racer)
{
    const CRacerVA *r = (const CRacerVA *)racer;
    if (m_prevGear != 0 && m_prevGear != -1 && r->m_gearCount > m_prevGear) {
        CgsSoundParams params;
        params.m_volume = m_cfg->m_gearVolume;
        params.m_sound = m_sound18C;
        params.m_x = r->m_soundPos.x;
        params.m_y = r->m_soundPos.y;
        params.m_z = r->m_soundPos.z;
        params.m_priority = 4;
        m_voice190 = g_soundMgr.m_player.Play(&params);
        if (m_voice190) {
            m_voice190->SetMixLevels(1.0f, 1.0f, 0.0f, 0.0f, 0.708f, 0.708f, 1);
            m_id194 = m_voice190->m_id;
        }
    }
    m_prevGear = r->m_gearCount;
    if (m_voice190 && m_voice190->IsPlaying() && m_voice190->m_id == m_id194) {
        CgsSoundParams params;
        params.m_x = r->m_soundPos.x;
        params.m_y = r->m_soundPos.y;
        params.m_z = r->m_soundPos.z;
        m_voice190->SetParams(&params);
        return;
    }
    m_voice190 = 0;
    m_id194 = 0;
}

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

// Releases a looping voice without clearing the owner's pointer (the stores come later).
static inline void StopLoop(CSfxVoice *v)
{
    RwSoundStop(v->sound, 0);
    RwSoundSetCallback(v->sound, 0);
    v->active = false;
    v->level = 0.0f;
    v->flags &= 1;
}

static const CgsID kEngineSoundD = 0xA3A389300F680000ui64;     // looked up for the drift loop (0x0039BE18)

// FUNCTION: 0x00136f80
// Shared initialisation of the player and AI car sounds (this=ECX): looks up the boost sounds,
// stops the voices and loads the layers.
bool CVehicleSound::Init(CgsID id, int c)
{
    CVehicleAudio *self = (CVehicleAudio *)this;       // the base is a view: the fields live in CVehicleAudio / CVehicleAudioAI
    self->m_gain = 1.0f;
    CgsID boostLoop = CgsIDFromString("BoostLoop");
    self->m_soundA4 = g_soundMgr.m_banks.FindSound(&boostLoop, 0);
    CgsID fire = CgsIDFromString("fire");
    self->m_soundA8 = g_soundMgr.m_banks.FindSound(&fire, 0);
    CgsID boostIn = CgsIDFromString("BoostIn");
    self->m_soundAC = g_soundMgr.m_banks.FindSound(&boostIn, 0);
    CgsID boostOut = CgsIDFromString("BoostOut");
    self->m_soundB0 = g_soundMgr.m_banks.FindSound(&boostOut, 0);
    self->m_bc = 0;
    self->m_c4 = true;
    if (g_soundMgr.m_surround && !g_surroundTuned) {
        g_vehicleTuned479EC0 = g_vehicleTuned479EC0 * 0.625f;
        g_surroundTuned = true;
    }
    CSfxVoice *voice = self->m_voiceB;
    if (voice)
        StopLoop(voice);
    voice = self->m_voiceA;
    self->m_voiceB = 0;
    if (voice)
        StopLoop(voice);
    voice = self->m_voiceC;
    self->m_voiceB = 0;
    self->m_7c = 0;
    if (voice)
        StopLoop(voice);
    voice = self->m_voiceD;
    self->m_voiceC = 0;
    if (voice) {
        voice->flags |= 4;
        ((CVoice *)voice)->m_fadeA = ((CVoice *)voice)->m_fadeB = g_k3A69C4;
        self->m_voiceD = 0;
    }
    self->m_id88 = -1;
    self->m_idC = -1;
    self->m_timer = 0.0f;
    self->m_soundD = g_soundMgr.m_banks.FindSound(&kEngineSoundD, 0);
    if (!self->m_cfg)
        Load(id);
    return self->m_layers.Load();
}

static const CgsID kEngineSoundId = 0x711E55A786FFF9C0ui64;    // the engine sound in the generic bank (0x0039BD30)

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
        m_cfg->m_gearVolume *= 1.2f;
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

// FUNCTION: 0x00136da0
void CVehicleAudio::ResetState()
{
    m_slot = 0;
    m_c5 = false;
    m_layers.Clear();
    if (g_boostVolumesRegistered) {
        m_kind = 0;
        m_registered = false;
        m_cfg = 0;
        *(int *)padB8 = 0;
        *(int *)padB4 = 0;
        m_soundB0 = 0;
        m_soundAC = 0;
        m_soundA8 = 0;
        m_soundA4 = 0;
        m_voiceA = 0;
        m_voiceB = 0;
        return;
    }
    m_kind = 0;
    m_registered = false;
    m_cfg = 0;
    *(int *)padB8 = 0;
    *(int *)padB4 = 0;
    m_soundB0 = 0;
    m_soundAC = 0;
    m_soundA8 = 0;
    m_soundA4 = 0;
    m_voiceA = 0;
    m_voiceB = 0;
    g_valueDB->m_registry.RegisterFloat("Boost Volume", g_boostGroupA, &g_boostVolume, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost Ready Volume", g_boostGroupB, &g_boostReadyVolume, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost In Volume", g_boostGroupB, &g_boostInVolume, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost Out Volume", g_boostGroupB, &g_boostOutVolume, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost Chain Volume", g_boostGroupB, &g_boostChainVolume, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Boost Loop Volume", g_boostGroupB, &g_vehicleTuned479EC0, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("AI Boost In Volume", g_boostGroupB, &g_aiBoostInVolume, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("AI Boost Out Volume", g_boostGroupB, &g_audio47A020, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("AI Boost Loop Volume", g_boostGroupB, &g_aiBoostLoopVolume, g_miscSoundCfgPath, 0.0f, 0.0f, 0, 0);
    g_boostVolumesRegistered = true;
}

// FUNCTION: 0x001371a0
// Finds the tuning block of a car model that another car of the same kind already loaded, or takes
// a free one and fills in its defaults (this=ECX, id on the stack).
void CVehicleAudio::FindConfig(CgsID id)
{
    unsigned char i = 0;
    while (i < 6) {
        if (g_vehicleCfgs[i].m_id == id) {
            if (g_vehicleCfgs[i].m_kind == m_kind) {
                if (g_vehicleCfgs[i].m_id == id && g_vehicleCfgs[i].m_kind == m_kind && g_vehicleCfgs[i].m_inUse) {
                    m_cfg = &g_vehicleCfgs[i];
                    m_registered = false;
                    return;
                }
            }
        }
        i++;
    }
    if (m_cfg) {
        return;
    }
    for (i = 0; i < 6; i++) {
        if (g_vehicleCfgs[i].m_inUse)
            continue;
        CVehicleAudioCfg *cfg = g_vehicleCfgs + i;
        m_cfg = i + g_vehicleCfgs;
        cfg->m_decel.m_minRise = -100.0f;       // the game's own -100.0f constant (0x3B1748), not -g_k3A2928
        cfg->m_decel.m_maxRise = g_k3A2928;
        cfg->m_decel.m_trigger = -100.0f;
        cfg->m_decel.m_maxFall = -1000.0f;
        cfg->m_decel.m_fadeStart = 2000.0f;
        cfg->m_decel.m_fadeEnd = 7500.0f;
        cfg->m_decel.m_volMin = 0.0f;
        cfg->m_decel.m_volMax = 0.0f;
        cfg->m_gearVolume = 0.5f;
        cfg->m_decel.m_offsetRange = 0;
        cfg->m_kind = 0;
        cfg->m_inUse = false;
        cfg->m_id = 0;
        cfg->m_24 = 1.0f;
        m_cfg->m_id = id;
        m_cfg->m_inUse = true;
        m_cfg->m_kind = m_kind;
        g_numVehicleCfgs++;
        m_registered = true;
        break;
    }
}

// .data words that CVehicleAudioSet::Init (0x137F50) reads and writes (initialised in the image).
// (p9x) The file's initialised globals 0x3EC068-0x3EC0DC in the game's order: the compiler lays them out as defined.
int g_vehicleAudioAIMark = -1;                      // 0x003EC068 reset to 0 once the AI voices are cleared (0x3EC064 is g_sfxVolumeStep)
float g_engineStepForward = 5.5f;                   // 0x003EC074
float g_engineStepRight = 5.5f;                     // 0x003EC078
int g_vehicleAudioPlayerMark = -1;                  // 0x003EC07C same for the player voices
const char *g_miscSoundCfgPath = "../export/ValueDB/Sound/Misc.cfg"; // 0x003EC080
const char *g_boostGroupA = "Sound/Misc";           // 0x003EC084
const char *g_boostGroupB = "Sound/Boost";          // 0x003EC088
const char *g_soundMiscCfg = "../export/ValueDB/Sound/Misc.cfg";    // 0x003EC08C ValueDB cfg of the misc tuning
const char *g_soundMiscGroup = "Sound/Misc/Vehicle Volume Tailoff"; // 0x003EC090
const char *g_soundSurfaceCfg = "../export/ValueDB/Sound/Surface.cfg";  // 0x003EC094
// 0x003EC098: ValueDB groups of the surface rows, in address order (the rows of m_curves are not).
const char *g_soundSurfaceGroup[10] = { "None", "Tarmac", "Offline Tarmac", "Gravel", "Pavement", "Snow",
                                        "Offline Gravel", "Metal", "Wood", "Concrete" };
// Tuning scales of the per-racer sound update (0x003EC0C0..0x003EC0D8).
float g_vehicleSoundTwoPlayerSelf = 0.65f;          // 0x003EC0C0 volume scale of the human slot in split screen
float g_vehicleSoundTwoPlayerOther = 1.0f;          // 0x003EC0C4
float g_vehicleSoundMasterScale = 0.88f;            // 0x003EC0C8 applied to the master gain after its ValueDB load
float g_vehicleSoundCfgVolume = 1.0f;               // 0x003EC0CC scales the config volume at cfg+0x24
float g_vehicleSoundSpeedLow = 0.6f;                // 0x003EC0D0 low speed bound as a fraction of the car's top speed
float g_vehicleSoundSpeedHigh = 0.85f;              // 0x003EC0D4 (initialised .data in the game, not a run-time copy of g_k39CC00)
float g_vehicleSoundLayerMin = 0.5f;                // 0x003EC0D8 layer scale at full speed
int g_vehicleAudioRowMark = -1;                     // 0x003EC0DC set to 0 after the surface rows are filled in

// CValueRegistry::RegisterFloat (0x1AEE20) with the tuning arguments of this module (no range, count 0,
// flags 0) as the game's compiler inlined it into 0x137F50 for the first registrations.
// g17: CValueRegistry::Register (0x1AEDB0) as the game inlined it into RegisterFloat: `tag` belongs to this body,
// so its scope ends before RegisterFloat's Apply / IsFileEnabled / Notify calls.
static __forceinline CValueEntry *RegisterEntryInline(CValueRegistry *r, const char *name, const char *group,
                                                      const char *cfg)
{
    char tag[16];
    unsigned hash = ValueDBMakeKey(name, group, cfg);
    int slot = r->m_cursor;
    while (r->m_entries[slot].type != VALUE_FREE) {
        if (++slot >= r->m_capacity)
            slot = 0;
    }
    r->m_cursor = slot;
    sprintf(tag, "GtCommVa%04d", slot);
    CValueEntry *e = &r->m_entries[slot];
    e->name  = name;
    e->group = group;
    e->cfg   = cfg;
    e->hash  = hash;
    e->flags = 0;
    r->m_count++;
    return e;
}

static __forceinline void RegisterFloatInline(const char *name, const char *group, float *var, const char *cfg)
{
    CValueDB *db = g_valueDB;
    CValueRegistry *r = &db->m_registry;
    CValueEntry *e = RegisterEntryInline(r, name, group, cfg);
    e->type  = VALUE_FLOAT;
    e->var   = var;
    e->count = 0;
    e->min   = 0.0f;
    e->max   = 0.0f;
    r->Apply(e);
    if (r->IsFileEnabled(cfg) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}

#define REG_ROW_INL(name, cv, sf, gi, fld) \
    RegisterFloatInline(name, g_soundSurfaceGroup[gi], &m_curves[cv].fld[sf], g_soundSurfaceCfg)
#define REG_ROW_OUT(name, cv, sf, gi, fld) \
    g_valueDB->m_registry.RegisterFloat(name, g_soundSurfaceGroup[gi], &m_curves[cv].fld[sf], g_soundSurfaceCfg, 0.0f, 0.0f, 0, 0)

// One surface row of curve 0 ("Tarmac ..." names) / curve 1 (plain names): min/max speed, volume, pitch.
#define REG_C0(K, s, gi) \
    K("Tarmac Min Speed", 0, s, gi, m_lo); K("Tarmac Max Speed", 0, s, gi, m_hi); \
    K("Tarmac Min Vol", 0, s, gi, m_volLo); K("Tarmac Max Vol", 0, s, gi, m_volHi); \
    K("Tarmac Min Pitch", 0, s, gi, m_pitchLo); K("Tarmac Max Pitch", 0, s, gi, m_pitchHi)
#define REG_C1(K, s, gi) \
    K("Min Speed", 1, s, gi, m_lo); K("Max Speed", 1, s, gi, m_hi); \
    K("Min Vol", 1, s, gi, m_volLo); K("Max Vol", 1, s, gi, m_volHi); \
    K("Min Pitch", 1, s, gi, m_pitchLo); K("Max Pitch", 1, s, gi, m_pitchHi)

// g23: 0x137F50 MATCHes in the whole-program link (harness 6 = the g_valueDB / mulss row, which agrees there) once the
// three once-only marks g_vehicleAudioPlayerMark / AIMark / RowMark do not escape (config/data_noescape.csv; escblame
// relink H on build/ltcgfull_w40: +1 -0): the game hoists `cmp [mark],-1` above the stores in front of it.

// FUNCTION: 0x00137f50 (i3a 6 -> 0 without a source change: g_valueDB is a native definition in the harness and no longer escaped,
// like g_soundMiscCfg and the other never-written strings. Before that, f2a 6 (docs/research/batches/f2a.md): fresh escprune of the driver, each entry dropped alone: g_valueDB 21 (and 0x13B480 loses its MATCH), g_soundMiscCfg 44, g_soundMiscGroup 44, g_soundSurfaceCfg 25, g_vehicleSoundMasterScale 8, every other entry neutral; no entry moves the db load behind the mulss. Same class as 0x1434E0 (an integer global load one row early against an SSE instruction); w21b: twin 0x13B480 (CEngineLayers::Clear, MATCH) uses the same RegisterFloatInline form but has no product between registrations, so it does not show the master-gain tie (one row moved: `mov ebp,[g_valueDB]` before/after the mulss); esc579 SKIP CLASS (scheduler latency fill, RULES.md esc579): the product inside a TU-local helper copy before/after its db load (12 / 600+ rows), as a comma expression in the next registration's cfg/group/var argument (6 each), permuter 900 s: 6; 2 diff lines of 4200: the g_valueDB load (mov ebp,[0x4A1E94]) sits after the mulss of the master-gain scale in the game but before it here; tried: volatile master scale, volatile cfg volume (flips the mulss operand), volatile g_valueDB load in the helper (58 lines), sv44_03: `*=`, a gain local, no db local in the helper (all neutral, score 6); sv68_06: hash before the db load in the helper (624), unescaping g_vehicleSoundMasterScale in the driver (8), scale copy local (6); suspect: scheduler tie-break, maybe the escape/alias status of g_vehicleSoundMasterScale in the harness; esc370: a `float *gain` pointer for the register and the product (6), a block-scoped copy of the volume before the product (6), the next registration's group/cfg read into locals before the product (worse); possible lead: g_valueDB is the g_game+0x83E0 member in the game but a separate pointer global here; best score 6; fixed: CEngineDecel pointer local for the player loop (IV base), CVoice ** local for the AI zero stores, unescaped mark globals (cmp hoists), type-before-var entry stores, while-form free-slot search)
// Clears the player and AI voice sets, fills in the default surface curves and registers every tuning
// value of the vehicle sounds with the ValueDB (Sound/Misc.cfg, Sound/Surface.cfg). this=EDI.
void CVehicleAudioSet::Init()
{
    for (unsigned i = 0; i < 2; i++) {
        CVehicleAudio *p = &m_player[i];
        p->ResetState();
        CEngineDecel *d = &p->m_decel;
        d->m_bank = 0;
        d->m_sound = 0;
        d->m_voice = 0;
        p->m_kind = 1;
        if (g_vehicleAudioPlayerMark == -1)
            g_vehicleAudioPlayerMark = 0;
        *(int *)p->padC0 = i;
    }
    for (unsigned i = 0; i < 5; i++) {
        CVehicleAudioAI *a = &m_ai[i];
        ((CVehicleAudio *)a)->ResetState();
        if (g_vehicleAudioAIMark == -1)
            g_vehicleAudioAIMark = 0;
        CVoice **v = (CVoice **)a->m_idleVoices;
        a->m_bank = 0;
        v[0] = 0;
        v[1] = 0;
        *(int *)((char *)a + 0xC0) = i;
    }
    for (int s = 0; s < 10; s++) {
        m_curves[0].m_lo[s] = 0.0f;
        m_curves[0].m_hi[s] = g_k3A2928;
        m_curves[0].m_volLo[s] = 0.0f;
        m_curves[0].m_volHi[s] = 1.0f;
        m_curves[0].m_pitchLo[s] = 0.5f;
        m_curves[0].m_pitchHi[s] = 1.0f;
        m_curves[1].m_lo[s] = 0.0f;
        m_curves[1].m_hi[s] = g_k3A2928;
        m_curves[1].m_volLo[s] = 0.0f;
        m_curves[1].m_volHi[s] = 1.0f;
        m_curves[1].m_pitchLo[s] = 0.5f;
        m_curves[1].m_pitchHi[s] = 1.0f;
    }

    RegisterFloatInline("Start Speed (Percent of MaxSpeed)", g_soundMiscGroup, &g_vehicleSoundSpeedLow, g_soundMiscCfg);
    RegisterFloatInline("End Speed (Percent of MaxSpeed)", g_soundMiscGroup, &g_vehicleSoundSpeedHigh, g_soundMiscCfg);
    RegisterFloatInline("End Volume", g_soundMiscGroup, &g_vehicleSoundLayerMin, g_soundMiscCfg);
    RegisterFloatInline("Race Car Master Gain", g_soundMiscGroup, &g_vehicleSoundCfgVolume, g_soundMiscCfg);
    g_vehicleSoundCfgVolume = g_vehicleSoundMasterScale * g_vehicleSoundCfgVolume;
    RegisterFloatInline("High Detail ESM 2 player gain", g_soundMiscGroup, &g_vehicleSoundTwoPlayerSelf, g_soundMiscCfg);
    RegisterFloatInline("Low Detail ESM 2 player gain", g_soundMiscGroup, &g_vehicleSoundTwoPlayerOther, g_soundMiscCfg);

    // Curve 0 (wheels 0/1); the surfaces go in the order of the groups' registration, not of the row.
    REG_C0(REG_ROW_INL, 0, 0);
    REG_C0(REG_ROW_INL, 1, 1);
    REG_C0(REG_ROW_INL, 2, 9);
    REG_C0(REG_ROW_INL, 3, 2);
    REG_C0(REG_ROW_INL, 4, 3);
    REG_ROW_INL("Tarmac Min Speed", 0, 7, 6, m_lo);
    REG_ROW_INL("Tarmac Max Speed", 0, 7, 6, m_hi);
    REG_ROW_INL("Tarmac Min Vol", 0, 7, 6, m_volLo);
    REG_ROW_OUT("Tarmac Max Vol", 0, 7, 6, m_volHi);
    REG_ROW_OUT("Tarmac Min Pitch", 0, 7, 6, m_pitchLo);
    REG_ROW_OUT("Tarmac Max Pitch", 0, 7, 6, m_pitchHi);
    REG_C0(REG_ROW_OUT, 5, 4);
    REG_C0(REG_ROW_OUT, 6, 5);
    REG_C0(REG_ROW_OUT, 8, 7);
    REG_C0(REG_ROW_OUT, 9, 8);
    // Curve 1 (wheels 2/3).
    REG_C1(REG_ROW_OUT, 0, 0);
    REG_C1(REG_ROW_OUT, 1, 1);
    REG_C1(REG_ROW_OUT, 2, 9);
    REG_C1(REG_ROW_OUT, 3, 2);
    REG_C1(REG_ROW_OUT, 4, 3);
    REG_C1(REG_ROW_OUT, 7, 6);
    REG_C1(REG_ROW_OUT, 5, 4);
    REG_C1(REG_ROW_OUT, 6, 5);
    REG_C1(REG_ROW_OUT, 8, 7);
    REG_C1(REG_ROW_OUT, 9, 8);

    // Surface row of each wheel kind (0 = None).
    m_row[11] = 6;
    m_row[19] = 6;
    m_row[6] = 9;
    m_row[7] = 9;
    m_row[9] = 9;
    m_row[20] = 9;
    m_row[0] = 0;
    m_row[1] = 1;
    m_row[3] = 1;
    m_row[12] = 1;
    m_row[4] = 4;
    m_row[5] = 4;
    m_row[2] = 2;
    m_row[13] = 2;
    m_row[14] = 4;
    m_row[15] = 4;
    m_row[16] = 4;
    m_row[0x25] = 4;
    m_row[8] = 5;
    m_row[17] = 5;
    m_row[10] = 8;
    if (g_vehicleAudioRowMark == -1)
        g_vehicleAudioRowMark = 0;
}

// FUNCTION: 0x0013b270
// h1h 36 -> MATCH: the clamp writes its own variable (three arms, `t = speed` last) instead of clamping t in place, which
// had crossed XMM0/XMM1 through the whole function; store order load / layer / volume.
// esc671 / esc395: the range test is `!(Abs(hi - lo) <= K)` (`comiss K,[abs]; jae`; `K < Abs()` differs for a NaN
// range); the boost factor is split at `* 0.5f`; Set's racer argument is re-read from g_raceState.racers[i].
// Updates every racer's engine voice, then drives its sound slot with a volume, the engine load and a layer scale
// derived from the car's speed between 60% and 85% of its top speed. set = &g_vehicleAudioMgr.m_set.
void __stdcall UpdateRacerSounds(CVehicleAudioSet *set)
{
    struct Model { char pad00[0x11D4]; float m_boost; char pad11D8[0x11EE - 0x11D8]; bool m_boosting; char pad11EF[0x27D0 - 0x11EF]; int m_layer; };
    struct Car { char pad00[0xBC]; float m_speed; char pad0C0[0x13D4 - 0xC0]; float m_topSpeed; char pad13D8[0x13F4 - 0x13D8]; Model *m_model; };
    struct Racer { char pad00[0x1924]; CVehicleAudioAI *m_voice; char pad1928[0x19BC - 0x1928]; signed char m_slot; };
    struct Voice { char pad00[0x70]; struct { char pad00[0x24]; float m_volume; } *m_cfg; char pad74[0xC6 - 0x74]; bool m_c6; char pad_c7[0x158 - 0xC7]; float m_f18; };
    CVehicleSoundSlot *slots[6];
    for (int i = 0; i < g_raceState.numRacers; i++) {
        Racer *racer = (Racer *)g_raceState.racers[i];
        CVehicleAudioAI *voice = racer->m_voice;
        if (voice) {
            voice->Update((int)racer);
            slots[i] = voice->m_slot;
        } else {
            slots[i] = 0;
        }
    }
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CVehicleSoundSlot *slot = slots[i];
        if (slot) {
            Racer *racer = (Racer *)g_raceState.racers[i];
            Voice *voice = (Voice *)racer->m_voice;
            struct { float layer, volume, load; } p;
            p.load = 0.0f;
            p.layer = 1.0f;
            p.volume = voice->m_cfg->m_volume * g_vehicleSoundCfgVolume;
            if (voice->m_c6) {
                p.load = voice->m_f18;
                Car *car = (Car *)g_slotCars[racer->m_slot].car;
                float lo = car->m_topSpeed * g_vehicleSoundSpeedLow;
                float hi = car->m_topSpeed * g_vehicleSoundSpeedHigh;
                float speed = car->m_speed * 2.2369363f;    // m/s to mph
                float t;
                if (lo > speed)
                    t = lo;
                else if (speed > hi)
                    t = hi;
                else
                    t = speed;
                if (!(Abs(hi - lo) <= g_k384208)) {       // esc671: the game's `comiss K,[abs]; jae` (a NaN range enters)
                    t = (t - lo) / (hi - lo);
                    ((float *)((char *)set + 0x1E0))[car->m_model->m_layer] = t;
                    p.layer = (g_vehicleSoundLayerMin - 1.0f) * t + 1.0f;
                }
                if (car->m_model->m_boosting) {
                    float f = (1.0f - car->m_model->m_boost / g_boostBarSizes[3]) * 0.5f;
                    p.layer = (f + 0.5f) * p.layer;
                }
                if (g_raceState.numLocal > 1)
                    p.volume = (*((char *)slot + 0x5E) == 1 ? g_vehicleSoundTwoPlayerSelf : g_vehicleSoundTwoPlayerOther) * p.volume;
            }
            slot->Set((CEngineAudioSource *)g_raceState.racers[i], p.volume, p.load, p.layer);
        }
    }
}

// ValueDB cfg and groups of the skid-layer tuning (Sound/Skids.cfg), .data 0x003EC0E0-0x003EC0FC. The pointers
// are reloaded for every registration, as in CVehicleAudioSet::Init.
const char *g_skidCfg = "../export/ValueDB/Sound/Skids.cfg";    // 0x003EC0E0
const char *g_skidGroup[7] = { "Sound/Skids", "Sound/Skids/Sample1", "Sound/Skids/Sample1/Variant1",
                               "Sound/Skids/Sample2", "Sound/Skids/Sample2/Variant1",
                               "Sound/Skids/Sample3", "Sound/Skids/Sample3/Variant1" };    // 0x003EC0E4

// Defined here, not in another file: with the definition elsewhere the whole-program link schedules the entry of
// Clear 0x13B480 differently (9 -> 0).
// (p9x) The other explicit zeros of the file stand in front of it, in the game's order.
int g_numVehicleCfgs = 0;                                       // 0x004A1DC0
bool g_surroundTuned = false;                                   // 0x004A1DC4
bool g_boostVolumesRegistered = false;                          // 0x004A1DC5
bool g_skidTuned = false;                                       // 0x004A1DC6

// The three layer blocks are 0x48 bytes apart from 0x003EC108; the tuned floats start at +8 of each.
#define LCF(base, k) ((float *)g_engineLayerCfg + (base) + (k))
#define SKID_INL(name, gi, var) RegisterFloatInline(name, g_skidGroup[gi], var, g_skidCfg)
#define SKID_OUT(name, gi, var) \
    g_valueDB->m_registry.RegisterFloat(name, g_skidGroup[gi], var, g_skidCfg, 0.0f, 0.0f, 0, 0)

// FUNCTION: 0x0013b480 (w5a MATCH 931 -> 0: the voices and sounds are cleared by two counted pointer-increment loops
// (n = 6, n = 3; fully unrolled, each with its own zero register, as CEngineLayers::Load clears m_state), not memset
// or index loops; the registrations are the shared RegisterFloatInline form (a cached entry-array local was wrong))
// Empties the engine layers (voices, sounds, bank), restarts the sample-start generator and, the first time, registers
// the skid-layer tuning (Sound/Skids.cfg) with the ValueDB. The first 27 registrations are expanded inline.
void CEngineLayers::Clear()
{
    CSfxVoice **voice = m_voices;
    for (int n = 6; n != 0; n--)
        *voice++ = 0;
    CSound **sound = m_sounds;
    for (int n = 3; n != 0; n--)
        *sound++ = 0;
    m_bank = 0;
    m_randB = 0x2B9D6F8;
    m_randA = (int)0xFD462907;
    if (g_skidTuned)
        return;

    SKID_INL("Maximum Slip", 0, &g_slipLimitHi);
    SKID_INL("Maximum Spin", 0, &g_slipLimitLo);
    SKID_INL("Emitter Distance AT", 0, &g_layerScaleA);
    SKID_INL("Emitter Distance RIGHT", 0, &g_layerScaleB);
    SKID_INL("SlipSpin Lag Min", 0, &g_slipRateLo);
    SKID_INL("SlipSpin Lag Max", 0, &g_slipRateHi);
    SKID_INL("Wheel Mode 'Driving' Multipler", 0, &g_wheelSlipScale[0]);
    SKID_INL("Wheel Mode 'StartLine' Multipler", 0, &g_wheelSlipScale[1]);
    SKID_INL("Wheel Mode 'Donuts' Multipler", 0, &g_wheelSlipScale[2]);
    SKID_INL("Wheel Mode 'Drift' Multipler", 0, &g_wheelSlipScale[3]);
    SKID_INL("Wheel Mode 'Skid' Multipler", 0, &g_wheelSlipScale[4]);
    SKID_INL("Wheel Mode 'LockUp' Multipler", 0, &g_wheelSlipScale[5]);
    SKID_INL("Wheel Mode 'OutOfControl' Multipler", 0, &g_wheelSlipScale[6]);
    SKID_INL("Left Pitch Offset", 0, &g_layerPitchBase[0]);
    SKID_INL("Right Pitch Offset", 0, &g_layerPitchBase[1]);
    SKID_INL("Crash Volume Multipler", 0, &g_humanLayerScale);
    SKID_INL("Slip Speed Multipler", 0, &g_slipPositiveScale);

    // Sample 1: curve points of the slip and spin volume (group 1) and frequency (group 2).
    SKID_INL("Sample 1 Slip Volume Input Point  0 (X)", 1, LCF(2, 0));
    SKID_INL("Sample 1 Slip Volume Output Point 0 (Y)", 1, LCF(2, 1));
    SKID_INL("Sample 1 Slip Volume Input Point  1 (X)", 1, LCF(2, 2));
    SKID_INL("Sample 1 Slip Volume Output Point 1 (Y)", 1, LCF(2, 3));
    SKID_INL("Sample 1 Slip Frequency Input Point  0 (X)", 2, LCF(2, 4));
    SKID_INL("Sample 1 Slip Frequency Output Point 0 (Y)", 2, LCF(2, 5));
    SKID_INL("Sample 1 Slip Frequency Input Point  1 (X)", 2, LCF(2, 6));
    SKID_INL("Sample 1 Slip Frequency Output Point 1 (Y)", 2, LCF(2, 7));
    SKID_INL("Sample 1 Spin Volume Input Point  0 (X)", 1, LCF(2, 8));
    SKID_INL("Sample 1 Spin Volume Output Point 0 (Y)", 1, LCF(2, 9));
    SKID_INL("Sample 1 Spin Volume Input Point  1 (X)", 1, LCF(2, 10));
    SKID_INL("Sample 1 Spin Volume Output Point 1 (Y)", 1, LCF(2, 11));
    SKID_INL("Sample 1 Spin Frequency Input Point  0 (X)", 2, LCF(2, 12));
    SKID_INL("Sample 1 Spin Frequency Output Point 0 (Y)", 2, LCF(2, 13));
    SKID_INL("Sample 1 Spin Frequency Input Point  1 (X)", 2, LCF(2, 14));
    SKID_INL("Sample 1 Spin Frequency Output Point 1 (Y)", 2, LCF(2, 15));
    // Sample 2 (groups 3 and 4).
    SKID_INL("Sample 2 Slip Volume Input Point  0 (X)", 3, LCF(20, 0));
    SKID_INL("Sample 2 Slip Volume Output Point 0 (Y)", 3, LCF(20, 1));
    SKID_INL("Sample 2 Slip Volume Input Point  1 (X)", 3, LCF(20, 2));
    SKID_INL("Sample 2 Slip Volume Output Point 1 (Y)", 3, LCF(20, 3));
    SKID_INL("Sample 2 Slip Frequency Input Point  0 (X)", 4, LCF(20, 4));
    SKID_INL("Sample 2 Slip Frequency Output Point 0 (Y)", 4, LCF(20, 5));
    SKID_INL("Sample 2 Slip Frequency Input Point  1 (X)", 4, LCF(20, 6));
    SKID_INL("Sample 2 Slip Frequency Output Point 1 (Y)", 4, LCF(20, 7));
    SKID_INL("Sample 2 Spin Volume Input Point  0 (X)", 3, LCF(20, 8));
    SKID_INL("Sample 2 Spin Volume Output Point 0 (Y)", 3, LCF(20, 9));
    SKID_OUT("Sample 2 Spin Volume Input Point  1 (X)", 3, LCF(20, 10));
    SKID_OUT("Sample 2 Spin Volume Output Point 1 (Y)", 3, LCF(20, 11));
    SKID_OUT("Sample 2 Spin Frequency Input Point  0 (X)", 4, LCF(20, 12));
    SKID_OUT("Sample 2 Spin Frequency Output Point 0 (Y)", 4, LCF(20, 13));
    SKID_OUT("Sample 2 Spin Frequency Input Point  1 (X)", 4, LCF(20, 14));
    SKID_OUT("Sample 2 Spin Frequency Output Point 1 (Y)", 4, LCF(20, 15));
    // Sample 3 (groups 5 and 6).
    SKID_OUT("Sample 3 Slip Volume Input Point  0 (X)", 5, LCF(38, 0));
    SKID_OUT("Sample 3 Slip Volume Output Point 0 (Y)", 5, LCF(38, 1));
    SKID_OUT("Sample 3 Slip Volume Input Point  1 (X)", 5, LCF(38, 2));
    SKID_OUT("Sample 3 Slip Volume Output Point 1 (Y)", 5, LCF(38, 3));
    SKID_OUT("Sample 3 Slip Frequency Input Point  0 (X)", 6, LCF(38, 4));
    SKID_OUT("Sample 3 Slip Frequency Output Point 0 (Y)", 6, LCF(38, 5));
    SKID_OUT("Sample 3 Slip Frequency Input Point  1 (X)", 6, LCF(38, 6));
    SKID_OUT("Sample 3 Slip Frequency Output Point 1 (Y)", 6, LCF(38, 7));
    SKID_OUT("Sample 3 Spin Volume Input Point  0 (X)", 5, LCF(38, 8));
    SKID_OUT("Sample 3 Spin Volume Output Point 0 (Y)", 5, LCF(38, 9));
    SKID_OUT("Sample 3 Spin Volume Input Point  1 (X)", 5, LCF(38, 10));
    SKID_OUT("Sample 3 Spin Volume Output Point 1 (Y)", 5, LCF(38, 11));
    SKID_OUT("Sample 3 Spin Frequency Input Point  0 (X)", 6, LCF(38, 12));
    SKID_OUT("Sample 3 Spin Frequency Output Point 0 (Y)", 6, LCF(38, 13));
    SKID_OUT("Sample 3 Spin Frequency Input Point  1 (X)", 6, LCF(38, 14));
    SKID_OUT("Sample 3 Spin Frequency Output Point 1 (Y)", 6, LCF(38, 15));
    g_skidTuned = true;
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
float g_vehicleTuned479EC0;                              // 0x00479ec0
// ==== end datadefs ====

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const CgsID g_engineSoundIds[43] = {              // 0x0039BBF8
    0x0000000000000000ui64, 0xBC43F177F0000000ui64, 0xBC43F177F0000000ui64, 0xBC43F177F0000000ui64,
    0x73A1281E40000000ui64, 0x73A1281E40000000ui64, 0xCFC1692A08000000ui64, 0xCFC1692A08000000ui64,
    0xBC43F177F0000000ui64, 0xCFC1692A08000000ui64, 0x941C524134000000ui64, 0xB85422C37B000000ui64,
    0xBC43F177F0000000ui64, 0xBC43F177F0000000ui64, 0x73A1281E40000000ui64, 0x73A1281E40000000ui64,
    0x73A1281E40000000ui64, 0xBC43F177F0000000ui64, 0x73A1281E40000000ui64, 0xB85422C37B000000ui64,
    0xCFC1692A08000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64,
    0x0000000000000000ui64, 0x0000000000000000ui64, 0x0000000000000000ui64, 0x711E55A786FFF9C0ui64,
    0x3F8000003F800000ui64, 0x0000000000000000ui64, 0x3F353F7D3F353F7Dui64,
};
extern const float g_k39D074 = 0.42f;                    // 0x0039D074
extern const float g_k3A5A58 = 0.28f;                    // 0x003A5A58
extern const float g_k3A7F38 = 0.375f;                   // 0x003A7F38
const char *g_genericBankPath = "sound\\generic.awd";    // 0x003EC100
float g_slipRateLo = -0.4f;                              // 0x003EC1E0
float g_slipRateHi = 1.0f;                               // 0x003EC1E4
float g_humanLayerScale = 0.5f;                          // 0x003EC1E8
float g_wheelSlipScale[7] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f }; // 0x003EC1EC
float g_layerScaleA = 1.0f;                              // 0x003EC208
float g_layerScaleB = 3.0f;                              // 0x003EC20C
float g_layerPitchBase[2] = { 1000.0f, -1000.0f };       // 0x003EC210
float g_slipPositiveScale = 0.025f;                      // 0x003EC218
float g_slipLimitHi = 20.0f;                             // 0x003EC21C
float g_slipLimitLo = 20.0f;                             // 0x003EC220
CEngineSoundDebug g_engineSoundDebug;                    // 0x00479DA0
float g_boostOutVolume;                                  // 0x00479EC4
CVehicleAudioCfg g_vehicleCfgs[6];                       // 0x00479EC8
float g_aiBoostLoopVolume;                               // 0x0047A018
float g_boostReadyVolume;                                // 0x0047A01C
float g_audio47A020;                                     // 0x0047A020
float g_boostVolume;                                     // 0x0047A024
float g_boostChainVolume;                                // 0x0047A028
float g_aiBoostInVolume;                                 // 0x0047A02C
float g_boostInVolume;                                   // 0x0047A030
// ==== end of data ====
