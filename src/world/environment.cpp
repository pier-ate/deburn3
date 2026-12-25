// Track environment (config/tu_split.csv tu 483, 0x188750-0x189D50, .CRT$XCU segment 464; header
// blocks H1 H2 H3 H5 H4). A set of small classes: the lighting/flash effects and CEnvironment.
#include "core/inobject.h"
#include "core/hconst/h1.h"
#include "core/rdataconst.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include "world/environment.h"
#include "world/envlight.h"
#include "assets/idlist.h"
#include "game/racers.h"
#include "core/conv.h"
#include "race/playerflow.h"
#include "render/graphicsmgr.h"
#include "audio/soundmgr.h"
#include "game/statustable.h"
#include "frontend/screenload.h"
#include "track/texdict.h"
#include "render/flare.h"
#include "cg1/cgsid.h"
#include <string.h>

// The block at m_98 is a packed texture: CPackedTexture::Fixup (0x001C8E20, this=ECX) relocates it.
#include "cg1/packedtexture.h"
#include "game/raceobj.h"               // g_race.trackList

// 0x00032DC0 = SetupFlareA (src/render/render_006.cpp; edi = dir, eax = colour, stack: height, size): sets up the
// sun flare. The callers pass their `colour` local (the entry's sun direction, CEnvEntry::m_sunDir) as `p`, which
// SetupFlareA transforms by the view matrix, and their `pos` local (CEnvironment::m_sunColour, w = m_30) as `a`,
// which it scales by 128 into the flare colour. esc656: the two fields had each other's names (m_color /
// m_sunDir), hence the locals' names; BlendEnvSun 0x189C40 writes a direction into the entry. esc230: the callers
// call SetupFlareA itself (the B3_MVP-only SpawnFlare forwarder was a trap in the final link);
// SetupFlareA(p = EDI = `colour`, a = EAX = `pos`, height, size = CEnvironment::m_90, a float).
void SetupFlareA(const CVec4 *p, const CVec4 *a, float height, float size);  // 0x00032DC0 (render/flare.h)

// FUNCTION: 0x00188880
void CEnvironment::FixupPointers()
{
    if (m_98 != 0) {
        m_98 = m_98 + (int)this;
        ((CPackedTexture *)m_98)->Fixup();
    }
    if (m_9C != 0) {
        m_9C = m_9C + (int)this;
        ((CPackedTexture *)m_9C)->Fixup();
    }
    if (m_A0 != 0) {
        m_A0 = m_A0 + (int)this;
        ((CPackedTexture *)m_A0)->Fixup();
    }
    if (m_A4 != 0) {
        m_A4 = m_A4 + (int)this;
        ((CPackedTexture *)m_A4)->Fixup();
    }
}

// The four SpawnFlare callers 0x189150/0x188EE0/0x188F80/0x189040: their scheduling (entry address `shl; add`
// early and `add 0xb0` late, pos.w held in XMM0 past the pushes) follows how SpawnFlare reads its blocks. esc226:
// with a copy of SetupFlareA's real body as the harness stand-in (out-of-line TransformDirection of `dir` first,
// `colour` read as __m128 only on the r.z > 0.01 branch) and `m_entries[m_130]` indexed directly (no entry
// pointer local, as SpawnFlareB already had), all four MATCH.
// FUNCTION: 0x00189150
void CEnvironment::SpawnSunFlare()
{
    if (m_14C && m_13C) {
        CVec4 pos;
        pos.x = m_sunColour[0];
        pos.y = m_sunColour[1];
        pos.z = m_sunColour[2];
        pos.w = m_entries[m_130].m_30;
        CVec4 colour = m_entries[m_130].m_sunDir;
        SetupFlareA(&colour, &pos, 12.0f, m_90);
    }
}

// Fields of CEnvironment that environment.h still hides in padding.
template <class T> static inline T &EnvField(CEnvironment *e, int offset)
{
    return *(T *)((char *)e + offset);
}

// The nine sun keys (.rdata 0x003A3F80): {azimuth-ish, elevation-ish, scale}; placeholder meaning.
extern const float g_envSunKeys[9][3] = {
    { 100.0f, 30.0f, 1.0f },
    { -25.0f, 28.0f, 1.0f },
    { -80.0f, 28.0f, 1.0f },
    { -168.0f, 25.0f, 0.8f },
    { 0.0f, 20.0f, 1.1f },
    { 30.0f, 25.0f, 0.6f },
    { 90.0f, 25.0f, 0.6f },
    { -130.0f, 20.0f, 1.05f },
    { 8.9f, 20.0f, 0.8f },
};

