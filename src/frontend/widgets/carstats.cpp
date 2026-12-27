// Front-end widget CB3CarViewComponent, the car-stats showroom view (config/tu_split.csv tu 290,
// 0xBFAE0-0xC1630, .CRT$XCU segment 275: headers H1 H2 H3 H5 H4 H6). (W4D)
//
// Not decompiled yet: 0xBFB50/0xBFBE0 (header inline matrix helpers), 0xBFCB0 (Open), 0xC0080,
// 0xC0230, 0xC07E0, 0xC0960, 0xC1350, 0xC14D0 (Update), 0xC1530 (Release).
// (q37x) All code reads this file's copy of the header's 180/pi (0x00395D78): its name for the other files.
#define krRadToDeg g_k395D78
extern const float g_k395D78;
#include "core/consts/barrier.h"
#include "core/consts/randomfloat.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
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
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/defs.h"
#include "core/anglesdeg.h"             // AtanDeg
#include "core/maths.h"
#include "core/vec4.h"
#include "core/assign.h"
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
#include "audio/soundmgr.h"       // g_timeStep
#include "app/feloader.h"
#include "camera/cartables.h"
#include "track/texdict.h"
#include "frontend/fesprite.h"
#include "vehicle/vehiclemodel.h"       // C_vt_003B11A0::SetCar (the show cars)
#include "audio/ambientaudio.h"         // CSfxVoiceOwner::PlayStart
#include "frontend/felobby.h"           // g_feLobby
#include <stdio.h>

// The file's own constants, in the game's order (row 289 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "core/vec4init.h"
const float krFirstDistance          = 9.0f;
const float krFullScale              = 1.0f;
const float krViewFov                = 45.0f;
const float krSpinSpeed              = 20.0f;
const float krStartAngle             = 180.0f;
const float krHeightShare            = 0.9f;
const float krTargetShare            = 0.2f;
const float krDistancePerLength      = 2.8f;
const float krTiltAngle              = 5.0f;
const float krFadeMargin             = 0.05f;
const float krBackwards              = -1.0f;
const float krFlashDelay             = 0.5f;
const float krFrontTilt              = -5.0f;
const float krRearTurn               = 15.0f;
const float krRearTilt               = 10.0f;
const float krSideTurn               = 270.0f;
const float krFrontHeightShare       = 0.3f;
const float krRearHeightShare        = 0.9f;
const float krSideHeightShare        = 0.6f;
const float krFrontDistancePerHeight = 1.5f;
const float krRearDistancePerHeight  = 1.5f;
const float krFarthestDistance       = 2.5f;
const float krSwingRate              = 0.5f;
const float krShotLength3            = 3.0f;
const float krFrontShotLength        = 2.0f;
const float krRearShotLength         = 2.0f;
const float krSideShotLength         = 2.0f;
const float krFlashPeak              = 0.1333f;
const float krFlashAlpha             = 0.8f;

const CVec2 kPicturePosition(0.0f, 64.0f);                              // 0x00406B50
const CVec2 kPictureSize(640.0f, 352.0f);                               // 0x00406B58
const CVec2 kPicturePivot(0.0f, 0.0f);                                  // 0x004A3250
const CVec4F kTiltAxis(1.0f, 0.0f, 0.0f, 0.0f);                         // 0x00406B60 no reader known
const CVec4F kTurnAxis(0.0f, 1.0f, 0.0f, 0.0f);                         // 0x00406B70
const CVec2 kPictureUV0(0.0f, 0.0f);                                    // 0x004A3258
const CVec2 kPictureUVRight(1.0f, 0.0f);                                // 0x00406B80 no reader known, as the next
const CVec2 kPictureUVBottom(0.0f, 1.0f);                               // 0x00406B88
const CVec2 kPictureUV1(1.0f, 1.0f);                                    // 0x00406B90
const CVec4F kSwingStart(12.0f, 1.0f, 6.0f, 0.0f);                      // 0x00406BA0
const CVec4F kSwingEnd(8.0f, 1.0f, 6.0f, 0.0f);                         // 0x00406BB0

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants289(float r) { return r * krBackwards + r * krFrontTilt + r * krShotLength3 + r * krPopupWidth; }

