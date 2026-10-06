// Front-end widget C_vt_003AB4E8, the car-stats showroom view (config/tu_split.csv tu 290,
// 0xBFAE0-0xC1630, .CRT$XCU segment 275: headers H1 H2 H3 H5 H4 H6). (W4D)
//
// Not decompiled yet: 0xBFB50/0xBFBE0 (header inline matrix helpers), 0xBFCB0 (Open), 0xC0080,
// 0xC0230, 0xC07E0, 0xC0960, 0xC1350, 0xC14D0 (Update), 0xC1530 (Release).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/defs.h"
#include "core/maths.h"
#include "core/vec4.h"
#include "core/matrix.h"
#include "camera/C_vt_003A93BC.h"      // CamLookAt
#include "core/conv.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "core/valuedb.h"
#include "audio/sfxplayer.h"
#include "cg1/cgsid.h"
#include "cg1/viewcamera.h"
#include "audio/soundmgr.h"       // g_audio4AE1FC
#include "app/feloader.h"
#include "camera/cartables.h"
#include "track/texdict.h"
#include "frontend/fesprite.h"
#include <stdio.h>

// FUNCTION: 0x000bfae0 ?AtanDeg@@YAMM@Z
HEADER_INLINE(float AtanDeg(float t))

// FUNCTION: 0x000bfb10 ??ZCVec4@@
HEADER_INLINE(CVec4 CVec4::operator-=(const CVec4 &o))

