// The sky and the sun of a track (CEnvironment): loading enviro.dat, the sky picture, the sun flare, the sun's direction by
// the place on the track; and the white flash over the whole screen (CScreenFlash).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include "core/rdataconst.h"
#include "world/environment.h"
#include "world/envlight.h"
#include "fx/screenflash.h"
#include "assets/idlist.h"
#include "game/racers.h"
#include "core/conv.h"
#include "race/playerflow.h"
#include "render/graphicsmgr.h"
#include "audio/soundmgr.h"
#include "game/memorymanager.h"
#include "frontend/screenload.h"
#include "track/texdict.h"
#include "render/flare.h"
#include "cg1/cgsid.h"
#include <string.h>

// The block at m_skyBackdropTex is a packed texture: CPackedTexture::Fixup (0x001C8E20) relocates it.
#include "cg1/packedtexture.h"
#include "render/carmeshdraw.h"
#include "game/b3game.h"                // g_game.trackList
#include "gamemodes/memorymanagerxbox.h"

// The file's own constants, in the game's order. Do not rename them: the names decide where the derived ones lie in memory.
const float krSunFlareSize = 12.0f;

const float krHorizonBaseY = 49.0f / 64.0f * krUnitScale;               // 0x0060E194 0.765625 49 of 64 texels
const float krSkyTexel = krUnitScale / 64.0f;                           // 0x0060E1B0 0.015625

// A constant the game's file also has; where it reads it is not known. Like the headers' inline functions this one only keeps it in the file.
inline float UnplacedConstants483(float r) { return r * krOneOverTwoPi; }
extern const float krSkyLevelY = 49.0f / 64.0f * krUnitScale;           // 0x0060E1C0 0.765625
extern const float krHorizonNearV = 65.0f / 64.0f * krUnitScale;        // 0x0060E1C4 1.01562 one texel past the end

// Sets up the sun flare (src/render/lensflare.cpp) from CEnvEntry::m_sunDir and CEnvironment::m_sunColour (w = m_flareAlpha).
void SetupSunFlare(const CVec4 *sunDir, const CVec4 *sunColour, float height, float size);  // 0x00032DC0 (render/flare.h)

// ---- 0x001891F0: the sky-gradient picture for this view ----
#include "core/maths.h"                 // Sqrt
#include "world/eventdata.h"            // g_trackDataTables
#include "camera/trackdata.h"

// ==== data this file owns ====
CEnvironment g_environment;                              // 0x0060e040
// ==== end of data ====

// FUNCTION: 0x00188750
// A flash over the whole screen: white, up and down again; or bluish, at full strength at first, then fading out.
void CScreenFlash::Update()
{
    m_time += (float)g_lastStepFrames * g_timeStep;
    if (m_mode == FLASH_WHITE) {
        float x = m_time / m_duration;
        CVec4 colour;
        colour.x = 1.0f;
        colour.y = 1.0f;
        colour.z = 1.0f;
        float a;
        if (krHalfFrame > x)
            a = x * 2.0f;
        else
            a = 1.0f - (x - 0.5f) * 2.0f;
        if (m_time >= m_duration) {
            a = 0.0f;
            m_mode = FLASH_NONE;
        }
        colour.w = a * 0.8f;
        g_graphicsManager.DrawScreenQuad(&colour, 1);
    } else if (m_mode == FLASH_BLUISH) {
        float a = 1.0f;
        if (!(0.125f > m_time)) {
            float k = (m_duration - m_time) * (1.0f / m_duration);
            a = k * k * k;
        }
        if (m_time >= m_duration) {
            a = 0.0f;
            m_mode = FLASH_NONE;
        }
        CVec4 colour;
        colour.x = 1.0f;
        colour.y = 1.6f;
        colour.z = 2.0f;
        colour.w = a;
        g_graphicsManager.DrawScreenQuad(&colour, 1);
    }
}