// FUNCTION: 0x000bfae0 ?AtanDeg@@YAMM@Z
HEADER_INLINE(float AtanDeg(float t))

// FUNCTION: 0x000bfb10 ??ZCVec4@@
HEADER_INLINE(CVec4 CVec4::operator-=(const CVec4 &o))

// The game calls the out-of-line Normalise (0x11640) and CamLookAt calls LookBasis out of line;
// inline_depth(0) also stops the header's Vec4Sub/Vec4Cross inlining, so they are written out.
#pragma inline_depth(0)
// FUNCTION: 0x000bfb50 ?LookBasis@@YA?AUCMatrix@@ABUCVec4@@0@Z
// The hidden return slot arrives in EBX only while every caller reaches this through the forwarding
// LookBasisCall (core/basis.h): a direct call from a caller holding the CMatrix result temporary pushes it
// (esc232).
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
#pragma inline_depth()

// FUNCTION: 0x000bfbe0 ?CamLookAt@@YA?AUCMatrix@@PBU1@PBUCVec4@@1@Z
// Camera matrix at `from` row 3 looking at *to with the given up vector. LookBasis is reached through the
// forwarding LookBasisCall (core/basis.h, esc232), so this function is not under inline_depth(0); the game
// thresholds keep Normalise (0x11640) out of line.
CMatrix CamLookAt(const CMatrix *from, const CVec4 *to, const CVec4 *up)
{
    CVec4 pos;
    pos.v = from->row[3].v;
    CVec4 dir;
    dir.v = _mm_sub_ps(to->v, pos.v);
    dir.Normalise();
    CMatrix m = LookBasisCall(dir, *up);
    m.row[3].v = pos.v;
    return m;
}

// FUNCTION: 0x000bfc40
void CB3CarViewComponent::Init()
{
    Register(1);
    C_vt_003A9AEC *comp = &m_component;
    comp->Init();
    m_fade = 0;
    m_flash = 0;
    m_vehicle = 0;
    m_ac = 0;
    m_a0 = 0;
    m_0c = 0;
    m_slotA = -1;
    m_slotB = -1;
}

#include "core/vec2init.h"
extern const int g_vehicleCategory[];
class CGraphicsManager;
extern CGraphicsManager g_graphicsManager;      // 0x004D6170
#define g_viewCamera IN_OBJECT(g_graphicsManager, 0x90, CViewCamera *)  // 0x004D6200 (b7x: as app/racetask.h)
#define g_invViewWidth IN_OBJECT(g_graphicsManager, 0x120, float *)     // 0x004D6290

// The fade sprite's image set-up (inlined): the colour is built in the helper's own frame.
static __forceinline void SetFadeImage(CFeSprite *spr, CTexture *texture, float alpha)
{
    CVec4 colour;
    colour = g_feFade.m_white;
    colour.w = alpha;
    spr->SetImage(&kPicturePosition, &kPicturePivot, &kPictureSize, &colour, texture, &kPictureUV0,
                  &kPictureUV1, 0);
}

