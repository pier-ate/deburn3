// The tags drawn above cars in the world: a rival's place, name or damage in a race, and the money that a crashed car is
// worth (0x18EA50-0x18FE20).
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

const float krTagFadeOutScale = 1.75f;
const float krTagFadeInScale  = 0.5f;
const float krTagFullScale    = 1.25f;

#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include "rw/rwcore.h"
#include "cg1/twod.h"
#include "fx/fxtypes.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "core/matrix.h"
#include "core/vec4init.h"
#include "camera/cartables.h"
#include "frontend/fetext.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "game/racers.h"
#include "vehicle/raceresults.h"
#include "audio/sound3d.h"
#include "cg1/viewcamera.h"
#include "app/racetask.h"
#include "gamemodes/gamemode.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
const float krTagHalf       = 0.5f;
const float krTagGrowth     = 1.5f;
const float krFlagScale     = 0.5f;
const float krTagMaxWidth   = 320.0f;
const float krTagFullAlpha  = 1.0f;
const float krTagNearestZ   = 1.0f;
const float krTagShrinkZ    = 75.0f;
const float krTagHideZ      = 2.0f;
const float krTagTextWidth  = 0.9f;
const float krTagLines      = 2.0f;
const float krTagSolidZ     = 2.7f;
const float krTagFadeRange  = 25.0f;
const float krTagFadeZ      = 175.0f;
const float krTagFadeZCrash = 100.0f;
const float krTagFullHeight = 1.0f;
const float krTagMinWidth   = 20.0f;
const float krTagMinHeight  = 7.0f;
const float krTagBarZ       = 35.0f;

const float krNameFadeDepthValue = krTagFadeZCrash - krTagShrinkZ;      // 0x0060E570 25
const float krTagMaxZ = krTagFadeZ + krTagFadeRange;                    // 0x0060E560 200
const float krTagMaxZCrash = krTagFadeZCrash + krTagFadeRange;          // 0x0060E540 125

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants492(float r) { return r * krTagFadeInScale + r * krTagGrowth + r * krTagFullHeight; }

void HudBeginBatch();               // 0x001C72F0 (2D library)
void HudEndBatch();                     // 0x001C6F30
void Set2DMode(int mode);               // 0x001C82E0 (batch2d.cpp)

// The crashed cars (0x00731E90, count 0x00731F9C), the CPoolCar of vehicle/entitytable.cpp: wrecks of racers and of traffic.
struct CHudCar
{
    // 0x0018EF10: draws one car's tag.
    void DrawTag(int idx, void *tags, int money, float scale, bool flag);
};
#define g_numFlowCars IN_OBJECT(g_world, 0x12359c, int *)  // 0x00731F9C
#define g_flowCarTags IN_OBJECT(g_world, 0x123490, CHudCar *(*)[])  // 0x00731E90

// Set2DZTest(false) as it is expanded in this module (state2d.cpp:0x1C8690).
static __forceinline void Set2DZTestOff()
{
    if (g_2dZTest) {
        if (g_2dBatchCount > 0)
            Flush2D();
        RwXbSetRenderState(0x8F, 0);
        g_2dZTest = false;
    }
}

// ---- 0x18EA50: the tags above the rivals (DrawResultTags) ----
void Set2DZTest(bool enable);         // 0x001C8690 (state2d.cpp)
void Set2DStateB(int index);            // 0x001C83D0

// 0x18F060: draws the tag (see DrawTagSprite below).
void __stdcall DrawTagSprite(CVec4 *pos, void *tags, unsigned short *text, int a, int b, int c,
                             float scale, int money, bool moneyTag, float flagScale);

// DrawResultTags calls CVec4::Length (0x13C10); it must do so through this wrapper, which must be inline and never
// expanded.
inline __declspec(noinline) float ResultLengthOf(const CVec4 &v) { return v.Length(); }

// A racer as the tags read it (a CRacer: progress block at +0x10D0).
struct CResultRacer
{
    char          pad0000[0x10D0];
    CRaceProgress progress;             // +0x10D0 (rank at +0x10D0, finished at +0x1170, slot at +0x19BC)
};
// What the tags read of a racer's car: world matrix (row 3 = position) and the top of its body.
struct CResultCarPart { char pad00[0xE84]; float m_boxMaxY; };
struct CResultCarDef  { char pad00[0x40]; CResultCarPart *m_model; };
struct CResultCar
{
    char           pad000[0x204];
    CMatrix       *m_matrix;            // +0x204
    char           pad208[0xCC0 - 0x208];
    CResultCarDef *m_definition;               // +0xCC0
};