// FUNCTION: 0x00188880
void CEnvironment::FixupPointers()
{
    if (m_skyBackdropTex != 0) {
        m_skyBackdropTex = m_skyBackdropTex + (int)this;
        ((CPackedTexture *)m_skyBackdropTex)->Fixup();
    }
    if (m_skyViewTex != 0) {
        m_skyViewTex = m_skyViewTex + (int)this;
        ((CPackedTexture *)m_skyViewTex)->Fixup();
    }
    if (m_skyCubeTex != 0) {
        m_skyCubeTex = m_skyCubeTex + (int)this;
        ((CPackedTexture *)m_skyCubeTex)->Fixup();
    }
    if (m_flareTex != 0) {
        m_flareTex = m_flareTex + (int)this;
        ((CPackedTexture *)m_flareTex)->Fixup();
    }
}

// The nine sun keys (0x003A3F80): azimuth and elevation in degrees (see BlendEnvSun), and probably a scale. 0..2 are for the
// tracks in the USA, 3..6 for Europe, 7 and 8 for Asia.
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

// g_memoryManager (0x3F9CC0) must stay declared as the derived status table: LoadStep then calls its AcquireBlock 0x23870 / GetBlockSize
// 0x23B00 directly. Those of the base class (0x19110 / 0x196F0) have no type-4 lock, and enviro.dat would never load.
#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0
extern int g_skyBackdropTex, g_skyCubeTex, g_skyViewTex;   // 0x0045BC10 / 0x0045D118 / 0x0045D11C (drawn by render/skydome.cpp)
extern int g_skyBackdropTex;                                               // 0x0045BC10

// Streams "<track>enviro.dat" through the status table's type-4 buffer and installs it (state
// machine at +0x140; the file is relocated in place: FixupPointers runs on the loaded block).
// Returns true when the state is settled.
// Must stay: the track id through a reference, `else if (m_flareTex == 0)` as an arm of its own, and the order of the stores.
// FUNCTION: 0x001888f0 ?LoadStep@CEnvironment@@QAE_NXZ
bool CEnvironment::LoadStep()
{
    switch (m_loadState) {
    case LOADSTEP_BEGIN:
    case LOADSTEP_RELEASED:
        if (m_loadId > 0 || m_loaded == true)
            return true;
        m_loaded = false;
        m_loadState = ENVSTEP_QUEUE;
        return false;
    case ENVSTEP_QUEUE: {
        char path[0x100];
        CEnvironment *buffer = (CEnvironment *)g_memoryManager.AcquireBlock(4, 0);
        m_loadBuffer = buffer;
        if (!buffer)
            return false;
        if ((g_raceState.trackIdHi | g_raceState.trackIdLo) == 0)
            g_game.trackList.GetTrackPath(path, 0xC4BD5916359D4000ui64);
        else
            g_game.trackList.GetTrackPath(path, g_game.trackList.ids[g_game.trackList.Find(*(CgsID *)&g_raceState.trackIdLo)]);
        strcat(path, "enviro.dat");
        m_loadId = g_loadQueue.Load(path, &m_loaded, m_loadBuffer, g_memoryManager.GetBlockSize(4));
        m_loadState = ENVSTEP_WAIT;
    }
    // fall through
    case ENVSTEP_WAIT: {
        if (!m_loaded)
            return false;
        m_loadId = 0;
        m_loadBuffer->FixupPointers();
        *(CEnvHeader *)this = *(CEnvHeader *)m_loadBuffer;
        m_loadBuffer = 0;
        CVec4 *dir = &m_sunDir;
        dir->v = (-*dir).v;
        m_flareSize = (float)g_graphicsManager.m_width * m_flareSize;
        m_loadState = ENVSTEP_INSTALL;
    }
    // fall through
    case ENVSTEP_INSTALL:
        {
            int texB = m_skyViewTex;    // must stay read here, before the stores
            g_skyBackdropTex = m_skyBackdropTex;
            g_skyCubeTex = m_skyCubeTex;
            g_skyViewTex = texB;
            const CgsID &track = *(CgsID *)&g_raceState.trackIdLo;
            // No lens flare on US_P2_V1, US_P2_V2, EU_M2_V1 and EU_M2_V2.
            if (track == 0xC4BDA62031BD4000ui64 || track == 0xC4BDA62031E45000ui64 ||
                track == 0x67E63A1B0EBD4000ui64 || track == 0x67E63A1B0EE45000ui64) {
                m_hasFlare = false;
            } else if (m_flareTex == 0) {
                m_hasFlare = false;
            } else {
                SetFlareTextures(g_hudTextures->Find("sunblob"), m_flareTex, (void *)texB);
                m_hasFlare = true;
            }
        }
        m_skyTime = 0.0f;
        m_skyBackdropTex = 0;
        m_skyViewTex = 0;
        m_skyCubeTex = 0;
        m_flareTex = 0;
        m_skySpeed = 0.00208333344f;    // 1/480 (0x3B2034)
        // Must stay: the two vectors indexed on the member array, the eight floats (m_end and what follows it) copied as
        // ints through an entry pointer.
        for (int i = 0; i < 2; i++) {
            m_entries[i].m_sunDir.v = m_sunDir.v;
            m_entries[i].m_fog.m_colour.v = m_fog.m_colour.v;
            CEnvEntry *e = &m_entries[i];
            for (int k = 0; k < 8; k++)
                ((int *)&e->m_fog.m_end)[k] = ((const int *)&m_fog.m_end)[k];
        }
        m_loadState = LOADSTEP_READY;
        return true;
    }
    return true;
}

