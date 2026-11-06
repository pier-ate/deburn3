// Vehicle models / entity classes, HUD car tags (provisional; config/tu_split.csv tu 492, 0x18EA50-0x18FE20).
#include "rw/rwcore.h"
#include "cg1/twod.h"
#include "fx/fxtypes.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "core/matrix.h"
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

void HudBeginBatch();               // 0x001C72F0 (2D library)
void HudEndBatch();                     // 0x001C6F30
void Set2DMode(int mode);               // 0x001C82E0 (mode=ESI; render2d_006.cpp)

// The cars drawn in the HUD (0x00731E90, count 0x00731F9C): the player car class (carentity.h).
struct CHudCar
{
    // 0x0018EF10 (this=ESI, idx=EAX, rest on the stack, ret 0x10): draws one car's tag.
    void DrawTag(int idx, void *tags, int money, float scale, bool flag);
};
extern int      g_hudCarCount;          // 0x00731F9C
extern CHudCar *g_hudCars[];            // 0x00731E90

// Set2DState8F(false) as it is expanded in this module (render2d_007.cpp:0x1C8690).
static __forceinline void Set2DState8FOff()
{
    if (g_2dState8F) {
        if (g_2dBatchCount > 0)
            Flush2D();
        RwXbSetRenderState(0x8F, 0);
        g_2dState8F = false;
    }
}

// ---- 0x18EA50: the name tags above the rival cars in a race with results (DrawResultTags) ----
void Set2DState8F(bool enable);         // 0x001C8690 (render2d_007.cpp; one stack argument, caller-pop)
void Set2DStateB(int index);            // 0x001C83D0 (index=ESI)

// 0x18F060 (edx = position, nine stack arguments, ret 0x24): draws the tag (see DrawTag below).
void __stdcall DrawTagSprite(CVec4 *pos, void *tags, unsigned short *text, int a, int b, int c,
                             float scale, int money, int one, float flagScale);

// The game calls CVec4::Length (0x13C10) out of line here; a wrapper keeps it a call. `inline` makes it
// a COMDAT like the real out-of-line copy, so the caller assumes the full clobber set (R8, esc174).
inline __declspec(noinline) float ResultLengthOf(const CVec4 &v) { return v.Length(); }

// A racer as the tags read it (a CRacer: progress block at +0x10D0).
struct CResultRacer
{
    char          pad0000[0x10D0];
    CRaceProgress progress;             // +0x10D0 (rank at +0x10D0, finished at +0x1170, slot at +0x19BC)
};
// What the tags read of a racer's car: world matrix (row 3 = position) and the height above it.
struct CResultCarPart { char pad00[0xE84]; float m_E84; };
struct CResultCarDef  { char pad00[0x40]; CResultCarPart *m_40; };
struct CResultCar
{
    char           pad000[0x204];
    CMatrix       *m_matrix;            // +0x204
    char           pad208[0xCC0 - 0x208];
    CResultCarDef *m_CC0;               // +0xCC0
};