// FUNCTION: 0x0018ea50
// Draws a tag with the place in the race above every other racer's car, as local racer `view` sees them, while that one is
// neither crashing nor out of the race. Sorts the cars by their distance from the camera and draws the nearest last. The place
// is the racer's rank; in Road Rage it is one more than the number of racers still racing that are ahead.
void __stdcall DrawResultTags(CRaceResults *results, int view)
{
    bool begun = false;
    if (results->modeValue && (void *)g_session != (void *)&g_tracker) {
        CResultRacer *self = (CResultRacer *)&g_raceState.racerPool[view];
        int selfSlot = self->progress.slot;
        if (!self->progress.crashing && !self->progress.finishReason) {
            int n = g_raceState.numRacers;
            CVec4 camPos;
            camPos = g_graphicsManager.m_currentView->m_target->m_placement.pos;
            float dist[kMaxRacers];
            int order[kMaxRacers];
            for (int i = 0; i < n; i++) {
                order[i] = -1;          // must be set in this loop, not in one of its own
                CResultCar *car = (CResultCar *)g_slotCars[i].car;
                float d;
                if (car) {
                    CVec4 p = car->m_matrix->row[3];
                    CONV_EXPOSE(p);
                    CVec4 diff = Vec4Sub(p, camPos);
                    d = ResultLengthOf(diff);
                } else {
                    d = 0.0f;
                }
                dist[i] = d;
            }
            for (int i = 0; i < n; i++) {
                int rank = n - 1;
                for (int j = 0; j < n; j++) {
                    if (i != j) {
                        if (dist[i] > dist[j])
                            rank--;         // must be two statements
                        else if (dist[i] == dist[j] && i < j)
                            rank--;
                    }
                }
                order[rank] = i;
            }
            for (int s = 0; s < n; s++) {
                int idx = order[s];
                if (idx < 0 || idx == selfSlot)
                    continue;
                CResultRacer *other = (CResultRacer *)g_raceState.racers[idx];
                if (other->progress.crashing)
                    continue;
                int place;
                CB3StageLogic *mode = g_session ? g_session->m_mode : 0;
                if (mode && mode->IsRoadRage()) {
                    place = 0;
                    for (int j = 0; j < n; j++) {
                        CResultRacer *r = (CResultRacer *)g_raceState.racers[j];
                        if (r != other && r->progress.IsAheadOf(&other->progress) && !r->progress.finished)
                            place++;
                    }
                } else {
                    place = other->progress.rank - 1;
                }
                if (place < 0 || place >= n)
                    continue;
                CResultCar *car = (CResultCar *)g_slotCars[idx].car;
                CVec4 pos = car->m_matrix->row[3];
                pos.y = car->m_definition->m_model->m_boxMaxY + pos.y;
                if (!begun) {
                    begun = true;
                    HudBeginBatch();
                    Set2DMode(0);
                    Set2DStateB(0);
                    Set2DZTest(true);
                }
                DrawTagSprite(&pos, results, (unsigned short *)g_textBank->strings[1993 + place], s, (int)other,
                              (int)self, 0.0f, 0, 0, krHalfFrame);
            }
            if (begun) {
                if (g_2dBatchCount > 0)
                    Flush2D();
                HudEndBatch();
            }
        }
    }
}

// FUNCTION: 0x0018ee10
// Draws the money tag of every crashed car.
void __stdcall DrawHudCarTags(void *arg)
{
    bool begun = false;
    if ((void *)g_session != (void *)&g_tracker) {
        int n = g_numFlowCars;
        for (int i = 0; i < n; i++) {
            CHudCar *car = g_flowCarTags[i];
            int id = CrashedCarValue(&g_breakerState, (int)car);
            if (!begun) {
                begun = true;
                HudBeginBatch();
                Set2DMode(0);
                Set2DStateB(0);
                Set2DZTestOff();
            }
            car->DrawTag(i, arg, id, 0.5f, false);
        }
        if (begun) {
            if (g_2dBatchCount > 0)
                Flush2D();
            HudEndBatch();
        }
    }
}

