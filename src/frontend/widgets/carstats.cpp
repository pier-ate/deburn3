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
#include "vehicle/vehiclemodel.h"       // C_vt_003B11A0::SetCar (the show cars)
#include "audio/ambientaudio.h"         // CSfxVoiceOwner::PlayStart
#include "frontend/felobby.h"           // g_feLobby
#include <stdio.h>

// FUNCTION: 0x000bfae0 ?AtanDeg@@YAMM@Z
HEADER_INLINE(float AtanDeg(float t))

// FUNCTION: 0x000bfb10 ??ZCVec4@@
HEADER_INLINE(CVec4 CVec4::operator-=(const CVec4 &o))

// The game calls the out-of-line Normalise (0x11640) and CamLookAt calls LookBasis out of line;
// inline_depth(0) also stops the header's Vec4Sub/Vec4Cross inlining, so they are written out.
#pragma inline_depth(0)
// FUNCTION: 0x000bfb50 ?LookBasis@@YA?AUCMatrix@@ABUCVec4@@0@Z (NONMATCHING the game takes the hidden return slot directly in EBX (no push, no re-load) while here it arrives on the stack (`push ebx; mov ebx,[ebp+8]`); body, row order and shuffles match; tried: swapped row stores, a noinline vector-free driver caller, calling it and CamLookAt from the unaligned HarnessEntry, a vector-free CamLookAt body (no change: not R11 from the callers), removing the Normalise call (worse), sv7_01: no CamLookAt call at all in the driver (no change), explicit `CMatrix *LookBasis(CMatrix *out,..)` + memcpy (identical code to by-value; with `*out = m` the out param arrives direct in ESI but operator= goes out of line); suspect: its own and-esp frame re-homes the EBX param (R11/esc43 inside the function itself), or the declaration (an explicit `CMatrix *LookBasis(CMatrix *out, ..)` out param returning out, untested) or hidden-slot handling in an and-esp frame; same class as MakeBasis 0x121C00; best score 23)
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

// FUNCTION: 0x000bfbe0 ?CamLookAt@@YA?AUCMatrix@@PBU1@PBUCVec4@@1@Z (NONMATCHING follows LookBasis: the slot is passed in EBX in the game, pushed here; tried sv7_01: explicit out-param LookBasis (same code; the score-18 attempt only had LookBasis's copy go out of line as operator=, not kept); sv17_04: esc44 `static __forceinline` LookBasis wrapper outside inline_depth(0) + member-pointer Normalise call (worse, 25; LookBasis slot still pushed); suspect: LookBasis's entry convention; best score 24)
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