// The object at 0x3F9CC0 is the derived status table (vtable 0x3AAE48; its full declaration is in
// src/gamemodes/C_vt_003AAE48.cpp). LoadStep calls its TryLock 0x23870 / GetValue 0x23B00 directly. Declared
// as the base CStatusTable, the compiler binds the calls to the base slots 0x19110 / 0x196F0 instead (the
// object's static type is known), which have no type-4 lock: in the MVP build enviro.dat never loaded.
// b3x: all the overrides are declared: a vtable the link builds from this declaration held the base's slots 2 and 4.
struct C_vt_003AAE48 : CStatusTable
{
    virtual void V00();                         // 0x00022F60
    virtual void V01();                         // 0x000237D0
    virtual void Update();                      // 0x00023800
    virtual int TryLock(int type, int index);   // 0x00023870
    virtual void SetDone(int type, int index);  // 0x000239E0
    virtual int GetValue(int type);             // 0x00023B00
};
extern C_vt_003AAE48 g_statusTable;     // 0x003F9CC0
#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0
extern int g_sunTexA, g_sunTexC, g_sunTexB;   // 0x0045BC10 / 0x0045D118 / 0x0045D11C (placeholder names)

// Streams "<track>enviro.dat" through the status table's type-4 buffer and installs it (state
// machine at +0x140; the file is relocated in place: FixupPointers runs on the loaded block).
// Returns true when the state is settled.
// f38o 23 -> MATCH (docs/research/batches/f38o.md): (1) m_9C read into a local before the three sun texture stores
// and passed on to SetFlareTextures (the game loads 98 / A0 / 9C up front and pushes the kept EAX; 23 -> 15);
// (2) in the m_entries loop the two vectors are indexed on the member array and only the ints go through an entry
// pointer: the loop walker's base is the second reference with a non-zero offset from the entry pointer, so it
// lands on vals[1] (+0x24) as in the game (15 -> 0). Levers kept from earlier rounds: the track id through a
// `const CgsID &` (f10c), the 1/480 store after the four zero stores (esc626), `else if (m_A4 == 0)` as its own arm
// and path[0x100] scoped to case 2 (esc509), `dir->v = (-*dir).v` and `->v = ->v` copies (esc425); the driver does
// not escape &g_sunTexB (esc567).
// FUNCTION: 0x001888f0 ?LoadStep@CEnvironment@@QAE_NXZ
bool CEnvironment::LoadStep()
{
    switch ((*(int *)((char *)this + 0x140))) {
    case 1:
    case 0x18:
        if ((*(unsigned *)((char *)this + 0x144)) > 0 || m_14C == true)
            return true;
        m_14C = false;
        (*(int *)((char *)this + 0x140)) = 2;
        return false;
    case 2: {
        char path[0x100];
        int buffer = g_statusTable.TryLock(4, 0);
        (*(int *)((char *)this + 0x148)) = buffer;
        if (!buffer)
            return false;
        if ((g_raceState.f10 | g_raceState.f0c) == 0)
            g_game.trackList.GetTrackPath(path, 0xC4BD5916359D4000ui64);
        else
            g_game.trackList.GetTrackPath(path, g_game.trackList.ids[g_game.trackList.Find(*(CgsID *)&g_raceState.f0c)]);
        strcat(path, "enviro.dat");
        (*(int *)((char *)this + 0x144)) = g_loadQueue.Load(path, &m_14C, (void *)(*(int *)((char *)this + 0x148)), g_statusTable.GetValue(4));
        (*(int *)((char *)this + 0x140)) = 3;
    }
    // fall through
    case 3: {
        if (!m_14C)
            return false;
        (*(int *)((char *)this + 0x144)) = 0;
        ((CEnvironment *)(*(int *)((char *)this + 0x148)))->FixupPointers();
        *(CEnvHeader *)this = *(CEnvHeader *)(*(int *)((char *)this + 0x148));
        (*(int *)((char *)this + 0x148)) = 0;
        CVec4 *dir = (CVec4 *)((char *)this + 0x80);
        dir->v = (-*dir).v;
        (*(float *)((char *)this + 0x90)) = (float)*(int *)&g_graphicsManager * (*(float *)((char *)this + 0x90));
        (*(int *)((char *)this + 0x140)) = 0x16;
    }
    // fall through
    case 0x16:
        {
            int texB = m_9C;    // f38o: read once, before the stores, and passed on to SetFlareTextures below
            g_sunTexA = m_98;
            g_sunTexC = m_A0;
            g_sunTexB = texB;
            const CgsID &track = *(CgsID *)&g_raceState.f0c;
            if (track == 0xC4BDA62031BD4000ui64 || track == 0xC4BDA62031E45000ui64 ||
                track == 0x67E63A1B0EBD4000ui64 || track == 0x67E63A1B0EE45000ui64) {
                m_13C = false;
            } else if (m_A4 == 0) {
                m_13C = false;
            } else {
                SetFlareTextures(g_hudTextures->Find("sunblob"), m_A4, (void *)texB);
                m_13C = true;
            }
        }
        (*(float *)((char *)this + 0x134)) = 0.0f;
        m_98 = 0;
        m_9C = 0;
        m_A0 = 0;
        m_A4 = 0;
        (*(float *)((char *)this + 0x138)) = 0.00208333344f;   // 1/480 (0x3B088889 at 0x3B2034; esc208: was 0.00208333f)
        // f38o: the two vectors are indexed on the member array, only the ints go through an entry pointer: the
        // game's walker then points at vals[1] (+0x24). SEntryView stands in for the CEnvEntry fields
        // include/world/environment.h does not name yet (v10 at +0x10, vals at +0x20).
        struct SEntryView { CVec4 sunDir; CVec4 v10; int vals[8]; };
        for (int i = 0; i < 2; i++) {
            m_entries[i].m_sunDir.v = ((CVec4 *)((char *)this + 0x80))->v;
            ((SEntryView *)m_entries)[i].v10.v = ((CVec4 *)this)->v;
            SEntryView *e = (SEntryView *)&m_entries[i];
            for (int k = 0; k < 8; k++)
                e->vals[k] = (*(int *)((char *)this + 0x10 + k * 4));
        }
        (*(int *)((char *)this + 0x140)) = 0x17;
        return true;
    }
    return true;
}