// FUNCTION: 0x000bfcb0 (i4x 4 -> MATCH: one `colour` for both arms, with SetImage's colour parameter not pinned in the harness. History: f6b 18 -> 4: the orbit block as four plain member stores with the distance FIRST (m_84 = 9.0f; m_88 = turn; m_8c = 1; m_80 = 1): VC loads the 9.0f at the join into XMM1 and sinks its store below the others and the next call's `push eax`, exactly the game's rows (the same order inside the old CarViewSetOrbit helper: 15, the helper is gone). Left: 4 stack-slot rows, the frame 0x38 vs 0x28 (see esc636 below); with ONE shared `colour` for both arms the frame and slots are the game's and only Place's `movaps xmm0,[colour]` is late (after the pos/size stores, game before them): 8, not kept; `CVec4(colour.v)` as the Place argument 47. esc633 40 -> 18: push edi placement fixed by AssignRef on the +0xB8 store, Place's movaps by a separate flashColour; left: frame 0x38 vs 0x28 (the game packs both colours in one slot) and the 9.0f orbit load (AssignRef on CarViewSetOrbit's stores: no change); older: push edi/xor edi/test al scheduled before the +0xB4..+0xBC stores, Place's movaps colour load scheduled late, the 9.0f dist load not hoisted into XMM1 before the m_88..m_84 stores; sv84_07 fixed: SetImage stand-in out of inline_depth(0) (size=ECX/uv1=EDX as game), one function-scope CVec4 colour shared by both arms (slots = game); tried: block-scoped colours, fade via __forceinline helper, tex local, CgsID halves, ternary vs if for 180; suspect: statement order of the head stores / dist; esc332: dist/one locals declared after the if (no change: the 9.0f load is scheduled after the m_80 store either way; the game hoists it into XMM1 at the join); esc503 42 -> 40: the m_80..m_8C stores through the inline setter CarViewSetOrbit (esc499 argument form; the 9.0f is still loaded after the m_88 store); tried esc503: the turn as a ternary argument (49), turn/dist assigned in both arms of an if/else (50, the branch flips); best score 40)
// esc636: two disjoint-scope colours give the 0x28 frame but put the fade colour at +0x10 and Place's temps at +0x08
// (game: temps +0x10, both colours +0x20): 29; flash colour at function scope / extra {} blocks / copies of a shared
// colour: 29-61; a SetImage stand-in without its dead __asm does not free the shared colour's load (22)
// f15a (4 kept, 60 forms): the game's frame is the ONE-colour layout (colour +0x20, Place's temporaries +0x10, 8 spare;
// the shared-`colour` build has exactly it, score 8), so the game most likely has one variable and reads it between
// Place's position reads and its stores. With the shared colour a TU-local Place twin that copies the colour to a
// local after the position is computed (`CVec2 p = anchor - sz * pivot; __m128 col = c.v; pos = p; ..`) scores 6: the
// load lands one row early (before `mov edx,[p.y]`), and no order moved it (col as CVec4 / declared first, p assigned,
// a second p copy, int / __int64 halves, an inner helper: all 6; col read before the position: 47; colour stored
// first: 16; CVec2 / CVec4 / __m128 cannot be by-value parameters, C2719). Two variables never pack as the game:
// block scopes, constructor temporaries (a CVec4-derived CFadedColour(c, alpha)), SetFadeImage / a flash helper /
// both, else-if: VC packs the scoped fade colour with Place's temporaries (+0x10 / +0x08) and gives the flash colour
// its own slot (15); a by-value WithAlpha() temporary is copied through ints (74); declaration order of the two
// colours: no change (4).
bool CB3CarViewComponent::Func_BFCB0(bool flash, char m90)
{
    m_b4 = 0.0f;
    *(int *)(m_b8 + 4) = 0x02B9D6F8;
    // matching (esc633, the esc631 dead-tuple lever): the store goes through AssignRef, whose discarded reference
    // result is still a tuple when the block is scheduled; it keeps `push edi; xor edi,edi; test al,al` below the
    // +0xB4..+0xBC stores as in the game (40 -> 22; AssignRef on +0xB4, +0xBC or m_active: 30-41)
    AssignRef(*(int *)m_b8, (int)0xFD462907);
    m_active = true;
    m_0B = false;
    int tex = g_feFade.m_texDict.m_textureId;
    m_90 = m90;
    m_e4 = flash;
    m_fade = 0;
    m_flash = 0;
    if (!flash) {
        g_feFade.m_texDict.m_layers[m_layer].mode = 8;
        m_fade = (CFeSprite *)g_feFade.m_texDict.Alloc(tex, m_layer);
    } else {
        g_feFade.m_texDict.m_layers[m_layer].mode = 2;
        m_flash = (CFeSprite *)g_feFade.m_texDict.Alloc(tex, m_layer);
    }
    m_c0 = krFullScale;
    *(float *)m_c4 = 0.0f;
    m_c8 = 0.0f;
    m_d0[0] = (int)g_feTextures->Find("Camchange");
    m_d0[1] = (int)g_feTextures->Find("Camchange2");
    m_d0[2] = (int)g_feTextures->Find("Camchange3");
    m_d0[3] = (int)g_feTextures->Find("Camchange4");
    m_d0[4] = (int)g_feTextures->Find("Camchange5");
    CVec4 colour;
    if (m_fade) {
        colour = g_feFade.m_white;
        colour.w = m_c0;
        m_fade->SetImage(&kPicturePosition, &kPicturePivot, &kPictureSize, &colour, (CTexture *)m_d0[0],
                         &kPictureUV0, &kPictureUV1, 0);
    }
    if (m_flash) {
        // i4x: the same colour variable (SetImage only reads it: with the harness callee's pin gone it does not escape)
        colour = g_feFade.m_white;
        colour.w = 0.0f;
        m_flash->Place(kPicturePosition, kPicturePivot, kPictureSize, colour, Draw2DSprite);
    }
    C_vt_003A9AEC *comp = &m_component;
    comp->Activate();
    g_viewCamera.m_target = (CViewTarget *)comp;
    *(CViewCamera **)((char *)comp + 0x40) = &g_viewCamera;
    float turn = krStartAngle;
    if (m_e4)
        turn = 0.0f;
    // the orbit block: the distance first (the game loads the 9.0f at the join and stores it last)
    m_84 = krFirstDistance;
    m_88 = turn;
    m_8c = krFullScale;
    m_80 = krFullScale;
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
    g_frontEnd.Func_154A0();
    g_frontEnd.StopMovie();
    g_viewCamera.m_target = (CViewTarget *)comp;
    *(CViewCamera **)((char *)comp + 0x40) = &g_viewCamera;
    m_0c = 0;
    return true;
}