// 0x00 .. 0xB0 of the loaded file image.
// FUNCTION: 0x00188c00 ??4CEnvHeader@@QAEAAU0@ABU0@@Z
CEnvHeader &CEnvHeader::operator=(const CEnvHeader &o)
{
    fogColour = o.fogColour;
    fogEnd = o.fogEnd;
    fogRange = o.fogRange;
    f18 = o.f18;
    sunKeyValue = o.sunKeyValue;
    flareAlpha = o.flareAlpha;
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
    lightColour = o.lightColour;
    sunColour = o.sunColour;
    sunDir = o.sunDir;
    flareSize = o.flareSize;
    f94 = o.f94;
    skyBackdropTex = o.skyBackdropTex;
    skyViewTex = o.skyViewTex;
    skyCubeTex = o.skyCubeTex;
    flareTex = o.flareTex;
    fA8 = o.fA8;
    fAC = o.fAC;
    return *this;
}

// ONLY-MATCHING: CVec4::Normalise must be called here, not inlined.
#pragma inline_depth(0)
// FUNCTION: 0x00188cf0
// Gives the buffer of enviro.dat back and points the sun of both players in the default direction.
void CEnvironment::ResetLighting()
{
    if (g_memoryManager.mode == MEMMODE_FRONT_END)
        g_memoryManager.m_menuEnvironment.busy = 2;
    else if (g_memoryManager.mode == MEMMODE_SPLIT_SCREEN)
        g_memoryManager.m_environment[1].busy = 2;
    else
        g_memoryManager.m_environment[0].busy = 2;
    CONV_ALIGN16_OBJ();                 // ONLY-MATCHING
    m_loaded = false;
    m_hasFlare = false;
    CVec4 *dir = &m_sunDir;
    dir->x = 1.0f;
    dir->y = 1.0f;
    dir->z = 1.0f;
    dir->Normalise();
    m_entries[0].m_sunDir.v = dir->v;
    m_entries[1].m_sunDir.v = dir->v;
    m_loadState = LOADSTEP_RELEASED;
}
#pragma inline_depth()
void UpdateSunByPlace(CEnvironment *env, int racer);

// FUNCTION: 0x00188d70
// Moves the sky's animation on, and on tracks from A to B or with an M in their name turns the sun with the place of each local
// player (UpdateSunByPlace). The order
// of UpdateSunByPlace's parameters must stay.
void CEnvironment::Update(float dt)
{
    float t = m_skySpeed * dt + m_skyTime + 1.0f;
    m_skyTime = t - (float)(int)t;
    bool sunTurns = g_raceState.trackNameHasM || g_raceState.pointToPoint;
    for (int i = 0; i < g_raceState.numLocal; i++) {
        if (sunTurns)
            UpdateSunByPlace(this, i);
        *(int *)&((SBlurView *)g_graphicsManager.m_blurViews[i])->fogEnd = *(const int *)&m_entries[i].m_fog.m_end;
    }
}