// 0x00 .. 0xB0 of the loaded file image.
// FUNCTION: 0x00188c00 ??4CEnvHeader@@QAEAAU0@ABU0@@Z
CEnvHeader &CEnvHeader::operator=(const CEnvHeader &o)
{
    v00 = o.v00;
    f10 = o.f10;
    f14 = o.f14;
    f18 = o.f18;
    f1C = o.f1C;
    f20 = o.f20;
    f24 = o.f24;
    f28 = o.f28;
    f2C = o.f2C;
    v30 = o.v30;
    f40 = o.f40;
    f44 = o.f44;
    f48 = o.f48;
    f4C = o.f4C;
    f50 = o.f50;
    f54 = o.f54;
    f58 = o.f58;
    f5C = o.f5C;
    v60 = o.v60;
    v70 = o.v70;
    v80 = o.v80;
    f90 = o.f90;
    f94 = o.f94;
    f98 = o.f98;
    f9C = o.f9C;
    fA0 = o.fA0;
    fA4 = o.fA4;
    fA8 = o.fA8;
    fAC = o.fAC;
    return *this;
}

// The game calls CVec4::Normalise out of line here; inline_depth(0) reproduces that.
#pragma inline_depth(0)
// FUNCTION: 0x00188cf0
// The entry push esi comes from a deleted aligned temporary. i8t: a CVec4 (16-class), not the 8-aligned one of esc160
// (CONV_ALIGN_NEED): that made CB3World::Release 0x1AA990 pad for this call in the whole-program link (14), the CVec4 does not (0).
void CEnvironment::ResetLighting()
{
    if (g_localOwnerId == 0)
        g_3FA5E4 = 2;
    else if (g_localOwnerId == 2)
        g_3FA66C = 2;
    else
        g_3FA65C = 2;
    CONV_ALIGN16_OBJ();
    m_14C = false;
    m_13C = false;
    CVec4 *dir = (CVec4 *)((char *)this + 0x80);
    dir->x = 1.0f;
    dir->y = 1.0f;
    dir->z = 1.0f;
    dir->Normalise();
    ((CVec4 *)((char *)this + 0xB0))->v = dir->v;
    ((CVec4 *)((char *)this + 0xF0))->v = dir->v;
    *(int *)((char *)this + 0x140) = 0x18;
}
#pragma inline_depth()