// ---- 0x18EF10 ----
// What DrawTag reads of the car (CCarEntity's layout, vehicle/carentity.h, plus fields it lacks).
struct CTagHeightSrc { char pad00[0xE84]; float m_boxMaxY; };       // the object at (car+0xCC0)->+0x40
struct CTagHeightHolder { char pad00[0x40]; CTagHeightSrc *m_model; };
struct CTagRacerId { char pad00[0x1970]; CgsID m_carId; };       // the racer's car id
struct CHudCarView
{
    char              pad000[0x204];
    CMatrix          *m_matrix;         // +0x204 world matrix (row 3 = position)
    char              pad208[0x215 - 0x208];
    char              m_control;        // +0x215 1 = a local player's car
    char              pad216[0xCC0 - 0x216];
    CTagHeightHolder *m_definition;            // +0xCC0
    char              padCC4[0x13F4 - 0xCC4];
    CTagRacerId      *m_racer;          // +0x13F4
    char              pad13F8[0x242A - 0x13F8];
    unsigned char     m_traffic;        // +0x242A traffic model index
};
#define g_trafficCarIds IN_OBJECT(g_world, 0x39170, CgsID (*)[])  // 0x00647B70 (vehicledamage.cpp)
extern const int g_hudCarText[];        // 0x003A00C8 text ids of the player cars' tag names (per car)
extern const int g_hudTrafficText[];    // 0x003A0970 text ids of the traffic models' tag names
extern float g_hudTagHeight;            // 0x00494E70 the height of the car whose money tag is drawn, in metres
extern unsigned short g_hudTagName[64]; // 0x00494E78 (the last character is forced to 0)

// 0x18F060: draws the tag.
void __stdcall DrawTagSprite(CVec4 *pos, void *tags, unsigned short *text, int a, int b, int c,
                             float scale, int money, bool moneyTag, float flagScale);

// What the `tags` pointers of this file are: the race results (world+0x126B50) and behind them a text for each car.
struct CTagTexts : CRaceResults
{
    unsigned short text[1][64];         // +0x24 one for each of g_flowCarTags (more than one)
};
typedef char CheckSize_CTagTexts[offsetof(CTagTexts, text) == 0x24 ? 1 : -1];

// FUNCTION: 0x0018ef10 ?DrawTag@CHudCar@@QAEXHPAXHM_N@Z
// Draws the money tag of one car: the amount as text, and the name of the player's car or the traffic model
// (cut to 63 characters). For `scale` see DrawTagSprite.
void CHudCar::DrawTag(int idx, void *tags, int money, float scale, bool flag)
{
    CONV_STACK(money);
    CHudCarView *car = (CHudCarView *)this;
    CTagHeightHolder *h = car->m_definition;
    CVec4 pos;
    g_hudTagHeight = h->m_model->m_boxMaxY;
    pos = car->m_matrix->row[3];
    pos.y += h->m_model->m_boxMaxY;
    unsigned short *text = ((CTagTexts *)tags)->text[idx];
    FormatMoney(text, money);
    int nameId;
    if (car->m_control == 1) {
        int i = FindCarIndex(car->m_racer->m_carId);
        nameId = i > -1 ? g_hudCarText[i] : 0x4E9;
    } else {
        int i = FindTrafficIndex(g_trafficCarIds[car->m_traffic]);
        nameId = i > -1 ? g_hudTrafficText[i] : 0x4E9;
    }
    const unsigned short *s = g_textBank->strings[nameId];
    unsigned short *d = g_hudTagName;
    *d = *s;
    for (;;) {
        if (*s == 0)
            goto copied;
        s++;
        unsigned short c = *s;
        d++;
        *d = c;
        if (d < &g_hudTagName[63])
            continue;
        g_hudTagName[63] = 0;
        break;
    }
copied:
    float flagScale = flag ? krFlagScale : 0.0f;
    DrawTagSprite(&pos, tags, text, -1, 0, 0, scale, money, 1, flagScale);
}

// ---- 0x18F060: one name tag / money tag ----
#include "frontend/feicons.h"
#include "hud/hudwidget.h"
#include "render/graphicsmgr.h"
#include "cg1/fenode.h"
#include "score/combo.h"
void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);     // 0x1C7C90