// FUNCTION: 0x00188e10
// Draws the sky dome for the current view (mode 1; mode 0 draws nothing). While the player looks back (bit 4 of the
// flags, CAMVIEW_LOOK_BACK) or camera state 3 is active (not named in ECameraView) the sky's animation is shifted by a quarter.
void CEnvironment::DrawEffect()
{
    if (m_loaded) {
        float t = m_skyTime;
        unsigned __int64 flags = g_playerFlows[m_entry].m_flags;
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
        DrawSkyDome(0);
        DrawSkyDome(1);
        EndEffectPass();
    }
}

// Sets the sun flare up for the current view and tests how much of the sun is seen.
// FUNCTION: 0x00188ee0
void CEnvironment::TestSunForView()
{
    if (m_loaded && m_hasFlare) {
        CVec4 sunColour;
        sunColour.x = m_sunColour[0];
        sunColour.y = m_sunColour[1];
        sunColour.z = m_sunColour[2];
        sunColour.w = m_entries[m_entry].m_fog.m_flareAlpha;
        CVec4 sunDir = m_entries[m_entry].m_sunDir;
        SetupSunFlare(&sunDir, &sunColour, krSunFlareSize, m_flareSize);
        TestSunSeen();
    }
}

// Draws the sun itself into a face of the environment cube map, a little higher than it stands.
// FUNCTION: 0x00188f80
void CEnvironment::DrawReflectedSun()
{
    if (m_loaded && m_hasFlare) {
        CVec4 sunColour;
        sunColour.x = m_sunColour[0];
        sunColour.y = m_sunColour[1];
        sunColour.z = m_sunColour[2];
        sunColour.w = m_entries[m_entry].m_fog.m_flareAlpha;
        CVec4 sunDir = m_entries[m_entry].m_sunDir;
        static float g_reflectedSunLift = 0.3f;       // 0x0041A55C (.data)
        sunDir.y = g_reflectedSunLift + sunDir.y;
        SetupSunFlare(&sunDir, &sunColour, krSunFlareSize, m_flareSize);
        DrawSunForReflections();
    }
}

// The sky dome between the pass set-up and restore. ONLY-MATCHING: DrawEffectsAndFlare must use this wrapper.
static __forceinline void DrawSkyDomePass(int mode)
{
    BeginEffectPass();
    DrawSkyDome(mode);
    EndEffectPass();
}

// The mirrored sky for the water: the sky dome (mode 6; mode 5 draws nothing) and the sun. RenderWorldView calls it while the
// 128x128 texture m_targetTextures[1] of CGraphicsManager is the render target; the water's first pass (SetMirroredSkyPassStates
// 0x39D60) then samples that texture in screen space.
// FUNCTION: 0x00189040
void CEnvironment::DrawEffectsAndFlare()
{
    if (m_loaded) {
        {
            CVec4 c;
            c.x = 0.5f;
            c.y = 1.0f;
            c.z = 1.0f;
            c.w = m_skyTime * 2.0f;
            D3DDevice_SetVertexShaderConstant1(0x60, &c);
            DrawSkyDomePass(6);
        }
        if (m_hasFlare) {
            CVec4 sunColour;
            sunColour.x = m_sunColour[0];
            sunColour.y = m_sunColour[1];
            sunColour.z = m_sunColour[2];
            sunColour.w = m_entries[m_entry].m_fog.m_flareAlpha;
            CVec4 sunDir = m_entries[m_entry].m_sunDir;
            SetupSunFlare(&sunDir, &sunColour, krSunFlareSize, m_flareSize);
            DrawSunForReflections();
        }
        DrawSkyDomePass(5);
    }
}