// FUNCTION: 0x0018ea50 (NONMATCHING esc522 276 -> 208: the order[] fill and the distance loop are ONE loop in the source (the compiler splits the store out into the game's `rep stosd`, both under one n > 0 guard; two loops tested n twice; a shared `int i`, an outer `if (n > 0)` and a separate index were all 276-278). Left: the rank loop keeps n - 3 in EBX and the rank in a slot (game: rank in EBX, n re-read from [esp+0x1c]); tried a hoisted `last = n - 1` (223), nested if / unsigned rank / while (208). DrawTagSprite 0x18F060 still takes pos in EAX (game EDX): its draft (score 1879) reads g_graphicsManager+0x580 in place where the game copies it and the view matrix to locals first (rep movsd, 0x18F09B/0x18F0EC), so EAX is busy with the view; fixing that head is the lever left. esc295 284 -> 282: IsAhead 0x194200 called as the member r->progress.IsAheadOf(&other->progress) (this=EDX set last, as the game's ECX-first set-up; esc293 rule), driver stand-in unpinned + FSink; logic complete; the game keeps camPos in a stack slot (subps with a memory operand), n spilled to [esp+0x1c] with the rank counter in EBX, and a 0x10 larger frame; ours holds camPos in XMM3 and n in EBX; tried: _mm_sub_ps vs Vec4Sub, diff hoisted to function scope, n declared before camPos; esc174: ResultLengthOf as a COMDAT (`inline __declspec(noinline)`) 323 -> 284)
// Draws the "place" tag above every other racer's car for local racer `view` (EAX), nearest last:
// sorts the cars by distance from the camera, ranks each one (the session's own ranking when it
// has one, else the racer's rank) and draws the tag with the text for that place.
void __stdcall DrawResultTags(CRaceResults *results, int view)
{
    bool begun = false;
    if (results->modeValue && (void *)g_session != (void *)&g_tracker) {
        CResultRacer *self = (CResultRacer *)&g_raceState.racerPool[view];
        int selfSlot = self->progress.slot;
        if (!*((char *)self + 0x18FA) && !*(int *)((char *)self + 0x10D8)) {
            CVec4 camPos;
            camPos = *(CVec4 *)((char *)g_currentView->m_target + 0x30);
            int n = g_raceState.numRacers;
            float dist[kMaxRacers];
            int order[kMaxRacers];
            for (int i = 0; i < n; i++) {
                order[i] = -1;          // split out into the game's `rep stosd` under the loop's own n > 0 guard
                CResultCar *car = (CResultCar *)g_slotCars[i].car;
                float d;
                if (car) {
                    CVec4 p = car->m_matrix->row[3];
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
                    if (i != j && (dist[i] > dist[j] || (dist[i] == dist[j] && i < j)))
                        rank--;
                }
                order[rank] = i;
            }
            for (int s = 0; s < n; s++) {
                int idx = order[s];
                if (idx < 0 || idx == selfSlot)
                    continue;
                CResultRacer *other = (CResultRacer *)g_raceState.racers[idx];
                if (*((char *)other + 0x18FA))
                    continue;
                int place;
                CB3GameMode *mode = g_session ? *(CB3GameMode **)((char *)g_session + 0x1B8) : 0;
                if (mode && mode->Slot44()) {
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
                CResultCar *car = (CResultCar *)g_slotCars[order[s]].car;
                CVec4 pos;
                pos = car->m_matrix->row[3];
                pos.y = car->m_CC0->m_40->m_E84 + pos.y;
                if (!begun) {
                    begun = true;
                    HudBeginBatch();
                    Set2DMode(0);
                    Set2DStateB(0);
                    Set2DState8F(true);
                }
                DrawTagSprite(&pos, results, (unsigned short *)g_textBank->strings[1993 + place], s, (int)other,
                              (int)self, 0.0f, 0, 0, 0.5f);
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
// esc160: the entry pushes need an aligned entry: HudBeginBatch 0x1C72F0 is NEED (ALIGN_NEED in its stand-in)
// and the driver calls this from a provider, as the game's realigning 0x1AE340 does.
void __stdcall DrawHudCarTags(void *arg)
{
    bool begun = false;
    if ((void *)g_session != (void *)&g_tracker) {
        int n = g_hudCarCount;
        for (int i = 0; i < n; i++) {
            CHudCar *car = g_hudCars[i];
            int id = BreakerId(&g_breakerState, (int)car);
            if (!begun) {
                begun = true;
                HudBeginBatch();
                Set2DMode(0);
                Set2DStateB(0);
                Set2DState8FOff();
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

// ---- p170_veh: 0x18EF10 ----
// What DrawTag reads of the car (CCarEntity's layout, vehicle/carentity.h, plus fields it lacks).
struct CTagHeightSrc { char pad00[0xE84]; float m_E84; };       // the object at (car+0xCC0)->+0x40
struct CTagHeightHolder { char pad00[0x40]; CTagHeightSrc *m_40; };
struct CTagRacerId { char pad00[0x1970]; CgsID m_1970; };       // the racer's car id
struct CHudCarView
{
    char              pad000[0x204];
    CMatrix          *m_matrix;         // +0x204 world matrix (row 3 = position)
    char              pad208[0x215 - 0x208];
    char              m_control;        // +0x215 1 = local human player
    char              pad216[0xCC0 - 0x216];
    CTagHeightHolder *m_CC0;            // +0xCC0
    char              padCC4[0x13F4 - 0xCC4];
    CTagRacerId      *m_racer;          // +0x13F4
    char              pad13F8[0x242A - 0x13F8];
    unsigned char     m_traffic;        // +0x242A traffic model index
};
extern CgsID g_trafficCarIds[];         // 0x00647B70 (physics_001.cpp)
extern int   g_hudCarText[];            // 0x003A00C8 text ids of the player cars' tag names (per car)
extern int   g_hudTrafficText[];        // 0x003A0970 text ids of the traffic models' tag names
extern float g_hudTagHeight;            // 0x00494E70
extern unsigned short g_hudTagName[64]; // 0x00494E78 (the last character is forced to 0)

// 0x18F060 (edx = position, nine stack arguments, ret 0x24): draws the tag.
void __stdcall DrawTagSprite(CVec4 *pos, void *tags, unsigned short *text, int a, int b, int c,
                             float scale, int money, int one, float flagScale);

// FUNCTION: 0x0018ef10 ?DrawTag@CHudCar@@QAEXHPAXHM_N@Z (NONMATCHING entry schedule: game loads height, then car+0x204, stores g_hudTagHeight, then movaps row 3; plus pos passed in EAX not EDX to DrawTagSprite; tried: pos before/after the height store, matrix/height/ref locals, no h local, += vs y + pos.y, pos.v copy; suspect: DrawTagSprite 0x18F060's own entry convention takes EAX, game EDX: fix that callee first; esc125: the height store before the pos copy gives the game's first loads but sinks the movaps store below the pushes (28), with the matrix pointer or the height in a local 54/28, and unescaping g_hudTagHeight 36; esc156: the game's second site 0x17E46C added to the driver (tags 0x735550, scale from memory, not 0.5): unchanged; `CVec4 pos = row3` initialised after the height store 57; best score 20 or lower)
void CHudCar::DrawTag(int idx, void *tags, int money, float scale, bool flag)
{
    CONV_STACK(money);
    CHudCarView *car = (CHudCarView *)this;
    CTagHeightHolder *h = car->m_CC0;
    CVec4 pos;
    pos = car->m_matrix->row[3];
    g_hudTagHeight = h->m_40->m_E84;
    pos.y += h->m_40->m_E84;
    unsigned short *text = (unsigned short *)((char *)tags + idx * 0x80 + 0x24);
    FormatMoney(text, money);
    int nameId;
    if (car->m_control == 1) {
        int i = FindCarIndex(car->m_racer->m_1970);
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
    float flagScale = flag ? 0.5f : 0.0f;
    DrawTagSprite(&pos, tags, text, -1, 0, 0, scale, money, 1, flagScale);
}

// ---- 0x18F060: one name tag / money tag ----
#include "frontend/feicons.h"
#include "hud/hudwidget.h"
#include "render/graphicsmgr.h"
#include "cg1/fenode.h"
#include "score/combo.h"
void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);     // 0x1C7C90 (game order, esc100)

extern float g_tagRangeA;               // 0x0060E540 (fe 5A3759 set: far limit of the tags)
extern float g_tagRangeB;               // 0x0060E560 (far limit otherwise)
// Tag colours (.data of this TU: 0x416830, 0x416840, 0x416850, 0x416860, 0x416870).
static __forceinline CVec4 TagV4(float x, float y, float z, float w)
{
    CVec4 r;
    r.v = _mm_set_ps(w, z, y, x);
    return r;
}
static const CVec4 kTagOrange = TagV4(0.49f, 0.25f, 0.0f, 1.0f);       // 0x416830
static const CVec4 kTagRed = TagV4(0.5f, 0.0f, 0.0f, 1.0f);            // 0x416840
static const CVec4 kTagGrey = TagV4(0.5f, 0.5f, 0.5f, 1.0f);           // 0x416850
static const CVec4 kTagBlue = TagV4(0.125f, 0.25f, 0.5f, 1.0f);        // 0x416860
static const CVec4 kTagDim = TagV4(0.5f, 0.5f, 0.5f, 1.0f);            // 0x416870

template <class T> static inline T &TagAt(void *p, int off) { return *(T *)((char *)p + off); }

// A racer as DrawTagSprite reads it (byte offsets into the racer record).
#define TAG_STATE(r)    TagAt<int>(r, 0x134C)
#define TAG_FINISHED(r) TagAt<bool>(r, 0x1170)
#define TAG_PROGRESS(r) ((CRaceProgress *)((char *)(r) + 0x10D0))
#define TAG_COMBO(r)    ((CScoreCombo *)((char *)(r) + 0x11F4))
#define TAG_BUMP(r)     TagAt<float>(r, 0x16C4)
#define TAG_FLAG(r)     TagAt<int>(r, 0x1920)

// FUNCTION: 0x0018f060 (NONMATCHING)
// Behaviour-faithful draft from the disassembly and Ghidra, only diffed once (whole body differs): the game
// builds each sprite through stack round trips, calls CVec4::operator= out of line before every draw
// callback, and keeps the view/projection copies in 0x40-byte locals. Unverified against the asm: the
// exact field names of g_currentView (raw vf[]/vi[] reads), the case 2/4 EitherMet/CurrentEvent operand
// roles (c = local racer, b = tagged racer, read from lea eax,[esi+0x10D0] / lea ecx,[ebx+0x10D0]).
// Draws one tag at world position *pos: a name tag (one == 0: a triangle marker when far, otherwise
// the text, a speed bar, a name line), or the money tag (one != 0: text, money line, backdrop).
// `tags` is the per-car tag state block (state per car at [a], mode at +0x18, style at +0x20),
// `b` the racer the tag is for, `c` the local racer.
void __stdcall DrawTagSprite(CVec4 *pos, void *tags, unsigned short *text, int a, int b, int c,
                             float scale, int money, int one, float flagScale)
{
    const unsigned int *vi = (const unsigned int *)g_currentView;
    const float *vf = (const float *)g_currentView;
    CMatrix viewM = *(const CMatrix *)g_currentView;
    const float *gm = (const float *)((char *)&g_graphicsManager + 0x580);
    float w = (float)(int)vi[0x1E];
    float h = (float)(int)vi[0x1F];
    float aspect = (vf[0x15] / w) * vf[0x12] * h;
    float nearZ = vf[0x21];
    float farZ = vf[0x22];

    CVec4 clip;
    clip.x = pos->x * gm[0] + gm[12] + pos->y * gm[4] + pos->z * gm[8];
    clip.y = pos->x * gm[1] + gm[13] + pos->y * gm[5] + pos->z * gm[9];
    clip.z = pos->x * gm[2] + gm[14] + pos->y * gm[6] + pos->z * gm[10];
    clip.w = pos->x * gm[3] + gm[15] + pos->y * gm[7] + pos->z * gm[11];

    bool box = false;           // draw the triangle marker instead of the text
    bool name = false;          // draw the racer's name line
    bool chevron = false;       // draw the bump bar
    if (b != 0) {
        if (!TagAt<char>((void *)b, 0x19A8))
            return;
        if (TAG_STATE((void *)b) == 0)
            return;
    }
    CVec4 vp = TransformPoint(viewM, clip);
    float z = vp.z;
    if (z <= nearZ)
        return;
    if (farZ <= z)
        return;

    int *state = (int *)tags;
    if (one == 0) {
        if (state[a] == 0) {
            box = true;
            if (z < 35.0f && state[6] == 1) {
                box = false;
                state[a] = 1;
            }
        } else {
            box = false;
            if (35.0f < z && state[6] == 1) {
                box = true;
                state[a] = 0;
            }
        }
    }
    float inv = 1.0f / z;
    float cw = ((z - 1.0f) * 0.013513514f + 1.0f) * vf[0x14] * inv * w * 0.75f;      // marker width
    float sx = vp.x * inv * w;
    if (320.0f < cw)
        cw = 320.0f;
    float bar = cw * aspect * 0.33333334f;
    float sy = vp.y * inv * h - bar;
    float tagH = vf[0x15] * inv * h * g_hudTagHeight * 0.5f;
    if (sx < cw * -0.5f)
        return;
    if (sy < bar * -0.5f)
        return;
    if (cw * 0.5f + w < sx)
        return;
    float halfBar = bar * 0.5f;
    if (halfBar + h < sy)
        return;
    Set2DTexelBias(clip.z, clip.w);

    CVec4 col1, col2;
    float alpha = 1.0f;
    if (one == 0) {
        switch (state[8]) {
        case 1:
            col1 = kTagBlue;
            box = true;
            if (TAG_FLAG((void *)b) == 0)
                name = true;
            break;
        case 2: {
            if (TAG_STATE((void *)b) == 3)
                box = true;
            name = TAG_FLAG((void *)b) == 0;
            col1 = kTagRed;
            if (!TAG_PROGRESS((void *)c)->EitherMet(TAG_PROGRESS((void *)b))) {
                col1 = kTagOrange;
                if (b != TAG_COMBO((void *)c)->CurrentEvent()) {
                    col1 = g_hudManager.textColour;
                    col1.x *= kTagDim.x;
                    col1.y *= kTagDim.y;
                    col1.z *= kTagDim.z;
                }
            }
            break;
        }
        case 3:
            chevron = !box;
            box = true;
            col1 = kTagRed;
            if (0.1f < TAG_BUMP((void *)b))
                col1 = kTagBlue;
            break;
        case 4: {
            if (TAG_STATE((void *)b) == 3)
                box = true;
            bool mine = b == TAG_COMBO((void *)c)->CurrentEvent();
            if (!TAG_PROGRESS((void *)c)->EitherMet(TAG_PROGRESS((void *)b))) {
                if (mine) {
                    col1 = kTagOrange;
                } else {
                    col1 = g_hudManager.textColour;
                    col1.x *= kTagDim.x;
                    col1.y *= kTagDim.y;
                    col1.z *= kTagDim.z;
                }
            } else
                col1 = kTagRed;
            name = true;
            break;
        }
        case 5:
            if (TAG_STATE((void *)b) == 3)
                box = true;
            name = true;
            col1 = kTagGrey;
            if (TAG_FINISHED((void *)b)) {
                box = true;
                col1 = kTagRed;
            }
            break;
        }
        if (!g_fe_5A3759) {
            if (g_tagRangeB < z)
                return;
            if (175.0f < z)
                alpha = 1.0f - (z - 175.0f) * 0.04f;
        } else {
            if (g_tagRangeA < z)
                return;
            if (100.0f < z)
                alpha = 1.0f - (z - 100.0f) * 0.04f;
        }
        if (z < 2.7f) {
            if (z < 2.0f)
                return;
            alpha = (z - 2.0f) * alpha * 1.4285713f;
        }
        col1.w = alpha > 1.0f ? 1.0f : alpha;
    } else {
        col1 = g_hudManager.white;
        if (money < 0x9C5 || (col1 = g_hudManager.colourLo, 10000 < money)) {
            col1.x *= kTagDim.x;
            col1.y *= kTagDim.y;
            col1.z *= kTagDim.z;
        } else
            col1 = kTagOrange;
        col2 = kTagGrey;
        if (1.75f <= scale)
            alpha = 0.0f;
        else {
            if (scale < 0.5f)
                alpha = scale * 2.0f;
            if (1.25f < scale)
                alpha = (1.75f - scale) * 2.0f;
            if (alpha < 0.1f)
                alpha = 0.0f;
        }
        name = false;
        chevron = false;
        col1.w = alpha;
        col2.w = alpha;
    }

    CVec2 zero(0.0f, 0.0f);
    if (box) {
        CVec2 tri[3];
        float y0 = sy - halfBar;
        tri[0] = CVec2(sx - cw * 0.3f, y0);
        tri[1] = CVec2(sx + cw * 0.3f, y0);
        tri[2] = CVec2(sx, sy + halfBar);
        Draw2DStrip(&col1, &zero, tri, 3);
    } else {
        if (cw < 20.0f)
            cw = 20.0f;
        if (bar < 7.0f)
            bar = 7.0f;
        float k = one ? 0.9f : 0.03f;
        CVec2 scl(k, k);
        CVec2 anchor(sx, sy - bar);
        CVec2 pivot(flagScale, 0.0f);
        CFeSpriteDef spr;
        spr.SetupStyledText(0.0f, 0.0f, bar * 2.0f, 2, text, &scl, &anchor, &pivot, &col1, g_font);
        SFeIconRect out;
        out.pos = spr.pos;
        out.size = spr.size;
        out.colour = spr.colour;
        ((void (*)(SFeIconRect *, void *))spr.draw)(&out, &spr.invSize);
    }

    if (one != 0) {
        // The money line, its backdrop.
        CVec2 scl(0.9f, 0.9f);
        CVec2 anchor(sx, sy - bar);
        CVec2 pivot(0.0f, 1.0f);
        float lineH = bar * 2.0f;
        CFeSpriteDef spr;
        spr.SetupStyledText(0.0f, 0.0f, lineH, 2, g_hudTagName, &scl, &anchor, &pivot, &col2, g_font);
        SFeIconRect out;
        out.pos = spr.pos;
        out.size = spr.size;
        out.colour = spr.colour;
        ((void (*)(SFeIconRect *, void *))spr.draw)(&out, &spr.invSize);

        CVec2 rectAnchor((sx - 10.0f) - 0.45f, (sy - bar - lineH * 0.9f) - 0.45f);
        CVec2 rectSize(4.0f, lineH + tagH + bar);
        CVec2 rectPivot(0.0f, 0.0f);
        CFeSpriteDef rect;
        rect.SetupRect(&rectAnchor, &rectPivot, &rectSize, &col2);
        SFeIconRect out2;
        out2.pos = rect.pos;
        out2.size = rect.size;
        out2.colour = rect.colour;
        ((void (*)(SFeIconRect *, void *))rect.draw)(&out2, &rect.invSize);
    }

    if (chevron) {
        static float s_scale = 16.5f;                   // 0x754BB0
        static CVec4 s_black = TagV4(0.0f, 0.0f, 0.0f, 1.0f);   // 0x754BA0
        float u = cw * 0.015625f;
        if (u < 0.5f)
            u = 0.5f;
        float base = u * 16.0f + sy;
        if (0.1f < TAG_BUMP((void *)b)) {
            col2 = g_hudManager.textColour;
            col2.x *= kTagDim.x;
            col2.y *= kTagDim.y;
            col2.z *= kTagDim.z;
            col2.w *= kTagDim.w;
        } else
            col2 = kTagRed;
        float x0 = sx - s_scale * u;
        CVec2 rr[2];
        rr[0] = CVec2(x0, base - u);
        rr[1] = CVec2(u * 34.0f + x0, u * 5.0f + base);
        Draw2DFlatRects(rr, &s_black, &zero, 1);
        rr[0] = CVec2(x0 + u, base);
        rr[1] = CVec2(TAG_BUMP((void *)b) * 32.0f * u + rr[0].x, u * 4.0f + base);
        Draw2DFlatRects(rr, &col2, &zero, 1);
    }

    if (name) {
        if (bar < 7.0f)
            bar = 7.0f;
        float lineH = bar * 2.0f;
        if (box)
            lineH = bar;
        CVec2 scl(0.03f, 0.03f);
        CVec2 anchor(sx, sy - (lineH * 0.5f - 1.0f));
        CVec2 pivot(0.5f, 1.0f);
        CFeSpriteDef spr;
        spr.SetupStyledTextB(0.0f, 0.0f, bar * 2.0f, 2, (unsigned short *)((char *)b + 0x1984), &scl, &anchor,
                             &pivot, &col1, g_font);
        SFeIconRect out;
        out.pos = spr.pos;
        out.size = spr.size;
        out.colour = spr.colour;
        ((void (*)(SFeIconRect *, void *))spr.draw)(&out, &spr.invSize);
    }
}