// FUNCTION: 0x000c0020
void CB3CarViewComponent::SetSelection(CgsID id, int c)
{
    m_vehicle = id;
    m_a0 = c;
    m_ec = 0.0f;
    m_e8 = 0;
}

// FUNCTION: 0x000c0060
void CB3CarViewComponent::SetSlotFlag(int v)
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
    e->type  = VALUE_FLOAT;
    e->var   = var;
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

// RegisterVehicleValues (esc643): the game computes each &widget->m_phys[slot][k] BEFORE its Register call (into EBP), reloading widget
// from its stack slot each time: widget behaves as memory a call could change, so VC cannot forward-substitute
// the address past the call (a /GL probe with `g_esc = &widget` gives the same shape). Without it every direct
// form sinks the address below the call (90) and a shared row pointer gives `add ebp,4` (23). Tried before:
// CONV_STACK(widget)/(slot), named float* locals, no r local, row per call/at top, mixed row/direct, a real
// Register body, a non-forced/member/reference RegisterFloat helper (esc254, esc306, hk3_30, esc643: 23-95).
// FUNCTION: 0x000c0080
void __stdcall RegisterVehicleValues(CB3CarViewComponent *MATCH_VOLATILE widget, int slot)   // MATCH_VOLATILE: only matching form, esc643
{
    char name[16];
    char cfg[0x100];
    CgsIDToString(*(CgsID *)((char *)&g_feShowCars[slot] + 0x1970), name);
    char *p = name + 11;
    while (*p == ' ' && p >= name)
        *p-- = 0;
    sprintf(cfg, "../Export/ValueDB/VehiclePhysics/%s.cfg", name);
    RegisterPhysFloat(&g_valueDB->m_registry, "Mass (Kg)", "Physics/Vehicle", &widget->m_phys[slot][0], cfg, 0.0f, 0.0f, 0, 0);
    RegisterPhysFloat(&g_valueDB->m_registry, "Max Speed In Boost", "Physics/Race Car/Misc", &widget->m_phys[slot][1], cfg, 0.0f, 0.0f, 0, 0);
}

// FUNCTION: 0x000c01e0
void CB3CarViewComponent::UnregisterValues(int slot)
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
    ((CB3PlayerCar *)ShowCar(slot))->SetCar(~(CgsID)0);
}