// Only sets the sun flare up (where the sun is on the screen); it draws nothing.
// In this function and the three above that set up the flare, m_entries[m_entry] must stay indexed directly.
// FUNCTION: 0x00189150
void CEnvironment::SpawnSunFlare()
{
    if (m_loaded && m_hasFlare) {
        CVec4 sunColour;
        sunColour.x = m_sunColour[0];
        sunColour.y = m_sunColour[1];
        sunColour.z = m_sunColour[2];
        sunColour.w = m_entries[m_entry].m_fog.m_flareAlpha;
        CVec4 sunDir = m_entries[m_entry].m_sunDir;
        SetupSunFlare(&sunDir, &sunColour, krSunFlareSize, m_flareSize);
    }
}
// From the Direct3D library: D3DDevice_SetRenderTarget 0x0034CBF0, D3DResource_Release 0x0034C8A0.
void PushEffectTarget();                                         // 0x00032810 (src/render/skydome.cpp)
void Begin2D();                                               // 0x001C72F0
void End2D();                                                 // 0x001C6F30
void __stdcall EnvDirToAngle(float *angle, const float *dir, float *radial);   // 0x00189660 (below)
extern D3DSurface *g_effectSavedTarget;                             // 0x004A1D08
extern D3DSurface *g_effectSavedDepth;                              // 0x004A1D0C

// When the sky is on, renders into the effect target a 64x32 2D picture from the
// sky texture: a time-of-day column, 13 bands whose v follows the sun's radial value (EnvDirToAngle of the
// current entry's sun direction) and a second column; then restores the saved render target.
// FUNCTION: 0x001891f0 ?RenderBackdropTexture@CEnvironment@@QAEXXZ
// Must stay: the element pointers cp, up, cl and ul, and `k` declared before u1 and v.
void CEnvironment::RenderBackdropTexture()
{
    C2DColour colour = { 0.5f, 0.5f, 0.5f, 1.0f };
    CVec2 origin;
    origin.x = 0.0f;
    origin.y = 0.0f;
    if (!m_loaded)
        return;
    CVec4 sunDir = m_entries[m_entry].m_sunDir;
    PushEffectTarget();
    C2DTexture *tex = (C2DTexture *)g_skyBackdropTex;
    if (tex) {
        g_2dBoundTexture = tex;
        if (((CPackedTexture *)tex)->m_numSurfaces > 0)
            D3DDevice_SetPalette(0, tex->palette);
    } else {
        g_2dBoundTexture = 0;
    }
    Begin2D();
    Set2DTextureAddress(3);
    Set2DMode(3);
    // u of the time-of-day column: how much of the track the first racer has done.
    const CTrackData *track = *(const CTrackData **)&g_trackDataTables[0];
    float u;
    if (!track)
        u = 0.015625f;
    else
        u = ((float)g_raceState.racerPool[0].progress.split + g_raceState.racerPool[0].progress.splitFrac)
            / (float)track->numSplits * 0.46875f + 0.015625f;
    CVec2 corners[26];
    CVec2 uvs[26];
    corners[0].x = 0.0f; corners[0].y = 0.0f; corners[1].x = 64.0f; corners[1].y = 32.0f;
    uvs[0].x = u; uvs[0].y = 0.015625f; uvs[1].x = u; uvs[1].y = 1.015625f;
    Draw2DRects(&colour, &origin, corners, 1, uvs);
    float radial;
    float u0;
    {
        float angle;
        static const float kStripMiddle = 15.5f;        // 0x003B0438 (must stay the function's own)
        EnvDirToAngle(&angle, (const float *)&sunDir, &radial);
        u0 = kStripMiddle - angle;
    }
    int k = 0;
    float u1 = u0 + 1.0f;
    float v = (0.5f - (1.0f - Sqrt(0.0f) - radial)) * 24.0f;
    if (v > 24.0f)
        v = 24.0f;
    Set2DMode(7);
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
        float bandRadius = Sqrt(y * 0.041666668f);
        v = (0.5f - (1.0f - bandRadius - radial)) * 24.0f;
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
    uvs[k].y = krSkyLevelY;
    cl->x = 0.0f;
    corners[k + 1].x = 64.0f;
    corners[k + 1].y = 32.0f;
    uvs[k].x = u0;
    CVec2 *ul = &uvs[k + 1];
    ul->x = u1; ul->y = krHorizonNearV;
    Draw2DRects(&colour, &origin, corners, 13, uvs);
    Set2DMode(4);
    corners[0].x = 0.0f; corners[0].y = 0.0f; corners[1].x = 64.0f; corners[1].y = 32.0f;
    uvs[0].x = u + 0.5f; uvs[0].y = 0.015625f; uvs[1].x = u + 0.5f; uvs[1].y = 1.015625f;
    Draw2DRects(&colour, &origin, corners, 1, uvs);
    if (g_2dBatchCount > 0)
        Flush2D();
    End2D();
    D3DDevice_SetRenderTarget(g_effectSavedTarget, g_effectSavedDepth);
    D3DResource_Release((D3DResource *)g_effectSavedTarget);
    if (g_effectSavedDepth)
        D3DResource_Release((D3DResource *)g_effectSavedDepth);
}

