// Track environment (config/tu_split.csv tu 483, 0x188750-0x189D50, .CRT$XCU segment 464; header
// blocks H1 H2 H3 H5 H4). A set of small classes: the lighting/flash effects and CEnvironment.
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

// 0x00032DC0 (eax = position, edi = colour, stack: size, id): spawns a lens flare.
void SpawnFlare(const CVec4 *colour, const CVec4 *pos, float size, int id);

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

// esc223 (all four SpawnFlare callers 0x189150/0x188EE0/0x188F80/0x189040): the scheduling follows the SpawnFlare
// stand-in: reading pos's four dwords too gave 52/50/8/42, `__m128` reads like the real SetupFlareA 63/61/23/71
// (from 33/33/31/26); per render_006.cpp our `pos` (EAX) is SetupFlareA's colour*128 block and `colour` (EDI) its
// direction. Next: a faithful stand-in or the real 0x32DC0 body.
// FUNCTION: 0x00189150 (NONMATCHING scheduling only, same as SpawnFlareA 0x188EE0: entry address fused into lea [ecx+eax+0xb0] where the game does shl; add eax early and add 0xb0 late, pos.w stored at once where the game sinks it after the pushes; tried: copy-construct colour instead of assign 56->33, m_entries[m_130] twice 41, colour copy before pos.w 57, inline helper taking colour/w 33; suspect: SpawnFlare stand-in vs real SetupFlareA 0x32DC0, which treats the EAX block as the colour times 128 and EDI as the direction, so our param names may be swapped; best score 33)
void CEnvironment::SpawnSunFlare()
{
    if (m_14C && m_13C) {
        const CEnvEntry *e = &m_entries[m_130];
        CVec4 pos;
        pos.x = m_sunDir[0];
        pos.y = m_sunDir[1];
        pos.z = m_sunDir[2];
        pos.w = e->m_30;
        CVec4 colour = e->m_color;
        SpawnFlare(&colour, &pos, 12.0f, m_90);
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
// Only the two overrides used here are declared; no vtable is emitted from this TU.
struct C_vt_003AAE48 : CStatusTable
{
    virtual int TryLock(int type, int index);   // 0x00023870
    virtual int GetValue(int type);             // 0x00023B00
};
extern C_vt_003AAE48 g_statusTable;     // 0x003F9CC0
extern CTexDict    *g_hudTextures;      // 0x004D1FE0
extern int g_sunTexA, g_sunTexC, g_sunTexB;   // 0x0045BC10 / 0x0045D118 / 0x0045D11C (placeholder names)

// Streams "<track>enviro.dat" through the status table's type-4 buffer and installs it (state
// machine at +0x140; the file is relocated in place: FixupPointers runs on the loaded block).
// Returns true when the state is settled.
#pragma inline_depth(0)
// FUNCTION: 0x001888f0 (NONMATCHING state machine, calls, strings and table layout match; differs in ESI/EDI homes in state 3 (game: EDI=0 constant, ESI=&this[0x80]; mine swapped) and in stack-slot layout (game overlays the operator- temp with path[], mine puts path 0x10 higher); tried: path size 0x100/0xF0, named dir local, GetTrackPath in each arm, f10|f0c order)
bool CEnvironment::LoadStep()
{
    char path[0xF0];
    switch ((*(int *)((char *)this + 0x140))) {
    case 1:
    case 0x18:
        if ((*(unsigned *)((char *)this + 0x144)) > 0 || m_14C == true)
            return true;
        m_14C = false;
        (*(int *)((char *)this + 0x140)) = 2;
        return false;
    case 2: {
        int buffer = g_statusTable.TryLock(4, 0);
        (*(int *)((char *)this + 0x148)) = buffer;
        if (!buffer)
            return false;
        if ((g_raceState.f10 | g_raceState.f0c) == 0)
            g_race.trackList.GetTrackPath(path, 0xC4BD5916359D4000ui64);
        else
            g_race.trackList.GetTrackPath(path, g_race.trackList.ids[g_race.trackList.Find(*(CgsID *)&g_raceState.f0c)]);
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
        *dir = -*dir;
        (*(float *)((char *)this + 0x90)) = (float)*(int *)&g_graphicsManager * (*(float *)((char *)this + 0x90));
        (*(int *)((char *)this + 0x140)) = 0x16;
    }
    // fall through
    case 0x16:
        g_sunTexA = m_98;
        g_sunTexC = m_A0;
        g_sunTexB = m_9C;
        {
            CgsID track = *(CgsID *)&g_raceState.f0c;
            if (track == 0xC4BDA62031BD4000ui64 || track == 0xC4BDA62031E45000ui64 ||
                track == 0x67E63A1B0EBD4000ui64 || track == 0x67E63A1B0EE45000ui64 || m_A4 == 0) {
                m_13C = false;
            } else {
                SetFlareTextures(g_hudTextures->Find("sunblob"), m_A4, (void *)m_9C);
                m_13C = true;
            }
        }
        (*(float *)((char *)this + 0x134)) = 0.0f;
        (*(float *)((char *)this + 0x138)) = 0.00208333344f;   // 1/480 (0x3B088889 at 0x3B2034; esc208: was 0.00208333f)
        m_98 = 0;
        m_9C = 0;
        m_A0 = 0;
        m_A4 = 0;
        for (int i = 0; i < 2; i++) {
            *(CVec4 *)((char *)&m_entries[i] + 0x00) = *(CVec4 *)((char *)this + 0x80);
            *(CVec4 *)((char *)&m_entries[i] + 0x10) = *(CVec4 *)this;
            for (int k = 0; k < 8; k++)
                *(int *)((char *)&m_entries[i] + 0x20 + k * 4) = (*(int *)((char *)this + 0x10 + k * 4));
        }
        (*(int *)((char *)this + 0x140)) = 0x17;
        return true;
    }
    return true;
}
#pragma inline_depth()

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
// esc160: the entry push esi needs an aligned entry: the function is NEED (CONV_ALIGN_NEED, a deleted 8-aligned
// temporary) and its game caller 0x14D80 is aligned and aligns for it (the driver's EnvResetProvider).
void CEnvironment::ResetLighting()
{
    if (g_localOwnerId == 0)
        g_3FA5E4 = 2;
    else if (g_localOwnerId == 2)
        g_3FA66C = 2;
    else
        g_3FA65C = 2;
    CONV_ALIGN_NEED(); // deleted 8-aligned temporary: 0x14D80 (aligned) aligns for this call (esc160)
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

// FUNCTION: 0x00189c40 ?BlendEnvSun@@YAXPBM0MPAUCEnvEntry@@@Z (NONMATCHING the game keeps `extra` in the key's stack slot across the SinCosVec2 call and loads the deg->rad constant into XMM2; ours keeps extra in XMM2 and shares a 0x10 frame instead of 0x20; tried: struct/float[3]/CVec4/memcpy key, const-ref inline helper, `CVec4 sc = f()`, volatile z or volatile member, extra stored before the call; suspect: SinCosVec2 is a header inline in the game (0x48C00 expands it) so its out-of-line COMDAT copy clobbers all XMM; the harness stand-in is a plain function that only touches XMM0: make it a COMDAT inline under inline_depth 0 in the driver; best score 67)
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
    *(float *)((char *)entry + 0x2C) = key.extra;
    CVec4 sc;
    sc = SinCosVec2(key.az * DEG_TO_RAD, key.el * DEG_TO_RAD);
    entry->m_color.x = sc.y * sc.w;
    entry->m_color.y = sc.z;
    entry->m_color.z = sc.x * sc.w;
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
// FUNCTION: 0x001891f0 ?PrepareView@CEnvironment@@QAEXXZ (NONMATCHING)
// Differs: the band loop (the game strength-reduces it over two base pointers with EDI = k and keeps u1/64.0 in
// registers; ours indexes by EAX/ECX with different XMM homes), frame 0x1ec vs 0x1e8, and the esi/edi pushes.
// The prologue, sun-direction copy, texture/palette block, the three Draw2DRects set-ups and the tail match in shape.
// Tried: angle in its own block scope (shares u1's slot as in the game), Set2DStateA/Set2DMode ESI stand-ins,
// pinned D3D stand-ins. Not tried: pointer-walk loop forms (permuter).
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
        if (*((unsigned char *)tex + 0x69))
            D3DDevice_SetPalette(0, tex->palette);
    } else {
        g_2dBoundTexture = 0;
    }
    HudBeginBatch();
    Set2DStateA(3);
    Set2DMode(3);
    // u of the time-of-day column: the first racer's clock over the track record's +8 (g_pickupState[0]).
    char *track = *(char **)&g_pickupState[0];
    float u = 0.015625f;
    if (track)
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
    float u1 = u0 + 1.0f;
    float v = (0.5f - (1.0f - Sqrt(0.0f) - radial)) * 24.0f;
    if (v > 24.0f)
        v = 24.0f;
    Set2DMode(7);
    int k = 0;
    for (int i = 0; i < 12; i++) {
        corners[2 * i].x = 0.0f;
        corners[2 * i].y = (float)k;
        uvs[2 * i].x = u0;
        uvs[2 * i].y = v * 0.03125f;
        k += 2;
        float r = Sqrt((float)k * 0.041666668f);
        v = (0.5f - (1.0f - r - radial)) * 24.0f;
        if (v > 24.0f)
            v = 24.0f;
        corners[2 * i + 1].x = 64.0f;
        corners[2 * i + 1].y = (float)k;
        uvs[2 * i + 1].x = u1;
        uvs[2 * i + 1].y = v * 0.03125f;
    }
    corners[24].x = 0.0f; corners[24].y = 24.0f; corners[25].x = 64.0f; corners[25].y = 32.0f;
    uvs[24].x = u0; uvs[24].y = g_envSkyBandVLo;
    uvs[25].x = u1; uvs[25].y = g_envSkyBandVHi;
    Draw2DRects(&colour, &origin, corners, 13, uvs);
    Set2DMode(4);
    corners[0].x = 0.0f; corners[0].y = 0.0f; corners[1].x = 64.0f; corners[1].y = 32.0f;
    uvs[0].x = u + 0.5f; uvs[0].y = 0.015625f; uvs[1].x = u + 0.5f; uvs[1].y = 1.015625f;
    Draw2DRects(&colour, &origin, corners, 1, uvs);
    if (g_2dBatchCount)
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
    switch (g_race.trackList.GetRegion(*(const CgsID *)&g_raceState.f0c)) {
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
        SetVSConstant1(0x60, c);
        BeginEffectPass();
        DrawEffectStrip(0);
        DrawEffectStrip(1);
        EndEffectPass();
    }
}

// FUNCTION: 0x00188ee0 (NONMATCHING layout and integer colour copy now = game; left: entry address fused into lea [ecx+eax+0xb0] where the game does shl; add eax early and add 0xb0 late, and pos.w stored at once where the game stores it after the pushes, colour.w load order; tried (sv61): copy-construct colour after pos.w (33, slots fixed), colour copy before pos.w (57), entry as char-arithmetic + 0xB0 (33), field-wise colour with pos.w in between (55), entry reference after pos.xyz (35); suspect: same scheduling as SpawnFlareB 0x188F80 / 0x189040, an inline current-entry accessor shape; best score 33)
void CEnvironment::SpawnFlareA()
{
    if (m_14C && m_13C) {
        const CEnvEntry *e = &m_entries[m_130];
        CVec4 pos;
        pos.x = m_sunDir[0];
        pos.y = m_sunDir[1];
        pos.z = m_sunDir[2];
        pos.w = e->m_30;
        CVec4 colour = e->m_color;
        SpawnFlare(&colour, &pos, 12.0f, m_90);
        FlushFlareA();
    }
}

// FUNCTION: 0x00188f80 (NONMATCHING scheduling only: the game holds pos.w in XMM0 across the colour copy and loads the green lift late, ours stores pos.w at once and adds the lift early; tried: entry pointer vs direct m_entries[], colour construct orders, += form, SpawnFlare(colour, pos) declaration order per R9b 4/4 sites (33->31, fixed the lea order); suspect: statement order of pos.w vs the colour copy; best score 31)
void CEnvironment::SpawnFlareB()
{
    if (m_14C && m_13C) {
        CVec4 pos;
        pos.x = m_sunDir[0];
        pos.y = m_sunDir[1];
        pos.z = m_sunDir[2];
        pos.w = m_entries[m_130].m_30;
        CVec4 colour = m_entries[m_130].m_color;
        colour.y = g_flareGreenLift + colour.y;
        SpawnFlare(&colour, &pos, 12.0f, m_90);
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
// FUNCTION: 0x00189040 (NONMATCHING only the flare block: slots now = game; left: our entry address fuses into lea [eax+esi+0xb0] where the game does shl; add esi; ... add 0xb0, and pos.w is stored at once where the game stores it after the pushes; tried (m10): pos/colour decl orders, colour as 4-aligned struct, CVec4 temporaries in the call, a 4-float ctor temp, one reused local for c and pos, unscoped c; (sv32): entry pointer e local (35->26), e as int arithmetic, e declared before/after pos.xyz, pos.w after the colour copy or via a float local (42), field-wise colour copy (54); suspect: an inline accessor/helper shape for the current entry, same as SpawnFlareA 0x188EE0; best score 26)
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
            SetVSConstant1(0x60, &c);
            DrawEffectStripPass(6);
        }
        if (m_13C) {
            CVec4 pos;
            pos.x = m_sunDir[0];
            pos.y = m_sunDir[1];
            pos.z = m_sunDir[2];
            const CEnvEntry *e = &m_entries[m_130];
            pos.w = e->m_30;
            CVec4 colour = e->m_color;
            SpawnFlare(&colour, &pos, 12.0f, m_90);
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
    m_time += (float)g_audio4D53AC * g_audio4AE1FC;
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