static __forceinline CVec4 TagV4(float x, float y, float z, float w)
{
    CVec4 r;
    r.v = _mm_set_ps(w, z, y, x);
    return r;
}
// The tag colours. SVec4Init is described in core/vec4init.h.
static SVec4Init kTagOrangeData(0.49f, 0.25f, 0.0f, 1.0f);             // 0x416830
static SVec4Init kTagRedData(0.5f, 0.0f, 0.0f, 1.0f);                  // 0x416840
static SVec4Init kTagGreyData(0.5f, 0.5f, 0.5f, 1.0f);                 // 0x416850
static SVec4Init kTagBlueData(0.125f, 0.25f, 0.5f, 1.0f);              // 0x416860
static SVec4Init kTagDimData(0.5f, 0.5f, 0.5f, 1.0f);                  // 0x416870
#define kTagOrange ((const CVec4 &)kTagOrangeData)
#define kTagRed ((const CVec4 &)kTagRedData)
#define kTagGrey ((const CVec4 &)kTagGreyData)
#define kTagBlue ((const CVec4 &)kTagBlueData)
#define kTagDim ((const CVec4 &)kTagDimData)


// What DrawTagSprite reads of a racer. TAG_HEALTH is the health of its car, TAG_FLAG its kind (0 = a local player).
#define TAG_PROGRESS(r) (&((CRacer *)(r))->progress)
#define TAG_STATE(r)    TAG_PROGRESS(r)->state
#define TAG_FINISHED(r) TAG_PROGRESS(r)->finished
#define TAG_COMBO(r)    (&((CRacer *)(r))->progress.combo)
#define TAG_HEALTH(r)     TAG_PROGRESS(r)->carHealth
#define TAG_FLAG(r)     TAG_PROGRESS(r)->kind

// g_graphicsManager + 0x580 (0x4D66F0): the camera's world -> clip matrix.
#define TAG_CLIP_MATRIX (*(const CMatrix *)g_graphicsManager.m_viewProjMatrix)
struct CTagV3 { float x, y, z; };       // a point without w (RwV3d-like)
struct CTagV4 { float x, y, z, w; };    // an unaligned 4-vector (movups store)

// HAND-ASM: Criterion's point transform (v.x * row0 + row3 + v.y * row1 + v.z * row2), as expanded at
// 0x18F161..0x18F19F. The result is stored unaligned.
static __forceinline void TagTransformPoint(CTagV4 *out, const CTagV3 *v, const CMatrix *m)
{
#if defined(_M_IX86)
    __asm {
        mov     eax, v
        mov     ecx, m
        movss   xmm2, [eax]
        shufps  xmm2, xmm2, 0
        mulps   xmm2, [ecx]
        movss   xmm1, [eax+4]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, [ecx+16]
        movss   xmm3, [eax+8]
        shufps  xmm3, xmm3, 0
        mulps   xmm3, [ecx+32]
        addps   xmm2, [ecx+48]
        mov     eax, out
        addps   xmm2, xmm1
        addps   xmm2, xmm3
        movups  [eax], xmm2
    }
#else
    out->x = v->x * m->row[0].x + m->row[3].x + v->y * m->row[1].x + v->z * m->row[2].x;
    out->y = v->x * m->row[0].y + m->row[3].y + v->y * m->row[1].y + v->z * m->row[2].y;
    out->z = v->x * m->row[0].z + m->row[3].z + v->y * m->row[1].z + v->z * m->row[2].z;
    out->w = v->x * m->row[0].w + m->row[3].w + v->y * m->row[1].w + v->z * m->row[2].w;
#endif
}

// inline_depth(0) here keeps CVec4::operator= (0x116A0) a call in these helpers, while they are expanded themselves.
#pragma inline_depth(0)

// A colour that is set member by member at first use (the health bar's black frame).
struct CTagColour : CVec4
{
    CTagColour(float r, float g, float b, float a)
    {
        x = r;
        y = g;
        z = b;
        w = a;
    }
};
// How far left of the middle the health bar begins, in the bar's units (0x3B1F44).
// Must be a function: the original sets its static at first use.
static __forceinline float TagBarLeft() { return 16.5f; }

// Hands a set-up sprite to its draw callback.
static __forceinline void TagDrawSprite(CFeSpriteDef &spr, SFeIconRect &out)
{
    out.colour = spr.colour;
    out.pos = spr.pos;
    out.size = spr.size;
    ((void (*)(SFeIconRect *, void *))spr.draw)(&out, &spr.invSize);
}
#pragma inline_depth()