// FUNCTION: 0x001899d0
void EnvTintUS(const CVec4 *pos, CEnvEntry *entry)
{
    float x = pos->x;
    float z = pos->z;
    int to, from;
    float t;
    if (x > 0.0f) {
        to = 0;
        from = 1;
        if (z > 1700.0f) {
            if (x > 3575.0f)
                t = 1.0f;
            else if (x > 3410.0f)
                t = (z - 2009.0f) * 0.00775193796f;
            else
                t = 0.0f;
        } else {
            t = (x - 3415.0f) * 0.00408163248f;
        }
    } else {
        from = 2;
        to = 1;
        if (z > 1350.0f)
            t = 1.0f;
        else
            t = (x - -700.0f) * 0.0025f;
    }
    BlendEnvSun(g_envSunKeys[from], g_envSunKeys[to], t, entry);
}

static inline float EnvIdentity(float v) { return v; }

// FUNCTION: 0x00189a90
void EnvTintEU(const CVec4 *pos, CEnvEntry *entry)
{
    float x = pos->x;
    float z = pos->z;
    int to, from;
    float t;
    if (x < -3000.0f) {
        from = 3;
        to = 2;
        if (x < -3750.0f)
            t = (z - 574.0f) * 0.00641025649f;
        else
            t = (z - 442.0f) * 0.00925925933f;
    } else if (x < -1750.0f) {
        from = 2;
        to = 1;
        if (z > 600.0f) {
            if (x < -1890.0f)
                t = 0.0f;
            else
                t = (z - 1105.0f) * -0.0073529412f;
        } else {
            t = (x - -2121.0f) * 0.00290697673f;
        }
    } else {
        from = 1;
        to = 0;
        if (z > g_k3A2928) {
            if (x < 1450.0f) {
                t = 0.0f;
            } else if (x > 1600.0f) {
                t = 1.0f;
            } else {
                static float dx = EnvIdentity(33.0f);
                static float dz = EnvIdentity(-35.0f);
                t = ((z - 796.0f) * dz + (x - 1500.0f) * dx) / (dz * dz + dx * dx);
            }
        } else {
            t = (x - 1100.0f) * 0.001f;
        }
    }
    BlendEnvSun(g_envSunKeys[3 + from], g_envSunKeys[3 + to], t, entry);
}

// FUNCTION: 0x00189c40 ?BlendEnvSun@@YAXPBM0MPAUCEnvEntry@@@Z
// f38d 13 -> MATCH: the four results as named floats, declared sinAz, sinEl, cosEl, cosAz. A float local copied from
// a field of the returned vector is forwarded into its single use; in a product of two such locals the one DEFINED
// LATER is the register (destination) operand and the earlier one the memory operand, unless the earlier one has
// another use: cosAz (after cosEl) is loaded and multiplied by the kept cosEl, sinAz (before cosEl) is the memory
// operand of the in-place `mulss cosEl,[sinAz]`. Source store order x, y, z comes out x, z, y. cosEl before sinAz or
// no sinAz local: 14; cosAz before cosEl: 6; the old `cw` local alone: 13 in every operand order.
// History: esc344 67 -> 13: the cause was the
// stand-in: LTCG tracks exactly which XMM registers a known callee writes, and the SinCosVec2 stand-in (driver) now
// clobbers XMM1-7 with __asm so `extra` is kept in its stack slot across the call as in the game; extra stored last,
// w through a local, z = w * x. Left: the game computes z (w * x in place) before storing x and stores z before y
// (ours x, y, z: tried y-load-first, z-first, `cw *= x`, xzy/xyz orders). Earlier note: the game
// keeps keeps `extra` in the key's stack slot across the SinCosVec2 call and loads the deg->rad constant into XMM2; ours keeps extra in XMM2 and shares a 0x10 frame instead of 0x20; tried: struct/float[3]/CVec4/memcpy key, const-ref inline helper, `CVec4 sc = f()`, volatile z or volatile member, extra stored before the call, extra stored after the call (69), key through a pointer (67, same), float key[3] array (99); suspect: SinCosVec2 is a header inline in the game (0x48C00 expands it) so its out-of-line COMDAT copy clobbers all XMM; the harness stand-in is a plain function that only touches XMM0: make it a COMDAT inline under inline_depth 0 in the driver; best score 67)
// f7a: the game multiplies w in place by sc.x from memory (`mulss xmm0,[x]`) BEFORE the x store; ours always loads
// sc.x after that store and multiplies it by the kept w. 13 more forms: dx/dz locals stored x,z,y (13) or x,y,z
// (14), `cw *= sc.x` with a named y (13), no cw local in four operand orders (13-19), a CVec4 * for the entry (13),
// `sc.y *= cw; sc.x *= cw` (16), a CVec4 local for the direction (16).
// Blends two sun keys (azimuth, elevation in degrees, and a third value) by t (t <= 0 gives `from`, t >= 1 gives
// `to`) and stores the sun direction (cos az * cos el, sin el, sin az * cos el) and the third value into the entry.
// (A real function: EnvTintUS/EU/UpdateRacerTint tail-jump to it.)
void BlendEnvSun(const float *from, const float *to, float t, CEnvEntry *entry)
{
    struct SSunKey { float az, el, extra; } key;
    if (t <= 0.0f) {
        key = *(const SSunKey *)from;
    } else if (t >= 1.0f) {
        key = *(const SSunKey *)to;
    } else {
        key.az = LerpF(from[0], to[0], t);
        key.el = LerpF(from[1], to[1], t);
        key.extra = LerpF(from[2], to[2], t);
    }
    CVec4 sc;
    sc = SinCosVec2(key.az * DEG_TO_RAD, key.el * DEG_TO_RAD);
    float sinAz = sc.x, sinEl = sc.z, cosEl = sc.w, cosAz = sc.y;
    entry->m_sunDir.x = cosAz * cosEl;
    entry->m_sunDir.y = sinEl;
    entry->m_sunDir.z = sinAz * cosEl;
    *(float *)((char *)entry + 0x2C) = key.extra;
}