// The game calls the out-of-line Normalise (0x11640) and CamLookAt calls LookBasis out of line;
// inline_depth(0) also stops the header's Vec4Sub/Vec4Cross inlining, so they are written out.
#pragma inline_depth(0)
// FUNCTION: 0x000bfb50 ?LookBasis@@YA?AUCMatrix@@ABUCVec4@@0@Z (NONMATCHING the game takes the hidden return slot directly in EBX (no push, no re-load) while here it arrives on the stack (`push ebx; mov ebx,[ebp+8]`); body, row order and shuffles match; tried: swapped row stores, a noinline vector-free driver caller)
// Orthonormal basis looking along `dir`: row 2 = dir, row 0 = normalise(up x dir), row 1 =
// dir x row 0. (Row 3 is left unset; the caller fills it.)
CMatrix LookBasis(const CVec4 &dir, const CVec4 &up)
{
    CMatrix m;
    m.row[2].v = dir.v;
    m.row[1].v = up.v;
    __m128 a1 = _mm_shuffle_ps(up.v, up.v, 0xC9);
    __m128 b1 = _mm_shuffle_ps(dir.v, dir.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    m.row[0].v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    m.row[0].Normalise();
    a1 = _mm_shuffle_ps(m.row[2].v, m.row[2].v, 0xC9);
    b1 = _mm_shuffle_ps(m.row[0].v, m.row[0].v, 0xD2);
    a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    m.row[1].v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return m;
}

// FUNCTION: 0x000bfbe0 ?CamLookAt@@YA?AUCMatrix@@PBU1@PBUCVec4@@1@Z (NONMATCHING follows LookBasis: the slot is passed in EBX in the game, pushed here)
// Camera matrix at `from` row 3 looking at *to with the given up vector.
CMatrix CamLookAt(const CMatrix *from, const CVec4 *to, const CVec4 *up)
{
    CVec4 pos;
    pos.v = from->row[3].v;
    CVec4 dir;
    dir.v = _mm_sub_ps(to->v, pos.v);
    dir.Normalise();
    CMatrix m = LookBasis(dir, *up);
    m.row[3].v = pos.v;
    return m;
}
#pragma inline_depth()

// FUNCTION: 0x000bfc40
void C_vt_003AB4E8::Init()
{
    Register(1);
    C_vt_003A9AEC *comp = &m_component;
    comp->Reset();
    m_fade = 0;
    m_flash = 0;
    m_vehicle = 0;
    m_ac = 0;
    m_a0 = 0;
    m_0c = 0;
    m_slotA = -1;
    m_slotB = -1;
}

extern CVec2 g_fe_406B50;               // 0x00406B50 (0, 64) image anchor
extern CVec2 g_fe_406B58;               // 0x00406B58 (640, 352) image size
extern CVec2 g_fe_406B90;               // 0x00406B90 (1, 1)
extern CVec2 g_fe_4A3250;               // 0x004A3250 pivot (0, 0)
extern CVec2 g_fe_4A3258;               // 0x004A3258 uv0 (0, 0)
extern const int g_vehicleCategory[];
extern CViewCamera g_viewCamera;        // 0x004D6200   // 0x0039FEA8

// The fade sprite's image set-up (inlined): the colour is built in the helper's own frame.
static __forceinline void SetFadeImage(CFeSprite *spr, CTexture *texture, float alpha)
{
    CVec4 colour;
    colour = *(const CVec4 *)g_feCameraTarget;
    colour.w = alpha;
    spr->SetImage(&g_fe_406B50, &g_fe_4A3250, &g_fe_406B58, &colour, texture, &g_fe_4A3258,
                  &g_fe_406B90, 0);
}

// FUNCTION: 0x000bfcb0 (NONMATCHING EBX this/AL/CL and the body shape match (driver helper without vector locals); left: the SetImage stand-in takes uv1 in EAX and size on the stack here (game: size=ECX, uv1=EDX, pivot=EDI; R11 limit from this frame's CVec4 colour local, which the game also has) and the head stores/zero-edi are scheduled differently; tried: tex local, CgsID halves, colour in __forceinline helper, ternary vs if for 180, aligned caller helper (re-homes EBX))
// Opens the view (this=EBX, flash=AL, m90=CL): allocates the fade image sprite (flash == false) or
// the flash sprite, looks up the five "Camchange" textures, resets the showroom slots and the viewer.
bool C_vt_003AB4E8::Func_BFCB0(bool flash, char m90)
{
    m_b4 = 0.0f;
    *(int *)(m_b8 + 4) = 0x02B9D6F8;
    *(int *)m_b8 = 0xFD462907;
    m_active = true;
    m_0B = false;
    int tex = g_feTextureId;
    m_90 = m90;
    m_e4 = flash;
    m_fade = 0;
    m_flash = 0;
    if (!flash) {
        g_feHeapLayers[m_layer].mode = 8;
        m_fade = (CFeSprite *)g_feTexDict.Alloc(m_layer, tex);
    } else {
        g_feHeapLayers[m_layer].mode = 2;
        m_flash = (CFeSprite *)g_feTexDict.Alloc(m_layer, tex);
    }
    m_c0 = 1.0f;
    *(float *)m_c4 = 0.0f;
    m_c8 = 0.0f;
    m_d0[0] = (int)g_feTextures->Find("Camchange");
    m_d0[1] = (int)g_feTextures->Find("Camchange2");
    m_d0[2] = (int)g_feTextures->Find("Camchange3");
    m_d0[3] = (int)g_feTextures->Find("Camchange4");
    m_d0[4] = (int)g_feTextures->Find("Camchange5");
    if (m_fade)
        SetFadeImage(m_fade, (CTexture *)m_d0[0], m_c0);
    if (m_flash) {
        CVec4 colour;
        colour = *(const CVec4 *)g_feCameraTarget;
        colour.w = 0.0f;
        m_flash->Place(g_fe_406B50, g_fe_4A3250, g_fe_406B58, colour, Draw2DSprite);
    }
    C_vt_003A9AEC *comp = &m_component;
    comp->Slot2();
    g_viewCamera.m_target = (CViewTarget *)comp;
    *(CViewCamera **)((char *)comp + 0x40) = &g_viewCamera;
    float turn = 180.0f;
    float dist = 9.0f;
    if (m_e4)
        turn = 0.0f;
    m_88 = turn;
    m_8c = 1.0f;
    m_80 = 1.0f;
    m_84 = dist;
    m_ac = 0;
    m_slotA = -1;
    m_slotB = -1;
    (*(CVec4 *)m_70).v = _mm_setzero_ps();
    *(int *)((char *)&g_feShowCars[0] + 0x1970) = -1;
    *(int *)((char *)&g_feShowCars[0] + 0x1974) = -1;
    int idx = FindCarIndex(-1);
    *(int *)((char *)&g_feShowCars[0] + 0x1980) = idx == -1 ? 0 : g_vehicleCategory[idx];
    *(int *)((char *)&g_feShowCars[1] + 0x1970) = -1;
    *(int *)((char *)&g_feShowCars[1] + 0x1974) = -1;
    idx = FindCarIndex(-1);
    *(int *)((char *)&g_feShowCars[1] + 0x1980) = idx == -1 ? 0 : g_vehicleCategory[idx];
    m_vehicle = 0;
    m_a4 = 0;
    m_a8 = 0;
    m_flashing = false;
    g_feLoader.Func_154A0();
    g_feLoader.StopMovie();
    g_viewCamera.m_target = (CViewTarget *)comp;
    *(CViewCamera **)((char *)comp + 0x40) = &g_viewCamera;
    m_0c = 0;
    return true;
}

// FUNCTION: 0x000c0020
void C_vt_003AB4E8::SetSelection(CgsID id, int c)
{
    m_vehicle = id;
    m_a0 = c;
    m_ec = 0.0f;
    m_e8 = 0;
}

// FUNCTION: 0x000c0060
void C_vt_003AB4E8::SetSlotFlag(int v)
{
    if (m_slotB > -1)
        g_feShowCars[m_slotB].flag = v;
}

// The inlined CValueRegistry::RegisterFloat (0x1AEE20) with a zero range.
static __forceinline void RegisterPhysFloat(CValueRegistry *r, const char *name, const char *group,
                                            float *var, const char *cfg)
{
    CValueEntry *e = r->Register(name, group, cfg, 0);
    e->var   = var;
    e->type  = VALUE_FLOAT;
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

// FUNCTION: 0x000c0080 (NONMATCHING orig computes each &widget->m_phys[slot][n] into EBP before the Register call and keeps slot in ESI, reloading widget/slot from the stack for block 2; ours sinks the lea and keeps slot in EBP; stand-in conventions/registers otherwise agree; tried: helper with expression arg, named float* locals, hand-inlined bodies, volatile widget)
void __stdcall RegisterVehicleValues(C_vt_003AB4E8 *widget, int slot)
{
    char name[16];
    char cfg[0x100];
    CgsIDToString(*(CgsID *)((char *)&g_feShowCars[slot] + 0x1970), name);
    char *p = name + 11;
    while (*p == ' ' && p >= name)
        *p-- = 0;
    sprintf(cfg, "../Export/ValueDB/VehiclePhysics/%s.cfg", name);
    CValueRegistry *r = &g_valueDB->m_registry;
    RegisterPhysFloat(r, "Mass (Kg)", "Physics/Vehicle", &widget->m_phys[slot][0], cfg);
    r = &g_valueDB->m_registry;
    RegisterPhysFloat(r, "Max Speed In Boost", "Physics/Race Car/Misc", &widget->m_phys[slot][1], cfg);
}

// FUNCTION: 0x000c01e0
void C_vt_003AB4E8::UnregisterValues(int slot)
{
    CONV_STACK_THIS();
    UnregisterValue(&m_phys[slot][0]);
    UnregisterValue(&m_phys[slot][1]);
}

// The turntable's axis and up vector (0.0, 1.0, 0.0, 0.0).
extern CVec4 g_fe_406B70;               // 0x00406B70
extern CViewCamera g_viewCamera;        // 0x004D6200
extern float g_invViewWidth;            // 0x004D6290

// FUNCTION: 0x000c07e0 (NONMATCHING two scheduling diffs: after CamLookAt the game reads rows 1,0 into xmm1,xmm0 (ours xmm0,xmm1; the -1.0 constant then lands in xmm1 vs xmm0) and loads &g_viewCamera/g_audio4AE1FC before the vptr (ours vptr first); rest incl. Rotation/GetQuat/CamLookAt conventions match with driver /d2:-inlT40; tried: inline_depth(0)+intrinsics, ref vs assign, comp/cam locals, step local)
// Turntable camera of the showroom (this=ESI, dt = float bits on the stack): spins the car
// around the vertical axis, aims the view at the car and updates the shared view camera.
void C_vt_003AB4E8::Func_C07E0(int dt)
{
    float ft = *(float *)&dt;
    ((CViewTarget *)&m_component)->m_fov = 45.0f / m_8c;
    m_88 = ft * 20.0f + m_88;
    if (m_88 > 360.0f)
        m_88 = m_88 - 360.0f;
    CMatrix m;
    m = CMatrix::Rotation(g_fe_406B70, m_88);
    m.row[3] = m.row[2] * -m_84;
    m.row[3].y = m_80;
    m = CamLookAt(&m, (const CVec4 *)m_70, &g_fe_406B70);
    if (m_90) {
        float k = -1.0f;
        m.row[3] -= m.row[0] * k;
    }
    ((CViewTarget *)&m_component)->m_placement.FromMatrix(m);
    C_vt_003A9AEC *comp = &m_component;
    g_viewCamera.m_target = (CViewTarget *)comp;
    CViewCamera *cam = &g_viewCamera;
    *(CViewCamera **)((char *)comp + 0x40) = cam;
    float step = g_audio4AE1FC;
    comp->Slot4(step);
    cam->Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
}

// FUNCTION: 0x000c1270
void C_vt_003AB4E8::StartFlash(float length)
{
    if (!m_flashing) {
        m_flashTime = 0.0f;
        m_flashing = true;
        m_flashLength = length;
    }
}

// FUNCTION: 0x000c12a0 (NONMATCHING one swapped operand pair: the game loads m_flashTime then adds dt from [ebp+8]; here dt is loaded first; tried: CONV_STACK, `dt + m_flashTime`, `m_flashTime += dt`, unpinned)
void C_vt_003AB4E8::UpdateFlash(float dt)
{
    CONV_STACK(dt);
    if (m_flashing) {
        CVec4 colour;
        colour.v = g_feWhite.v;
        float t = m_flashTime + dt;
        float f = t / m_flashLength;
        m_flashTime = t;
        if (f < 0.1333f)
            f = f * 7.501875f;
        else
            f = 1.0f - (f - 0.1333f) * 1.1538018f;
        if (t >= m_flashLength) {
            f = 0.0f;
            m_flashing = false;
        }
        colour.w = f * 0.8f;
        m_flash->colour = colour;
    }
}

// FUNCTION: 0x000c1350
// Per-frame fade of the image sprite (this=ESI, dt = float bits on the stack): state 0 = fully
// shown, 1 = fading out, 2 = hidden (voice stopped), 3 = fading in; then steps the sprite's
// texture through m_d0 on a timer and writes the fade level into its alpha.
void C_vt_003AB4E8::Func_C1350(int dt)
{
    float ft = *(float *)&dt;
    switch (m_a8) {
    case 0:
        m_c0 = 1.0f;
        break;
    case 1:
        m_c0 = m_c0 - ft * 5.0f;
        if (m_c0 <= 0.0f) {
            m_a8 = 2;
            m_c0 = 0.0f;
        }
        break;
    case 2:
        m_c0 = 0.0f;
        g_sfx.StopVoice();
        break;
    case 3:
        m_c0 = ft * 5.0f + m_c0;
        if (m_c0 >= 1.0f) {
            m_a8 = 0;
            m_c0 = 1.0f;
        }
        break;
    }
    if (m_b4 > m_c8) {
        int tex = m_d0[m_cc];
        if (tex != 0) {
            int *s = (int *)((char *)m_fade + 0x20);
            s[4] = tex;
            s[5] = 0;
            int next = (m_cc + 1) % 5;
            m_c8 = m_b4 + 0.05f;
            m_cc = next;
        }
    }
    CVec4 colour = *(const CVec4 *)g_feCameraTarget;
    colour.w = m_c0;
    m_fade->colour = colour;
}

// FUNCTION: 0x000c14d0
// Slot 0: per-frame update; `arg` carries the frame time (float bits).
void C_vt_003AB4E8::Slot0(int arg)
{
    float dt = *(float *)&arg;
    m_b4 += dt;
    Func_C0230();
    if (m_e4) {
        Func_C0960(arg);
        UpdateFlash(dt);
    } else {
        Func_C07E0(arg);
    }
    if (!m_e4)
        Func_C1350(arg);
}

// FUNCTION: 0x000c1530
void C_vt_003AB4E8::Release()
{
    if (m_slotA != -1) {
        UnregisterValues(m_slotA);
        ((CFeShowCarIface *)& g_feShowCars[m_slotA])->Release();
        m_slotA = -1;
    }
    if (m_slotB != -1) {
        UnregisterValues(m_slotB);
        ((CFeShowCarIface *)& g_feShowCars[m_slotB])->Release();
        m_slotB = -1;
    }
    m_a4 = 0;
    m_active = false;
    (&m_component)->Slot3();
    if (m_fade) {
        g_feTexDict.Free(m_fade, m_layer);
        m_fade = 0;
    }
    if (m_flash) {
        g_feTexDict.Free(m_flash, m_layer);
        m_flash = 0;
    }
    ReleaseVoice(g_sfx.m_voice);
}