// FUNCTION: 0x000c0230 ?Func_C0230@CB3CarViewComponent@@QAEXXZ (h5w MATCH 71 -> 0: the two axle points are CVec2 locals `front` / `rear` filled x, x, y, y (47: the game's frame, their x components stay in the vectors' slots), the angle is AtanDeg(v.y / v.x) while k = 1 / v.x is its own value (11), and +0x48 is zeroed before y is raised (0). History: w25c 96 -> 71: `float ka = k * a; y = ka * v.y + y;` (the one-line `k * a * v.y` made VC reuse the AtanDeg argument k * v.y and drop the game's second multiply by v.y: 96 -> 73), the matrix's z row stored through `car + 0x48` (the game's `[ebx+0x48]`) not `m->row[3].z` (73 -> 71); left: frame 0xE8 vs 0xF8 (everything from the tilt block on sits 0x10 lower: the game has one more 16-byte slot below `ext`), the game re-reads +0x560/+0x568 (ours reuses the compare's XMM0 load: movaps xmm3,xmm0), k stored to [esp+0x10] before the k * v.y product (ours after, in its own register); esc412 122 -> 96: the "param homes" esc398 read in the tilt block are a CVec2 temporary copied by dwords into a declared-then-assigned CVec2 (`CVec2 v; v = CVec2(a, c) - CVec2(b, d);` = the game's temp [esp+0x10] -> [esp+0x20] int copies, as 0x1C2BC0's scale2), k = 1.0f / v.x, AtanDeg(k * v.y) and `k * a * v.y` (the game re-reads v.y from [esp+0x24]) replace esc398's SSE ReciprocalOf/ScaleBy (dropped); the compare re-reads +0x568/+0x560 directly and c/d are loaded again inside the block (106); `v = CVec2(a - b, c - d)` 102; left: the game frame is 0x10 larger (0xF8: y at [esp+0x1c], a spilled at [esp+0x30], b at [esp+0x28]), k is stored to the dead temp slot [esp+0x10] before the k * v.y product (ours after), and the Rotation result copy; esc398 122 with the SSE-intrinsic helpers; the game's tilt block stores a-b to [esp+0x10] and c-d to [esp+0x14], int-copies them to [esp+0x20]/[esp+0x24] (the helper param homes), divss/mulss read those homes, k goes back to [esp+0x10]; ours now goes through lea + movaps loads instead; switch layout, callee conventions (SetCar this=ESI, UnregisterValues, Release, RegisterVehicleValues, Rotation, operator*/= out of line) and the first two thirds match; left: the tilt block (the game re-reads +0x560/+0x568 for the compare, spills a-b and c-d through stack slots and keeps a 0xF8 frame; ours 0xE8) and the Rotation result copy; tried: local vs direct reads, copy-init vs assign of the Rotation result, forceinline reciprocal/scale helpers)
// The show-car state machine (this=EDI; called every frame from Slot0). m_a4 0: when the wanted
// car (m_vehicle) differs from the shown one, load it into the other slot (m_slotA); 1: wait until
// it has loaded, then swap it in as the centre car (m_slotB) and place it in the showroom.
void CB3CarViewComponent::Func_C0230()
{
    switch (m_a4) {
    case 0:
        if (ShowCarId(m_ac) != m_vehicle) {
            m_slotA = (m_ac + 1) % 2;
            ((CB3PlayerCar *)ShowCar(m_slotA))->SetCar(m_vehicle);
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
            ((CB3PlayerCar *)ShowCar(m_slotA))->SetCar(m_vehicle);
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
        if (!((CB3PlayerCar *)ShowCar(m_slotA))->Slot0())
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
        if (*(signed char *)(mi + 0xD) > 2 && *(float *)(car + 0x568) > *(float *)(car + 0x560)) {
            // Tilts the car about its x axis so that it stands on both axles: the angle of the line from the
            // rear point to the front one (x = along the car, y = height).
            CVec2 front;
            front.x = *(float *)(mi + 0xBB8);
            CVec2 rear;
            rear.x = *(float *)(mi + 0xC38);
            front.y = *(float *)(car + 0x560);
            rear.y = *(float *)(car + 0x568);
            CVec2 v;
            v = front - rear;
            float k = 1.0f / v.x;
            float ang = AtanDeg(v.y / v.x);
            CMatrix *m = (CMatrix *)(car + 0x10);
            CMatrix rot;
            rot = CMatrix::Rotation(m->row[0], -ang);
            *(float *)(car + 0x48) = -rear.x;
            *m = *m * rot;
            *(float *)(car + 0x48) = 0.0f;
            float ka = k * front.x;
            y = ka * v.y + y;
        }
        *(float *)(car + 0x44) = y;
        m_ac = m_slotA;
        m_slotB = m_slotA;
        m_slotA = -1;
        if (!m_e4)
            m_88 = krStartAngle;
        else
            m_88 = 0.0f;
        mi = *(char **)(car + 0x50);
        CVec4 ext = Vec4Sub(*(CVec4 *)(mi + 0xE80), *(CVec4 *)(mi + 0xE90));
        m_80 = ext.y * krHeightShare;
        *(CVec4 *)m_70 = ext * krTargetShare;
        ((float *)m_70)[0] = 0.0f;
        ((float *)m_70)[2] = 0.0f;
        m_84 = *(float *)(*(char **)(car + 0x50) + 0x14) * krDistancePerLength;
        if (m_84 > 8.0f && 12.0f > m_84)
            m_84 = 8.0f;
        if (!m_e4)
            SetSlotFlag(g_feLobby.SlotIndex(g_feLobby.m_selected));
        m_a4 = 0;
    }
    }
}