// ---- 0x001891F0: the sky-gradient picture for this view ----
#include "core/maths.h"                 // Sqrt (the sqrtss-through-memory form)
#include "world/worldenv.h"             // g_pickupState
// D3DDevice_SetRenderTarget 0x0034CBF0 and D3DResource_Release 0x0034C8A0 are d3d8ltcg.lib code (d3d8.h).
void PushEffectTarget();                                          // 0x00032810 (src/render/render_004.cpp)
void HudBeginBatch();                                               // 0x001C72F0
void HudEndBatch();                                                 // 0x001C6F30
void __stdcall EnvDirToAngle(float *angle, const float *dir, float *radial);   // 0x00189660 (below)
extern int g_sunTexA;                                               // 0x0045BC10 (sun/sky texture)
extern D3DSurface *g_effectSavedTarget;                             // 0x004A1D08
extern D3DSurface *g_effectSavedDepth;                              // 0x004A1D0C
// The last band's v values: two file-scope floats after g_environment (XCU 0x2C7868 / 0x2C7888), read by
// absolute address at 0x18950D / 0x189557.
extern float g_envSkyBandVLo;                                       // 0x0060E1C0
extern float g_envSkyBandVHi;                                       // 0x0060E1C4

// this=EAX (g_environment). When the sky is on, renders into the effect target a 64x32 2D picture from the
// sky texture: a time-of-day column, 13 bands whose v follows the sun's radial value (EnvDirToAngle of the
// current entry's sun direction) and a second column; then restores the saved render target.
// FUNCTION: 0x001891f0 ?PrepareView@CEnvironment@@QAEXXZ
// w51m 184 -> MATCH (harness). Three levers: (1) the band loop's second half writes through two element pointers
// (`CVec2 *cp = &corners[2 * i - 1], *up = &uvs[2 * i - 1]`): VC then strength-reduces them to the game's two base
// registers (corners - 4, uvs - 4) next to the IV (eax = 16 * i - 4), and the pointer references also rank the
// arrays in the game's frame order (corners 0x50, uvs 0x120; declaration order never moved them, the references
// do: the tail's `CVec2 *ul = &uvs[k + 1]` is the one that flipped them, and `cl = &corners[k]` fixes the store
// order of the tail); (2) `int k = 0` declared before `u1`/`v` (the game's `xor edi,edi` sits beside the first
// Sqrt(0.0f) set-up: k then takes EDI and the esi/edi pushes appear); (3) `g_2dBatchCount > 0` (unsigned: jbe).
// Older: w49ae 197 -> 184 counted band-pair loop with a separate float counter k (`k += 2; y = (float)k`);
// esc553 g_2dBoundTexture escapes in the driver (stored before the palette byte is read); esc429 `if (!track) u = c;`,
// `> 0` palette test (jbe).
void CEnvironment::PrepareView()
{
    C2DColour colour = { 0.5f, 0.5f, 0.5f, 1.0f };
    CVec2 origin;
    origin.x = 0.0f;
    origin.y = 0.0f;
    if (!m_14C)
        return;
    CVec4 sunDir = *(CVec4 *)&m_entries[m_130];
    PushEffectTarget();
    C2DTexture *tex = (C2DTexture *)g_sunTexA;
    if (tex) {
        g_2dBoundTexture = tex;
        if (*((unsigned char *)tex + 0x69) > 0)
            D3DDevice_SetPalette(0, tex->palette);
    } else {
        g_2dBoundTexture = 0;
    }
    HudBeginBatch();
    Set2DStateA(3);
    Set2DMode(3);
    // u of the time-of-day column: the first racer's clock over the track record's +8 (g_pickupState[0]).
    char *track = *(char **)&g_pickupState[0];
    float u;
    if (!track)
        u = 0.015625f;
    else
        u = ((float)*(int *)((char *)&g_raceState.racerPool[0] + 0x141c) + *(float *)((char *)&g_raceState.racerPool[0] + 0x1418))
            / (float)*(int *)(track + 8) * 0.46875f + 0.015625f;
    CVec2 corners[26];
    CVec2 uvs[26];
    corners[0].x = 0.0f; corners[0].y = 0.0f; corners[1].x = 64.0f; corners[1].y = 32.0f;
    uvs[0].x = u; uvs[0].y = 0.015625f; uvs[1].x = u; uvs[1].y = 1.015625f;
    Draw2DRects(&colour, &origin, corners, 1, uvs);
    float radial;
    float u0;
    {
        float angle;
        EnvDirToAngle(&angle, (const float *)&sunDir, &radial);
        u0 = 15.5f - angle;
    }
    int k = 0;
    float u1 = u0 + 1.0f;
    float v = (0.5f - (1.0f - Sqrt(0.0f) - radial)) * 24.0f;
    if (v > 24.0f)
        v = 24.0f;
    Set2DMode(7);
    // esc429: the game indexes the arrays by k (corners[k] after the loop: `[esp+edi*8+0x54]`) and
    // carries (float)k from one band to the next in XMM1.
    float y = 0.0f;
    int i = 0;
    while (i < 12) {
        corners[2 * i].x = 0.0f;
        corners[2 * i].y = y;
        uvs[2 * i].x = u0;
        uvs[2 * i].y = v * 0.03125f;
        i++;
        k += 2;
        y = (float)k;
        float r = Sqrt(y * 0.041666668f);
        v = (0.5f - (1.0f - r - radial)) * 24.0f;
        if (v > 24.0f)
            v = 24.0f;
        CVec2 *cp = &corners[2 * i - 1];
        CVec2 *up = &uvs[2 * i - 1];
        cp->x = 64.0f;
        cp->y = y;
        up->x = u1;
        up->y = v * 0.03125f;
    }
    CVec2 *cl = &corners[k];
    cl->y = 24.0f;
    uvs[k].y = g_envSkyBandVLo;
    cl->x = 0.0f;
    corners[k + 1].x = 64.0f;
    corners[k + 1].y = 32.0f;
    uvs[k].x = u0;
    CVec2 *ul = &uvs[k + 1];
    ul->x = u1; ul->y = g_envSkyBandVHi;
    Draw2DRects(&colour, &origin, corners, 13, uvs);
    Set2DMode(4);
    corners[0].x = 0.0f; corners[0].y = 0.0f; corners[1].x = 64.0f; corners[1].y = 32.0f;
    uvs[0].x = u + 0.5f; uvs[0].y = 0.015625f; uvs[1].x = u + 0.5f; uvs[1].y = 1.015625f;
    Draw2DRects(&colour, &origin, corners, 1, uvs);
    if (g_2dBatchCount > 0)
        Flush2D();
    HudEndBatch();
    D3DDevice_SetRenderTarget(g_effectSavedTarget, g_effectSavedDepth);
    D3DResource_Release((D3DResource *)g_effectSavedTarget);
    if (g_effectSavedDepth)
        D3DResource_Release((D3DResource *)g_effectSavedDepth);
}