// Must stay as they are: tri at the top of the function, the bar's height written out twice, `inv` as the health bar's unit,
// `bar * 2.0f` again in the money line's call, `name = true` in both cases of case 5, `mine` set in two cases (it keeps
// the CurrentEvent call in front of CheckIfNeedRevenge), TransformPoint called directly.
// FUNCTION: 0x0018f060
// Draws one tag at the world position *pos.
// - Works out where it is on the screen and how big; gives up if it is behind the camera or off the screen.
// - Chooses its colour, how far it has faded, and what to draw:
//   a money tag (moneyTag) is the amount, the car's name under it and an upright line beside both. It takes its colour from the
//   amount; as `scale` grows it fades in up to 0.5 and out from 1.25 to 1.75, but the one caller always passes 0.5;
//   a rival's tag is a triangle when far away and `text` when near, as `enabled` and the style (modeValue, from the game mode)
//   say, with a bar for the car's health (style 3) and the racer's name (styles 4 and 5, or a local player). It is red for
//   a racer with a revenge due and orange for the one just hit.
// - Draws the triangle or the text, then the money tag's name and line, the health bar, the racer's name.
// `tags` is the CRaceResults, `a` the tag's place in the drawing order, `b` the racer it is for, `c` the local racer who sees
// it. `flagScale` is where the text lies: 0 = to the right of the point, 0.5 = its middle on it.
void __stdcall DrawTagSprite(CVec4 *pos, void *tags, unsigned short *text, int a, int b, int c,
                             float scale, int money, bool moneyTag, float flagScale)
{
    CViewCamera *view = g_graphicsManager.m_currentView;
    // These must be declared in this order: it decides the operand order of the products below.
    CVec2 tri[3];               // the triangle marker
    CVec2 window = view->m_viewWindow;
    CVec2 invWindow = view->m_invWindow;
    CMatrix viewM = view->m_texProj;
    float w = (float)view->m_width;
    float h = (float)view->m_height;
    float halfW = 0.0f, halfBar = 0.0f;     // half the triangle's width and height
    bool healthBar = false;       // draw the health bar
    bool name = false;          // draw the racer's name
    float inv = invWindow.y / w;                      // later 1 / z, then the health bar's unit
    float aspect = inv * window.x * h;                // makes a height out of a width
    CVec2 zero(0.0f, 0.0f);     // the triangle's origin
    CVec2 anchor;               // the text position
    CVec2 textScale;            // must be a local of its own
    float nearZ = view->m_nearClip;
    float farZ = view->m_farClip;
    CMatrix clipM = TAG_CLIP_MATRIX;
    CTagV3 p = *(CTagV3 *)pos;
    CTagV4 clip;
    TagTransformPoint(&clip, &p, &clipM);

    if (b != 0) {
        if (!TAG_PROGRESS((void *)b)->active)
            return;
        if (TAG_STATE((void *)b) == 0)
            return;
    }
    CVec4 vp;                   // the tag in view space; x and y are then replaced by the screen position
#pragma inline_depth(0)         // must be called here, not through a helper
    vp.v = TransformPoint(viewM, *pos).v;
#pragma inline_depth()
    float z = vp.z;
    if (z <= nearZ)
        return;
    if (farZ <= z)
        return;

    bool box;                   // draw the triangle marker instead of the text
    if (moneyTag)
        box = false;
    else {
        if (((CRaceResults *)tags)->enabled[a] == 0) {
            box = true;
            if (z < krTagBarZ && ((CRaceResults *)tags)->count == 1) {
                box = false;
                ((CRaceResults *)tags)->enabled[a] = 1;
            }
        } else {
            box = false;
            if (krTagBarZ < z && ((CRaceResults *)tags)->count == 1) {
                box = true;
                ((CRaceResults *)tags)->enabled[a] = 0;
            }
        }
    }
    inv = 1.0f / z;
    vp.x = vp.x * inv * w;
    vp.y = vp.y * inv * h;
    float cw = (1.0f + (z - krTagNearestZ) * 0.013513514f) * invWindow.x * inv * w * 0.75f;    // the tag's width in pixels
    if (krTagMaxWidth < cw)
        cw = krTagMaxWidth;
    vp.y -= cw * aspect * 0.33333334f;                // must be written out, not taken from `bar`
    float bar = cw * aspect * 0.33333334f;            // the tag's height; a text line is twice that
    const float &sx = vp.x, &sy = vp.y;
    float tagH = invWindow.y * inv;
    tagH *= h;
    tagH *= g_hudTagHeight;
    tagH *= 0.5f;
    if (cw * -krTagHalf > sx)
        return;
    if (bar * -krTagHalf > sy)
        return;
    if (cw * krTagHalf + w < sx)
        return;
    halfBar = bar * krTagHalf;
    if (halfBar + h < sy)
        return;
    Set2DTexelBias(clip.z, clip.w);

    CVec4 col1, col2;
    CFeSpriteDef spr;           // every text and rectangle sprite of the tag
    SFeIconRect out;            // the transformed rectangle handed to its draw callback
    float alpha = krTagFullAlpha;
    if (moneyTag) {
        // Money tag: the colour follows the amount, the fading `scale`.
        if (money <= 2500)
            col1 = g_hudManager.lightBlue * kTagDim;
        else if (money <= 10000)
            col1 = kTagOrange;
        else
            col1 = g_hudManager.colourLo * kTagDim;
        col2 = kTagGrey;
        if (scale < krTagFadeOutScale) {
            if (scale < 0.5f)
                alpha = scale * 2.0f;
            if (krTagFullScale < scale)
                alpha = (krTagFadeOutScale - scale) * 2.0f;
            if (alpha < 0.1f)
                alpha = 0.0f;
        } else
            alpha = 0.0f;
        healthBar = false;
        name = false;
        col2.w = alpha;
    } else {
        switch (((CRaceResults *)tags)->modeValue) {
        case 1:
            col1 = kTagBlue;
            box = true;
            if (TAG_FLAG((void *)b) == 0)
                name = true;
            break;
        case 2:
            if (TAG_STATE((void *)b) == 3)
                box = true;
            if (TAG_FLAG((void *)b) == 0)
                name = true;
            if (TAG_PROGRESS((void *)c)->CheckIfNeedRevenge(TAG_PROGRESS((void *)b)))
                col1 = kTagRed;
            else if (b == TAG_COMBO((void *)c)->CurrentEvent())
                col1 = kTagOrange;
            else
                col1 = g_hudManager.textColour * kTagDim;
            break;
        case 4: {
            if (TAG_STATE((void *)b) == 3)
                box = true;
            bool mine;          // must be set in two cases
            if (b == TAG_COMBO((void *)c)->CurrentEvent())
                mine = true;
            else
                mine = false;
            if (TAG_PROGRESS((void *)c)->CheckIfNeedRevenge(TAG_PROGRESS((void *)b)))
                col1 = kTagRed;
            else if (mine)
                col1 = kTagOrange;
            else
                col1 = g_hudManager.textColour * kTagDim;
            name = true;
            break;
        }
        case 5:
            if (TAG_STATE((void *)b) == 3)
                box = true;
            if (TAG_FINISHED((void *)b)) {
                col1 = kTagRed;
                name = true;    // must be written in both cases
                box = true;
            } else {
                col1 = kTagGrey;
                name = true;
            }
            break;
        case 3:
            healthBar = !box;
            box = true;
            if (0.1f >= TAG_HEALTH((void *)b))
                col1 = kTagRed;
            else
                col1 = kTagBlue;
            break;
        }
        // Fades out with the distance (from 175 to 200 m, online from 100 to 125 m) and very close up.
        if (g_onlineStage) {
            if (krTagMaxZCrash < z)
                return;
            if (krTagFadeZCrash < z)
                alpha = 1.0f - (z - krTagFadeZCrash) * 0.04f;
        } else {
            if (krTagMaxZ < z)
                return;
            if (krTagFadeZ < z)
                alpha = 1.0f - (z - krTagFadeZ) * 0.04f;
        }
        if (z < krTagSolidZ) {
            if (z < krTagHideZ)
                return;
            alpha = (z - krTagHideZ) * alpha * 1.4285713f;
        }
        if (alpha > 1.0f)
            alpha = krTagFullAlpha;
    }
    col1.w = alpha;

    if (box) {
        // The triangle marker.
        halfW = cw * 0.3f;
        tri[0].x = sx - halfW;
        tri[0].y = sy - halfBar;
        tri[1].x = sx + halfW;
        tri[1].y = sy - halfBar;
        tri[2].x = sx;
        tri[2].y = sy + halfBar;
        Draw2DStrip(&col1, &zero, tri, 3);
    } else {
        // The tag text (the money amount for a money tag).
        if (cw < krTagMinWidth)
            cw = krTagMinWidth;
        if (bar < krTagMinHeight)
            bar = krTagMinHeight;
        float lineH = bar * 2.0f;
        anchor.x = sx;
        anchor.y = sy - bar;
        if (moneyTag) {
            textScale.x = krTagTextWidth;
            textScale.y = krTagTextWidth;
        } else {
            textScale.x = 0.03f;
            textScale.y = 0.03f;
        }
        CVec2 pivot(flagScale, 0.0f);
        spr.SetupStyledText(0.0f, 0.0f, lineH, text, &anchor, &pivot, &textScale, 2, &col1, g_graphicsManager.m_font);
        TagDrawSprite(spr, out);
    }

    if (moneyTag) {
        // The car's name under the amount, and the upright line beside both, down to the car.
        float line = bar * krTagLines;        // the height of a text line; must not be used in the call below
        anchor.x = sx;
        anchor.y = sy - bar;
        textScale.x = krTagTextWidth;
        textScale.y = krTagTextWidth;
        CVec2 pivot(0.0f, krTagFullAlpha);
        spr.SetupStyledText(0.0f, 0.0f, bar * 2.0f, g_hudTagName, &anchor, &pivot, &textScale, 2, &col2, g_graphicsManager.m_font);
        TagDrawSprite(spr, out);

        anchor.x = sx - 10.0f;
        anchor.y = sy - bar - line * 0.9f;
        CVec2 size(4.0f, line + tagH + bar);
        anchor.x -= 0.45f;
        anchor.y -= 0.45f;
        CVec2 rectPivot(0.0f, 0.0f);
        spr.SetupRect(&anchor, &rectPivot, &size, &col2);
        TagDrawSprite(spr, out);
    }

    if (healthBar) {
        // The health bar: a black frame, filled as far as the car is whole.
        static float s_scale = TagBarLeft();       // 0x754BB0 (guard bit 1 of 0x754BB4)
        static CTagColour s_black(0.0f, 0.0f, 0.0f, 1.0f);    // 0x754BA0 (guard bit 2)
        inv = cw * 0.015625f;   // the bar's unit
        if (inv < 0.5f)
            inv = 0.5f;
        float base = inv * 16.0f + sy;
        CVec4 barCol;
        if (0.1f >= TAG_HEALTH((void *)b))
            barCol = kTagRed;
        else
            barCol = g_hudManager.textColour * kTagDim;
        float x0 = sx - s_scale * inv;
        CVec2 rr[2];
        rr[0].x = x0;
        rr[0].y = base - inv;
        rr[1].x = inv * 34.0f + x0;
        rr[1].y = inv * 5.0f + base;
        CVec2 org(0.0f, 0.0f);
        Draw2DFlatRects(&s_black, &org, rr, 1);
        rr[0].x = x0 + inv;
        rr[0].y = base;
        float fill = TAG_HEALTH((void *)b) * 32.0f;
        rr[1].x = fill * inv + rr[0].x;
        rr[1].y = inv * 4.0f + base;
        CVec2 org2(0.0f, 0.0f);
        Draw2DFlatRects(&barCol, &org2, rr, 1);
    }

    if (name) {
        // The racer's name above the tag.
        if (bar < krTagMinHeight)
            bar = krTagMinHeight;
        float lineH = bar * 2.0f;
        anchor.x = sx;
        if (box)
            anchor.y = sy - (bar * 0.5f - 1.0f);
        else
            anchor.y = sy - (lineH * 0.5f - 1.0f);
        textScale.x = 0.03f;
        textScale.y = 0.03f;
        CVec2 pivot(0.5f, 1.0f);
        unsigned short *who = ((CRacer *)b)->progress.name;
        spr.SetupStyledTextB(0.0f, 0.0f, lineH, &anchor, &pivot, who, &textScale, 2, &col1, g_graphicsManager.m_font);
        TagDrawSprite(spr, out);
    }
}

// ==== data this file owns ====
#include "core/startvalue.h"
float g_hudTagHeight;                                    // 0x00494E70
unsigned short g_hudTagName[64];                         // 0x00494E78
// ==== end of data ====