// The turntable's axis and up vector (0.0, 1.0, 0.0, 0.0).
#include "core/vec4init.h"

// FUNCTION: 0x000c07e0
// Matching notes. m16w 12 -> 0: only the XMM registers of row 0 (game XMM0) and of the row 1 / 2 copies (XMM1) were
// exchanged. The product stands in equal arms, which counts row 0 twice and raises it; the splatted k is formed in front
// of the arms (inside them its `lea` takes EAX in one arm and ECX in the other, and the arms are not joined: 21); only
// the product is in the arms, not the subtraction (37). esc297: the +0x40 back-pointer is stored through the reloaded
// `g_viewCamera.m_target` (keeps the vptr load behind it).
// Turntable camera of the showroom (this=ESI, dt = float bits on the stack): spins the car
// around the vertical axis, aims the view at the car and updates the shared view camera.
void CB3CarViewComponent::Func_C07E0(int dt)
{
    float ft = *(float *)&dt;
    ((CViewTarget *)&m_component)->m_fov = krViewFov / m_8c;
    m_88 = ft * krSpinSpeed + m_88;
    if (m_88 > 360.0f)
        m_88 = m_88 - 360.0f;
    CMatrix m;
    m = CMatrix::Rotation(kTurnAxis, m_88);
    m.row[3] = m.row[2] * -m_84;
    m.row[3].y = m_80;
    m = CamLookAt(&m, (const CVec4 *)m_70, &kTurnAxis);
    if (m_90) {
        // m.row[3] -= m.row[0] * k; the two arms are equal on purpose (matching notes)
        float k = -1.0f;
        __m128 kk = _mm_load_ps1(&k);
        CVec4 d;
        if ((int)this > 0)
            d.v = _mm_mul_ps(m.row[0].v, kk);
        else
            d.v = _mm_mul_ps(m.row[0].v, kk);
        m.row[3] -= d;
    }
    ((CViewTarget *)&m_component)->m_placement.FromMatrix(m);
    C_vt_003A9AEC *comp = &m_component;
    g_viewCamera.m_target = (CViewTarget *)comp;
    CViewCamera *cam = &g_viewCamera;
    *(CViewCamera **)((char *)g_viewCamera.m_target + 0x40) = cam;
    float step = g_timeStep;
    comp->Notify(step);
    cam->Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
}

extern float g_fe_3EB140[3];            // 0x003EB140: 145, 185, 145 (camera swing angles)