// 0x00189660 (eax = direction, ecx = angle out, stack: radial out): maps a unit direction to a
// radial value from y and a "diamond" angle (0..1 round the compass) from x,z.
// The 2-argument helper is inline-asm atan2 (core/maths.h ATan2: fpatan through stack slots).
// Parameter order angle, dir, radial: both game call sites (0x18937E, 0x3346A) load dir (EAX) before
// angle (ECX), the right-to-left order of this declaration (match_m13).
// FUNCTION: 0x00189660
void __stdcall EnvDirToAngle(float *angle, const float *dir, float *radial)
{
    float y = dir[1];
    float r;
    if (y >= 0.0f) {
        float s = Sqrt(1.0f - dir[1]);
        r = 1.0f - s;
    } else {
        float s = Sqrt(dir[1] + 1.0f);
        r = s - 1.0f;
    }
    float a;
    if (dir[2] >= 0.0f) {
        if (dir[0] >= 0.0f) {
            if (dir[0] > dir[2])
                a = ATan2(dir[2], dir[0]) * 0.159154937f;
            else
                a = 0.25f - ATan2(dir[0], dir[2]) * 0.159154937f;
        } else {
            if (dir[2] > 0.0f - dir[0])
                a = ATan2(0.0f - dir[0], dir[2]) * 0.159154937f + 0.25f;
            else
                {
                float yy = dir[2];
                a = 0.5f - ATan2(yy, 0.0f - dir[0]) * 0.159154937f;
            }
        }
    } else if (0.0f > dir[0]) {
        if (dir[2] > dir[0])
            a = ATan2(0.0f - dir[2], 0.0f - dir[0]) * 0.159154937f + 0.5f;
        else
            a = 0.75f - ATan2(0.0f - dir[0], 0.0f - dir[2]) * 0.159154937f;
    } else {
        if (0.0f - dir[2] > dir[0])
        {
            float xx = dir[0];
            a = ATan2(xx, 0.0f - dir[2]) * 0.159154937f + 0.75f;
        }
        else
            a = 1.0f - ATan2(0.0f - dir[2], dir[0]) * 0.159154937f;
    }
    *radial = r;
    *angle = a;
}