// FUNCTION: 0x000bfcb0 (NONMATCHING left: push edi/xor edi/test al scheduled before the +0xB4..+0xBC stores, Place's movaps colour load scheduled late, the 9.0f dist load not hoisted into XMM1 before the m_88..m_84 stores; sv84_07 fixed: SetImage stand-in out of inline_depth(0) (size=ECX/uv1=EDX as game), one function-scope CVec4 colour shared by both arms (slots = game); tried: block-scoped colours, fade via __forceinline helper, tex local, CgsID halves, ternary vs if for 180; suspect: statement order of the head stores / dist; best score 42)
bool C_vt_003AB4E8::Func_BFCB0(bool flash, char m90)
{
    m_b4 = 0.0f;
    *(int *)(m_b8 + 4) = 0x02B9D6F8;
    *(int *)m_b8 = 0xFD462907;
    m_active = true;
    m_0B = false;
    int tex = g_feTexDict.m_textureId;
    m_90 = m90;
    m_e4 = flash;
    m_fade = 0;
    m_flash = 0;
    if (!flash) {
        g_feTexDict.m_layers[m_layer].mode = 8;
        m_fade = (CFeSprite *)g_feTexDict.Alloc(tex, m_layer);
    } else {
        g_feTexDict.m_layers[m_layer].mode = 2;
        m_flash = (CFeSprite *)g_feTexDict.Alloc(tex, m_layer);
    }
    m_c0 = 1.0f;
    *(float *)m_c4 = 0.0f;
    m_c8 = 0.0f;
    m_d0[0] = (int)g_feTextures->Find("Camchange");
    m_d0[1] = (int)g_feTextures->Find("Camchange2");
    m_d0[2] = (int)g_feTextures->Find("Camchange3");
    m_d0[3] = (int)g_feTextures->Find("Camchange4");
    m_d0[4] = (int)g_feTextures->Find("Camchange5");
    CVec4 colour;
    if (m_fade) {
        colour = *(const CVec4 *)g_feCameraTarget;
        colour.w = m_c0;
        m_fade->SetImage(&g_fe_406B50, &g_fe_4A3250, &g_fe_406B58, &colour, (CTexture *)m_d0[0],
                         &g_fe_4A3258, &g_fe_406B90, 0);
    }
    if (m_flash) {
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
                                            float *var, const char *cfg, float min, float max,
                                            unsigned char count, int flags)
{
    CValueEntry *e = r->Register(name, group, cfg, flags);
    e->var   = var;
    e->type  = VALUE_FLOAT;
    e->count = count;
    e->min   = min;
    e->max   = max;
    if (max != 0.0f || min != 0.0f)
        e->flags |= VALUEFLAG_RANGE;
    r->Apply(e);
    if (r->IsFileEnabled(cfg) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}

// FUNCTION: 0x000c0080 (NONMATCHING orig computes each &widget->m_phys[slot][n] into EBP before the Register call and keeps slot in ESI, reloading widget/slot from the stack for block 2; ours sinks the lea and keeps slot in EBP; stand-in conventions/registers otherwise agree; tried: helper with expression arg, named float* locals, hand-inlined bodies, volatile widget, full RegisterFloat-shaped helper with min/max/count/flags + range check (no change); suspect: the carstats.valuedb.cpp Register stand-in instead of the real 0x1AEDB0 body (try including src/cg1/valuedb/valuedb.cpp); best score 64)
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
    RegisterPhysFloat(r, "Mass (Kg)", "Physics/Vehicle", &widget->m_phys[slot][0], cfg, 0.0f, 0.0f, 0, 0);
    r = &g_valueDB->m_registry;
    RegisterPhysFloat(r, "Max Speed In Boost", "Physics/Race Car/Misc", &widget->m_phys[slot][1], cfg, 0.0f, 0.0f, 0, 0);
}

// FUNCTION: 0x000c01e0
void C_vt_003AB4E8::UnregisterValues(int slot)
{
    CONV_STACK_THIS();
    UnregisterValue(&m_phys[slot][0]);
    UnregisterValue(&m_phys[slot][1]);
}

// A show-car record (0x2470 bytes at 0x73F190, the vehicle-model object): id at +0x1970, model info
// at +0x50, position row at +0x40 (the matrix is at +0x10), physics extents at +0x560/+0x568,
// lights at +0x6C. Reached by byte offsets (CFeShowCar only names the vtable and the flag).
static __forceinline char *ShowCar(int slot) { return (char *)&g_feShowCars[slot]; }
static __forceinline CgsID ShowCarId(int slot) { return *(CgsID *)(ShowCar(slot) + 0x1970); }
static __forceinline void ShowCarReset(int slot)
{
    ((C_vt_003B11A0 *)ShowCar(slot))->SetCar(~(CgsID)0);
}

static __forceinline float ReciprocalOf(float v) { return 1.0f / v; }
static __forceinline float ScaleBy(float k, float x) { return k * x; }

// FUNCTION: 0x000c0230 ?Func_C0230@C_vt_003AB4E8@@QAEXXZ (NONMATCHING switch layout, callee conventions (SetCar this=ESI, UnregisterValues, Release, RegisterVehicleValues, Rotation, operator*/= out of line) and the first two thirds match; left: the tilt block (the game re-reads +0x560/+0x568 for the compare, spills a-b and c-d through stack slots and keeps a 0xF8 frame; ours 0xE8) and the Rotation result copy; tried: local vs direct reads, copy-init vs assign of the Rotation result, forceinline reciprocal/scale helpers)
// The show-car state machine (this=EDI; called every frame from Slot0). m_a4 0: when the wanted
// car (m_vehicle) differs from the shown one, load it into the other slot (m_slotA); 1: wait until
// it has loaded, then swap it in as the centre car (m_slotB) and place it in the showroom.
void C_vt_003AB4E8::Func_C0230()
{
    switch (m_a4) {
    case 0:
        if (ShowCarId(m_ac) != m_vehicle) {
            m_slotA = (m_ac + 1) % 2;
            ((C_vt_003B11A0 *)ShowCar(m_slotA))->SetCar(m_vehicle);
            g_feShowCars[m_slotA].flag = m_a0;
            m_a4 = 1;
            m_a8 = 3;
            ((CSfxVoiceOwner *)&g_sfx)->PlayStart();
        }
        break;
    case 1: {
        if (ShowCarId(m_slotA) != m_vehicle) {
            if (ShowCarId(m_slotA) != 0) {
                UnregisterValues(m_slotA);
                ((CFeShowCarIface *)ShowCar(m_slotA))->Release();
                ShowCarReset(m_slotA);
            }
            if (ShowCarId(m_ac) == m_vehicle) {
                m_a4 = 0;
                m_a8 = 1;
                m_slotA = -1;
                return;
            }
            ((C_vt_003B11A0 *)ShowCar(m_slotA))->SetCar(m_vehicle);
        }
        if (ShowCarId(m_slotA) == 0) {
            if (!m_e4) {
                if (m_a8 != 0)
                    return;
                m_a8 = 1;
            }
            if (m_slotB != -1) {
                UnregisterValues(m_slotB);
                ((CFeShowCarIface *)ShowCar(m_slotB))->Release();
                ShowCarReset(m_slotB);
                m_slotB = -1;
            }
            m_ac = m_slotA;
            m_slotB = -1;
            m_slotA = -1;
            m_a4 = 0;
            return;
        }
        if (!((C_vt_003B11A0 *)ShowCar(m_slotA))->Slot0())
            return;
        char *car = ShowCar(m_slotA);
        if (!m_e4) {
            if (m_a8 != 0)
                return;
            m_a8 = 1;
        }
        if (m_slotB != -1) {
            UnregisterValues(m_slotB);
            ((CFeShowCarIface *)ShowCar(m_slotB))->Release();
            m_slotB = -1;
        }
        RegisterVehicleValues(this, m_slotA);
        char *mi = *(char **)(car + 0x50);
        ((CVec4 *)(car + 0x40))->v = _mm_setzero_ps();
        float *light = (float *)(car + 0x6C);
        light[0] = 0.3125f;
        light[1] = 0.247825757f;
        light[2] = -0.0931382477f;
        light[3] = 0.15f;
        light[4] = 0.146874994f;
        light[5] = -0.0851906464f;
        light[6] = -0.0785328001f;
        light[7] = -0.118749999f;
        light[8] = 0.065624997f;
        float y = *(float *)(mi + 0x18);
        float c = *(float *)(car + 0x560);
        float d = *(float *)(car + 0x568);
        if (*(signed char *)(mi + 0xD) > 2 && d > c) {
            float a = *(float *)(mi + 0xBB8);
            float b = *(float *)(mi + 0xC38);
            float diff = c - d;
            float k = ReciprocalOf(a - b);
            float ang = AtanDeg(ScaleBy(k, diff));
            CMatrix *m = (CMatrix *)(car + 0x10);
            CMatrix rot;
            rot = CMatrix::Rotation(m->row[0], -ang);
            m->row[3].z = -b;
            *m = *m * rot;
            y = k * a * diff + y;
            m->row[3].z = 0.0f;
        }
        *(float *)(car + 0x44) = y;
        m_ac = m_slotA;
        m_slotB = m_slotA;
        m_slotA = -1;
        if (!m_e4)
            m_88 = 180.0f;
        else
            m_88 = 0.0f;
        mi = *(char **)(car + 0x50);
        CVec4 ext = Vec4Sub(*(CVec4 *)(mi + 0xE80), *(CVec4 *)(mi + 0xE90));
        m_80 = ext.y * 0.9f;
        *(CVec4 *)m_70 = ext * 0.2f;
        ((float *)m_70)[0] = 0.0f;
        ((float *)m_70)[2] = 0.0f;
        m_84 = *(float *)(*(char **)(car + 0x50) + 0x14) * 2.8f;
        if (m_84 > 8.0f && 12.0f > m_84)
            m_84 = 8.0f;
        if (!m_e4)
            SetSlotFlag(g_feLobby.SlotIndex(g_feLobby.m_selected));
        m_a4 = 0;
    }
    }
}

// The turntable's axis and up vector (0.0, 1.0, 0.0, 0.0).
extern CVec4 g_fe_406B70;               // 0x00406B70
extern CViewCamera g_viewCamera;        // 0x004D6200
extern float g_invViewWidth;            // 0x004D6290

// FUNCTION: 0x000c07e0 (NONMATCHING two scheduling diffs: after CamLookAt the game reads rows 1,0 into xmm1,xmm0 (ours xmm0,xmm1; the -1.0 constant then lands in xmm1 vs xmm0) and loads &g_viewCamera/g_audio4AE1FC before the vptr (ours vptr first); rest incl. Rotation/GetQuat/CamLookAt conventions match with driver /d2:-inlT40; tried: inline_depth(0)+intrinsics, ref vs assign, comp/cam locals, step local, Slot4(g_audio4AE1FC) direct, g_viewCamera.Update() direct, separate CMatrix r for the CamLookAt result (assign: same; init: worse); suspect: XMM tie row0/row1 (R8 two-value tie) and vptr-load scheduling; best score 20)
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

extern float g_fe_3EB140[3];            // 0x003EB140: 145, 185, 145 (camera swing angles)
CVec4 Vec4LerpPlain(const CVec4 &a, const CVec4 &b, float t);       // 0x340E0 (ret slot EAX, caller-pop)
extern const CVec4 g_fe_406BA0, g_fe_406BB0;   // 0x00406BA0, 0x00406BB0 (shot-in start and end offsets)

// FUNCTION: 0x000c0960 (NONMATCHING esc161 191 -> 58: frame now 0x33c as the game (`CMatrix r = cam * r2; cam = r;` reads the product from its slot, not through EAX), the b[2]/b[6]/b[0] term read into a local before MinF (the game loads it before the asm), and the Lerp arguments fixed (case 1 passes the high-address vector first, case 2 starts at -2*b[4]: the old source had case 2 reversed); left: (a) the four Lerp result temporaries get slots in the reverse order of the game's (case 0 highest in the game; tried named/assigned/function-scope pos locals, a Lerp wrapper inline/forceinline, `.v` copies, case order 43210/40123: none move them), (b) case 3's c.z zero stays in XMM2 across Lerp/StartFlash and is reused for m_ec = 0, so its tail is not shared with cases 1/2 (game: fresh xorps; tried six store orders of a/c, c = a copy), (c) case 4's s/lo/hi spill slots and the final mulss operand order (tried operand swap, hi first, scale folded into s, k local: identical code); best score 58)
// Camera of the showroom's intro (this=ESI, dt = float bits on the stack): m_e8 is the shot
// (0..3 swing the camera in on the selected car, 4 is the turntable), m_ec its clock.
void C_vt_003AB4E8::Func_C0960(int dt)
{
    float ft = *(float *)&dt;
    CMatrix cam;
    CVec4 a, c;
    cam.row[0].v = g_vecX.v;
    cam.row[1].v = g_vecY.v;
    cam.row[2].v = g_vecZ.v;
    cam.row[3].v = g_vecOrigin.v;
    switch (m_e8) {
    case 0: {
        float t = m_ec * 0.33333334f;
        cam = CMatrix::Rotation(g_fe_406B70, g_fe_3EB140[0]);
        cam.row[3] = Vec4LerpPlain(g_fe_406BA0, g_fe_406BB0, t);
        if (!m_flashing) {
            if (t > 1.0f && m_slotB != -1) {
                StartFlash(0.5f);
                m_0c = 1;
            }
        }
        if (m_flashing) {
            if (m_flashTime >= 0.06665f) {
                m_ec = 0.0f;
                m_e8 = 1;
            }
        }
        break;
    }
    case 1: {
        float u = m_ec * 0.5f;
        float *b = (float *)(*(char **)(ShowCar(m_slotB) + 0x50) + 0xE80);
        float h = b[1] - b[5];
        float bz = b[2];
        float lim = 2.5f;
        float m = MinF(h * 1.5f, lim);
        float y = m + bz;
        float k = h * 0.3f;
        cam = CMatrix::Rotation(cam.row[1], (g_fe_3EB140[2] - g_fe_3EB140[1]) * u + g_fe_3EB140[1]);
        CMatrix r2;
        r2 = CMatrix::Rotation(cam.row[0], -5.0f);
        CMatrix r = cam * r2;
        cam = r;
        c.x = b[0]; c.y = k; c.z = y;
        a.x = b[0] * -2.0f; a.y = k; a.z = y - 0.5f;
        cam.row[3] = Vec4LerpPlain(c, a, u);
        if (!m_flashing) {
            if (m_ec + 0.06665f >= 2.0f)
                StartFlash(0.5f);
        }
        if (u >= 1.0f) {
            m_e8 = 2;
            m_ec = 0.0f;
        }
        break;
    }
    case 2: {
        float u = m_ec * 0.5f;
        float *b = (float *)(*(char **)(ShowCar(m_slotB) + 0x50) + 0xE80);
        float h = b[1] - b[5];
        float bz = b[6];
        float lim = 2.5f;
        float m = MinF(h * 1.5f, lim);
        float z = bz - m;
        float hh = h * 0.9f;
        cam = CMatrix::Rotation(cam.row[1], 15.0f);
        CMatrix r2;
        r2 = CMatrix::Rotation(cam.row[0], 10.0f);
        CMatrix r = cam * r2;
        cam = r;
        a.x = b[4] * -2.0f; a.y = hh; a.z = z;
        c.x = b[4]; c.y = hh; c.z = z;
        cam.row[3] = Vec4LerpPlain(a, c, u);
        if (!m_flashing) {
            if (m_ec + 0.06665f >= 2.0f)
                StartFlash(0.5f);
        }
        if (u >= 1.0f) {
            m_e8 = 3;
            m_ec = 0.0f;
        }
        break;
    }
    case 3: {
        float u = m_ec * 0.5f;
        float *b = (float *)(*(char **)(ShowCar(m_slotB) + 0x50) + 0xE80);
        float h = b[1] - b[5];
        float bx = b[0];
        float lim = 6.5f;
        float m = MinF(h * 2.5f, lim);
        float p = m + bx;
        float k = h * 0.6f;
        cam = CMatrix::Rotation(g_fe_406B70, 270.0f);
        a.x = p; a.y = k; a.z = b[2] + b[0];
        c.x = p; c.y = k; c.z = 0.0f;
        cam.row[3] = Vec4LerpPlain(a, c, u);
        if (!m_flashing) {
            if (m_ec + 0.06665f >= 2.0f)
                StartFlash(0.5f);
        }
        if (u >= 1.0f) {
            m_e8 = 4;
            m_ec = 0.0f;
        }
        break;
    }
    case 4: {
        float *b = (float *)(*(char **)(ShowCar(m_slotB) + 0x50) + 0xE80);
        m_88 = m_88 - ft * 20.0f;
        if (m_88 > 360.0f)
            m_88 = m_88 - 360.0f;
        float s = Sin((m_88 + 225.0f) * DEG_TO_RAD);
        float lo = b[1];
        float hi = b[5];
        cam = CMatrix::Rotation(g_fe_406B70, m_88);
        cam.row[3] = cam.row[2] * -m_84;
        cam.row[3].y = (s * 0.4f + 0.75f) * (lo - hi);
        cam = CamLookAt(&cam, (const CVec4 *)m_70, &g_fe_406B70);
        break;
    }
    }
    ((CViewTarget *)&m_component)->m_placement.FromMatrix(cam);
    C_vt_003A9AEC *comp = &m_component;
    float step = g_audio4AE1FC;
    comp->Slot4(step);
    ((CViewTarget *)&m_component)->m_fov = 45.0f;
    g_viewCamera.Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    m_ec = ft + m_ec;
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

// FUNCTION: 0x000c12a0 (NONMATCHING one swapped operand pair: the game loads m_flashTime then adds dt from [ebp+8]; here dt is loaded first; tried: CONV_STACK, `dt + m_flashTime`, `m_flashTime += dt`, unpinned; esc80: `t = m_flashTime; t += dt;` same, and an int-bits param (like Func_C1350) unpinned goes to XMM2 and pinned is unchanged: CONV_STACK makes dt an address-taken local, which is always the loaded operand, while the game's dt is a plain stack-home operand: the cause is the pin, no non-escaping stack pin known; sv42_07: CONV_STACK_ASM same score 6 either operand order; unpinned or `int dt` bits param both arrive in XMM2 and cost Slot0 or score 14; sv66_04: `volatile float dt` and unpinned `*(float *)&dt` -> XMM2, score 14; `int dt` + CONV_STACK + `*(float *)&dt`, either operand order, score 6; best score 6)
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
        g_feTexDict.Free(m_layer, m_fade);
        m_fade = 0;
    }
    if (m_flash) {
        g_feTexDict.Free(m_layer, m_flash);
        m_flash = 0;
    }
    ReleaseVoice(g_sfx.m_voice);
}