// FUNCTION: 0x000c0960
// Camera of the showroom's intro (this=ESI, dt = float bits on the stack): m_e8 is the shot
// (0..3 swing the camera in on the selected car, 4 is the turntable), m_ec its clock.
// Matching notes (esc161, esc172): `CMatrix r = cam * r2; cam = r;` reads the product from its slot;
// the b[] term is read into a local before the MinF asm; a/c are block locals per case (function-scope
// a/c reverse the four Lerp result slots); case 4's y is scaled in place (`y = ..; y *= lo - hi;`). The
// out-of-line Lerp (0x340E0, vec4.h's LerpCall since esc383; was a driver stand-in) is a COMDAT
// (`inline __declspec(noinline)`), so this caller assumes it clobbers every XMM register (case 3 re-zeroes
// for m_ec = 0).
void CB3CarViewComponent::Func_C0960(int dt)
{
    float ft = *(float *)&dt;
    CMatrix cam;
    cam.row[0].v = g_vecX.v;
    cam.row[1].v = g_vecY.v;
    cam.row[2].v = g_vecZ.v;
    cam.row[3].v = g_vecOrigin.v;
    switch (m_e8) {
    case 0: {
        float t = m_ec * 0.33333334f;
        cam = CMatrix::Rotation(kTurnAxis, g_fe_3EB140[0]);
        cam.row[3] = LerpCall(kSwingStart, kSwingEnd, t);
        if (!m_flashing) {
            if (t > 1.0f && m_slotB != -1) {
                StartFlash(krFlashDelay);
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
        CVec4 a, c;
        float u = m_ec * krSwingRate;
        float *b = (float *)(*(char **)(ShowCar(m_slotB) + 0x50) + 0xE80);
        float h = b[1] - b[5];
        float bz = b[2];
        float lim = krFarthestDistance;
        float m = MinF(h * krFrontDistancePerHeight, lim);
        float y = m + bz;
        float k = h * krFrontHeightShare;
        cam = CMatrix::Rotation(cam.row[1], (g_fe_3EB140[2] - g_fe_3EB140[1]) * u + g_fe_3EB140[1]);
        CMatrix r2;
        r2 = CMatrix::Rotation(cam.row[0], -5.0f);
        CMatrix r = cam * r2;
        cam = r;
        c.x = b[0]; c.y = k; c.z = y;
        a.x = b[0] * -2.0f; a.y = k; a.z = y - 0.5f;
        cam.row[3] = LerpCall(c, a, u);
        if (!m_flashing) {
            if (m_ec + 0.06665f >= krFrontShotLength)
                StartFlash(krFlashDelay);
        }
        if (u >= 1.0f) {
            m_e8 = 2;
            m_ec = 0.0f;
        }
        break;
    }
    case 2: {
        CVec4 a, c;
        float u = m_ec * krSwingRate;
        float *b = (float *)(*(char **)(ShowCar(m_slotB) + 0x50) + 0xE80);
        float h = b[1] - b[5];
        float bz = b[6];
        float lim = krFarthestDistance;
        float m = MinF(h * krRearDistancePerHeight, lim);
        float z = bz - m;
        float hh = h * krRearHeightShare;
        cam = CMatrix::Rotation(cam.row[1], krRearTurn);
        CMatrix r2;
        r2 = CMatrix::Rotation(cam.row[0], krRearTilt);
        CMatrix r = cam * r2;
        cam = r;
        a.x = b[4] * -2.0f; a.y = hh; a.z = z;
        c.x = b[4]; c.y = hh; c.z = z;
        cam.row[3] = LerpCall(a, c, u);
        if (!m_flashing) {
            if (m_ec + 0.06665f >= krRearShotLength)
                StartFlash(0.5f);
        }
        if (u >= 1.0f) {
            m_e8 = 3;
            m_ec = 0.0f;
        }
        break;
    }
    case 3: {
        CVec4 a, c;
        float u = m_ec * 0.5f;
        float *b = (float *)(*(char **)(ShowCar(m_slotB) + 0x50) + 0xE80);
        float h = b[1] - b[5];
        float bx = b[0];
        float lim = 6.5f;
        float m = MinF(h * 2.5f, lim);
        float p = m + bx;
        float k = h * krSideHeightShare;
        cam = CMatrix::Rotation(kTurnAxis, krSideTurn);
        a.x = p; a.y = k; a.z = b[2] + b[0];
        c.x = p; c.y = k; c.z = 0.0f;
        cam.row[3] = LerpCall(a, c, u);
        if (!m_flashing) {
            if (m_ec + 0.06665f >= krSideShotLength)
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
        m_88 = m_88 - ft * krSpinSpeed;
        if (m_88 > 360.0f)
            m_88 = m_88 - 360.0f;
        float s = Sin((m_88 + 225.0f) * DEG_TO_RAD);
        float lo = b[1];
        float hi = b[5];
        cam = CMatrix::Rotation(kTurnAxis, m_88);
        cam.row[3] = cam.row[2] * -m_84;
        cam.row[3].y = s * 0.4f + 0.75f;
        cam.row[3].y *= lo - hi;
        cam = CamLookAt(&cam, (const CVec4 *)m_70, &kTurnAxis);
        break;
    }
    }
    ((CViewTarget *)&m_component)->m_placement.FromMatrix(cam);
    C_vt_003A9AEC *comp = &m_component;
    float step = g_timeStep;
    comp->Notify(step);
    ((CViewTarget *)&m_component)->m_fov = krViewFov;
    g_viewCamera.Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    m_ec = ft + m_ec;
}

// FUNCTION: 0x000c1270
void CB3CarViewComponent::StartFlash(float length)
{
    if (!m_flashing) {
        m_flashTime = 0.0f;
        m_flashing = true;
        m_flashLength = length;
    }
}

// FUNCTION: 0x000c12a0
// esc322 MATCH: the game loads m_flashTime and adds dt from its stack home; written `m_flashTime + dt`
// we loaded dt first (score 6 through ~27 forms: pins, struct param, operand order, `+=`). Reading and
// writing the field through a `float &` reference local (or a `float *` local) makes the field the
// loaded operand.
void CB3CarViewComponent::UpdateFlash(float dt)
{
    CONV_STACK(dt);
    if (m_flashing) {
        CVec4 colour;
        colour.v = g_feFade.m_white.v;
        float &time = m_flashTime;      // esc322: the reference makes the field the loaded operand of the add
        float t = time + dt;
        float f = t / m_flashLength;
        time = t;
        if (f < krFlashPeak)
            f = f * 7.501875f;
        else
            f = 1.0f - (f - krFlashPeak) * 1.1538018f;
        if (t >= m_flashLength) {
            f = 0.0f;
            m_flashing = false;
        }
        colour.w = f * krFlashAlpha;
        m_flash->colour = colour;
    }
}

// FUNCTION: 0x000c1350
// Per-frame fade of the image sprite (this=ESI, dt = float bits on the stack): state 0 = fully
// shown, 1 = fading out, 2 = hidden (voice stopped), 3 = fading in; then steps the sprite's
// texture through m_d0 on a timer and writes the fade level into its alpha.
void CB3CarViewComponent::Func_C1350(int dt)
{
    float ft = *(float *)&dt;
    switch (m_a8) {
    case 0:
        m_c0 = 1.0f;
        break;
    case 1:
        m_c0 = m_c0 - ft * krTiltAngle;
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
        m_c0 = ft * krTiltAngle + m_c0;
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
            m_c8 = m_b4 + krFadeMargin;
            m_cc = next;
        }
    }
    CVec4 colour = g_feFade.m_white;
    colour.w = m_c0;
    m_fade->colour = colour;
}

// FUNCTION: 0x000c14d0
// Slot 0: per-frame update; `arg` carries the frame time (float bits).
void CB3CarViewComponent::Slot0(int arg)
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
void CB3CarViewComponent::Release()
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
    (&m_component)->Stop();
    if (m_fade) {
        g_feFade.m_texDict.Free(m_layer, m_fade);
        m_fade = 0;
    }
    if (m_flash) {
        g_feFade.m_texDict.Free(m_layer, m_flash);
        m_flash = 0;
    }
    ReleaseVoice(g_sfx.m_voice);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec2init.h"
#include "core/vec4init.h"
float g_fe_3EB140[3] = { 145.0f, 185.0f, 145.0f };       // 0x003EB140
// ==== end of data ====