// FUNCTION: 0x00189940
void UpdateRacerTint(CEnvironment *env, int racer)
{
    CEnvEntry *entry = (CEnvEntry *)((char *)env + 0xB0 + racer * 0x40);
    CVec4 pos;
    pos = *(const CVec4 *)((char *)&g_raceState.racerPool[racer] + 0x40);
    // f0c, f10: the track ID (read in the call: a CgsID local loads the words in the other order)
    switch (g_game.trackList.GetRegion(*(const CgsID *)&g_raceState.f0c)) {
    case REGION_AS: {
        float t = (pos.z - 3290.0f) * 0.00714285718f;
        BlendEnvSun(g_envSunKeys[7], g_envSunKeys[8], t, entry);
        break;
    }
    case REGION_EU:
        EnvTintEU(&pos, entry);
        break;
    case REGION_US:
        EnvTintUS(&pos, entry);
        break;
    }
}

// FUNCTION: 0x00188d70 (esc49: UpdateRacerTint 0x189940 declared (env, racer) so racer=EAX is set up before env=EDX, as at the game's only call 0x188DE3)
void CEnvironment::Update(float dt)
{
    float t = EnvField<float>(this, 0x138) * dt + EnvField<float>(this, 0x134) + 1.0f;
    EnvField<float>(this, 0x134) = t - (float)(int)t;
    bool tint = g_raceState.pad15[0] || g_raceState.pointToPoint;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        if (tint)
            UpdateRacerTint(this, i);
        *(int *)((char *)&g_graphicsManager + 0x260 + i * 0xA0) = EnvField<int>(this, 0xD0 + i * 0x40);
    }
}

// FUNCTION: 0x00188e10
void CEnvironment::DrawEffect()
{
    if (m_14C) {
        float t = EnvField<float>(this, 0x134);
        unsigned __int64 flags = g_playerFlows[m_130].m_flags;
        if ((flags & 0x10) || (flags & 8)) {
            if (t >= 0.75f)
                t -= 0.75f;
            else
                t += 0.25f;
        }
        float c[4];
        c[0] = 0.5f;
        c[1] = 1.0f;
        c[2] = 1.0f;
        c[3] = t * 2.0f;
        D3DDevice_SetVertexShaderConstant1(0x60, c);
        BeginEffectPass();
        DrawEffectStrip(0);
        DrawEffectStrip(1);
        EndEffectPass();
    }
}

// FUNCTION: 0x00188ee0 (esc226: MATCH with the faithful SpawnFlare stand-in, see 0x189150)
void CEnvironment::SpawnFlareA()
{
    if (m_14C && m_13C) {
        CVec4 pos;
        pos.x = m_sunColour[0];
        pos.y = m_sunColour[1];
        pos.z = m_sunColour[2];
        pos.w = m_entries[m_130].m_30;
        CVec4 colour = m_entries[m_130].m_sunDir;
        SetupFlareA(&colour, &pos, 12.0f, m_90);
        FlushFlareA();
    }
}