// Maps a unit direction to a radial value from y and an angle (0..1 round the compass) from x,z. The order of the parameters
// must stay.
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
                a = ATan2(dir[2], dir[0]) * 0.159154937f;      // 1 / (2 pi), must stay a literal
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
void SunByPlaceUS(const CVec4 *pos, CEnvEntry *entry);
void SunByPlaceEU(const CVec4 *pos, CEnvEntry *entry);
void BlendEnvSun(const float *from, const float *to, float t, CEnvEntry *entry);

// FUNCTION: 0x00189940
// Sets the direction of the sun for a racer from its place on the track, with the sun keys of the track's region.
void UpdateSunByPlace(CEnvironment *env, int racer)
{
    CEnvEntry *entry = &env->m_entries[racer];
    CVec4 pos;
    pos = g_raceState.racerPool[racer].Position();
    // The id of the track. It must stay read in the call.
    switch (g_game.trackList.GetRegion(*(const CgsID *)&g_raceState.trackIdLo)) {
    case REGION_AS: {
        float t = (pos.z - 3290.0f) * 0.00714285718f;
        BlendEnvSun(g_envSunKeys[7], g_envSunKeys[8], t, entry);
        break;
    }
    case REGION_EU:
        SunByPlaceEU(&pos, entry);
        break;
    case REGION_US:
        SunByPlaceUS(&pos, entry);
        break;
    }
}

// FUNCTION: 0x001899d0
// The sun on the tracks in the USA: areas of the map, and in each one a blend between two sun keys.
void SunByPlaceUS(const CVec4 *pos, CEnvEntry *entry)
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
// The same for the tracks in Europe.
void SunByPlaceEU(const CVec4 *pos, CEnvEntry *entry)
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
        if (z > kHundred) {
            if (x < 1450.0f) {
                t = 0.0f;
            } else if (x > 1600.0f) {
                t = 1.0f;
            } else {
                static float dx = EnvIdentity(33.0f);
                static float dz = EnvIdentity(-35.0f);
                static const float kBorderZ = 796.0f;   // 0x003B0434 (must stay the function's own)
                t = ((z - kBorderZ) * dz + (x - 1500.0f) * dx) / (dz * dz + dx * dx);
            }
        } else {
            t = (x - 1100.0f) * 0.001f;
        }
    }
    BlendEnvSun(g_envSunKeys[3 + from], g_envSunKeys[3 + to], t, entry);
}

// FUNCTION: 0x00189c40 ?BlendEnvSun@@YAXPBM0MPAUCEnvEntry@@@Z
// Blends two sun keys (azimuth, elevation in degrees, and a third value) by t (t <= 0 gives `from`, t >= 1 gives
// `to`) and stores the sun direction (cos az * cos el, sin el, sin az * cos el) and the third value into the entry.
// The order in which sinAz, sinEl, cosEl and cosAz are declared must stay.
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
    entry->m_fog.m_sunKeyValue = key.extra;
}

// ==== data this file owns ====
#include "core/startvalue.h"
int g_skyBackdropTex;                                           // 0x0045BC10
int g_skyCubeTex;                                           // 0x0045D118
int g_skyViewTex;                                           // 0x0045D11C
// ==== end of data ====