// FUNCTION: 0x00188f80 (esc226: MATCH with the faithful SpawnFlare stand-in, see 0x189150)
void CEnvironment::SpawnFlareB()
{
    if (m_14C && m_13C) {
        CVec4 pos;
        pos.x = m_sunColour[0];
        pos.y = m_sunColour[1];
        pos.z = m_sunColour[2];
        pos.w = m_entries[m_130].m_30;
        CVec4 colour = m_entries[m_130].m_sunDir;
        colour.y = g_flareGreenLift + colour.y;
        SetupFlareA(&colour, &pos, 12.0f, m_90);
        FlushFlareB();
    }
}

// One effect strip between the pass set-up and restore. A wrapper with no aligned object keeps the strip's EBX
// mode argument direct under the 16-aligned DrawEffectsAndFlare (RULES esc44).
static __forceinline void DrawEffectStripPass(int mode)
{
    BeginEffectPass();
    DrawEffectStrip(mode);
    EndEffectPass();
}

// EntityMgr_Prepare calls 0x189040 between PushRenderTarget(1) and the restore (mvp_loop29), so DrawEffectStrip(6)
// draws the mirrored sky (ReflectView) into the 128x128 water reflection texture m_blurTextures[1] (gm+0x870,
// surface gm+0x880). The water mask pass (SetBlurPassStates 0x39D60) samples that texture in screen space. As a
// trap the texture stayed black, and every lake drew black: the thin black band along the horizon while driving.
// FUNCTION: 0x00189040 (esc226: MATCH with the faithful SpawnFlare stand-in, see 0x189150)
// Screen effect pass (the pulsing overlay strip), then the sun flare quad, then the second strip.
void CEnvironment::DrawEffectsAndFlare()
{
    if (m_14C) {
        {
            CVec4 c;
            c.x = 0.5f;
            c.y = 1.0f;
            c.z = 1.0f;
            c.w = EnvField<float>(this, 0x134) * 2.0f;
            D3DDevice_SetVertexShaderConstant1(0x60, &c);
            DrawEffectStripPass(6);
        }
        if (m_13C) {
            CVec4 pos;
            pos.x = m_sunColour[0];
            pos.y = m_sunColour[1];
            pos.z = m_sunColour[2];
            pos.w = m_entries[m_130].m_30;
            CVec4 colour = m_entries[m_130].m_sunDir;
            SetupFlareA(&colour, &pos, 12.0f, m_90);
            FlushFlareB();
        }
        DrawEffectStripPass(5);
    }
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
CEnvironment g_environment;                              // 0x0060e040
// ==== end datadefs ====

// FUNCTION: 0x00188750
void CScreenFade::Update()
{
    m_time += (float)g_audio4D53AC * g_timeStep;
    if (m_mode == 1) {
        float x = m_time / m_duration;
        CVec4 colour;
        colour.x = 1.0f;
        colour.y = 1.0f;
        colour.z = 1.0f;
        float a;
        if (0.5f > x)
            a = x * 2.0f;
        else
            a = 1.0f - (x - 0.5f) * 2.0f;
        if (m_time >= m_duration) {
            a = 0.0f;
            m_mode = 0;
        }
        colour.w = a * 0.8f;
        g_graphicsManager.DrawScreenQuad(&colour, 1);
    } else if (m_mode == 2) {
        float a = 1.0f;
        if (!(0.125f > m_time)) {
            float k = (m_duration - m_time) * (1.0f / m_duration);
            a = k * k * k;
        }
        if (m_time >= m_duration) {
            a = 0.0f;
            m_mode = 0;
        }
        CVec4 colour;
        colour.x = 1.0f;
        colour.y = 1.6f;
        colour.z = 2.0f;
        colour.w = a;
        g_graphicsManager.DrawScreenQuad(&colour, 1);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
int g_3FA5E4;                                            // 0x003FA5E4
int g_3FA65C;                                            // 0x003FA65C
int g_3FA66C;                                            // 0x003FA66C
float g_flareGreenLift = 0.3f;                           // 0x0041A55C
int g_sunTexA;                                           // 0x0045BC10
int g_sunTexC;                                           // 0x0045D118
int g_sunTexB;                                           // 0x0045D11C
float g_envSkyBandVLo = StartValue(0.765625f);           // 0x0060E1C0
float g_envSkyBandVHi = StartValue(1.015625f);           // 0x0060E1C4
// ==== end of data ====
