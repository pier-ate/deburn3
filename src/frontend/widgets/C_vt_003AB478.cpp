// Front-end widget C_vt_003AB478 (config/tu_split.csv tu 284, 0xB8850-0xB9620, .CRT$XCU segment
// 269: headers H1 H2 H3 H5 H4 H6). Only slot 0 is decompiled so far.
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
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/oldnames.h"
#include "frontend/C_vt_003AB478.h"
#include "frontend/femisc.h"
#include "render/trails.h"
#include "core/maths.h"
#include "core/vec2.h"
#include "core/vec4.h"
#include "frontend/feicons.h"
#include "audio/sfxplayer.h"
#include "frontend/fecommon.h"
#include "frontend/fetally.h"           // CHudSprite
#include "frontend/C_vt_003AB5D8.h"     // CFeSprite::SetText
#include "frontend/fesprite.h"          // g_feFade.m_text
#include "core/textbank.h"
#include <stddef.h>
#include <float.h>
#include "core/conv.h"                  // MATCH_VOLATILE
#include "core/rdataconst.h"            // g_k3A1248 (pi/180: the game reads the .rdata object, esc208)
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 283 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krTitleTextSize    = 40.0f;
const float krLineTextSize     = 24.0f;
const float krLineSpacing      = 26.0f;
const float krUnlockedTextSize = 26.0f;
const float krLateStart        = 4.0f;
const float krFullLength       = 1.0f;
extern const float krStayTimes[5] = { 2.5f, 2.0f, 2.0f, -1.0f, -1.0f }; // the numbers Setup writes at +0x5C; -1 = stays
// Layout tables (.rdata 0x3956E0 / 0x395708): per-element fade duration and heap layer offset.
static const float kLayoutFadeTime[5] = { 0.3f, 0.3f, 0.3f, 0.25f, 0.6f };
extern const float krCarStayTimes[5] = { 2.5f, 2.0f, 2.0f, -1.0f, -1.0f }; // the same for mode 7
static const unsigned char kLayoutLayer[5] = { 0, 0, 0, 1, 1 };
extern const int g_fe395710[3][2] = { { 2871, 2872 }, { 2873, 2874 }, { 2875, 2876 } }; // 0x00395710 (b6x: a row per layout mode m_78, as g_fe395728)
extern const int g_fe395728[3] = { 3126, 3127, 3984 };   // 0x00395728
extern const int knNoText = 0xF90; // text id of an empty line

const CVec2 kTitlePosition(320.0f, 180.0f);                             // 0x004065A0
const CVec2 kFirstLinePosition(320.0f, 220.0f);                         // 0x004065A8
const CVec2 kLineStep(0.0f, 26.0f);                                     // 0x004065B0
const CVec2 kUnlockedPosition(krMenuPageRightEdge - 16.0f, 330.0f);     // 0x004065B8 594
const CVec2 kCarNamePosition(krMenuPageRightEdge - 16.0f, 380.0f);      // 0x004065C0 594
const float krMessageBlinkScale = krTwoPi * 0.6f;                       // 0x0056FCA0 3.76991
const float krLateSpan = krFullLength * 7.0f;                           // 0x0056FC58 7
const float krTotalWindow = krLateSpan + 2.0f;                          // 0x0056FCA4 9
const float krCarStartTimes[5] = { 0.5f, 1.0f, 1.0f, krLateSpan + 1.8f, krLateSpan + 1.0f }; // 0x0041919C, mode 7; the last two 8.8 8
const float krStartTimes[5] = { 1.0f, 1.5f, 1.5f, krLateSpan + 1.8f, krLateSpan + 1.0f }; // 0x00419188; the last two 8.8 8

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants283(float r) { return r * krLineSpacing + r * krLateStart + r * krPopupWidth; }

extern const int g_fe395710[][2];       // 0x395710 (stride 8; text ids of the layout modes)
extern const int g_fe395728[];          // 0x395728
extern const int g_carTextIds[];        // 0x39FFB8 text id per car index


// FUNCTION: 0x000b8850
// (esc325 9 -> MATCH: the five bytes at +0x20 are cleared by a byte loop. The loop's own zero (`xor ecx,ecx`,
// stored as `mov [+0x20],ecx / mov [+0x24],cl`) is not shared with the bool `m_0B = false`, which stays
// `mov byte,0`; with two separate constant-0 stores (int + char) the byte zeros were CSE'd and +0x0B took CL.
// memset(.., 0, 5) gives the same split but addresses through `lea edx,[eax+0x20]` (21). esc252: the +0x48 block
// written through a `float *c` and m_mode re-read from memory as in the game.)
// Resets the widget for `mode` and loads that mode's colour/size tuning, then lays it out.
bool C_vt_003AB478::Setup(int mode, int arg)
{
    m_mode = mode;
    m_active = true;
    m_0B = false;
    m_time = 0.0f;
    Raw<int>(0x78) = arg;
    for (int i = 0; i < 5; i++)
        m_20[i] = 0;
    const float *d = krStartTimes;
    float *c = &Raw<float>(0x48);   // five values at +0x48, their rates at +0x5C
    if (m_mode == 7) {
        const float *e = krCarStartTimes;       // mode 7
        c[0] = e[0];
        c[5] = 2.5f;
        c[1] = e[1];
        c[6] = 2.0f;
        c[2] = e[2];
        c[7] = 2.0f;
        c[3] = e[3];
        c[8] = -1.0f;
        float last = e[4];
        c[9] = -1.0f;
        float t = krTotalWindow;
        c[4] = last;
        Raw<float>(0x74) = t;
        Func_B8BC0();
        return true;
    }
    c[0] = d[0];
    c[5] = 2.5f;
    c[1] = d[1];
    c[6] = 2.0f;
    c[2] = d[2];
    c[7] = 2.0f;
    c[3] = d[3];
    c[8] = -1.0f;
    c[4] = d[4];
    c[9] = -1.0f;
    Raw<float>(0x74) = krFullLength;
    if (m_mode == 3 || m_mode == 11 || m_mode == 10 || m_mode == 9) {
        c[0] += 4.0f;
        c[1] += 4.0f;
        c[2] += 4.0f;
    }
    Func_B8BC0();
    return true;
}

// FUNCTION: 0x000b89e0
// Slot 0: advance the timer and re-lay out in mode 7, or while 0x4D4244 is 0x17.
// The I11 slot 0 argument is a float frame time (CFeWidget declares it int; merge item).
void C_vt_003AB478::Slot0(int arg)
{
    if (m_mode == 7 || g_fe_4D4244 == 0x17) {
        m_time += *(float *)&arg;
        Layout();
    }
}

// FUNCTION: 0x000b8a10
// Slot 1: frees the widget's five heap blocks (four on its first layer, one on the next).
void C_vt_003AB478::Release()
{
    m_active = false;
    for (int i = 0; i < 3; i++) {
        if (m_sprites[i]) {
            g_feFade.m_texDict.FreeInline(m_sprites[i], m_layer);
            m_sprites[i] = 0;
        }
    }
    if (m_sprites[3]) {
        g_feFade.m_texDict.FreeInline(m_sprites[3], m_layer + 1);
        m_sprites[3] = 0;
    }
    if (m_sprites[4]) {
        g_feFade.m_texDict.FreeInline(m_sprites[4], m_layer + 1);
        m_sprites[4] = 0;
    }
}

// The text part of a HUD sprite (CHudSprite +0x20, src/game/game_010.cpp's CPromptTextView: same layout).
// MERGE ITEM (game_010 owner): move CPromptTextView, g_hudPromptTable and g_uiFadeTable into a header.
struct CPromptTextView
{
    struct CFont  *font;                // +0x00
    const wchar_t *text;                // +0x04
    float          scale;               // +0x08 1 / the text's width factor
    float          m_0c;                // +0x0C
    unsigned char  m_10;                // +0x10
    char           type;                // +0x11 selects the draw callback (0-3)
    unsigned char  m_12;                // +0x12
    unsigned char  m_13;                // +0x13
    float          tableValue;          // +0x14 g_hudPromptTable[index]
};
struct CUiFadeEntry { float a, b; };
extern float g_hudPromptTable[];        // 0x0054FE20 (placeholder)
extern CUiFadeEntry g_uiFadeTable[];    // 0x0049FAC8 (placeholder; g_uiClock+0x30)
int MeasurePromptText(const CVec2 *scale, CPromptTextView *view);      // 0x5DFD0 (scale=EAX, view on the stack)
void PromptDrawA(CHudSprite *spr, void *ctx);                           // 0x5AC20

// CHudSprite::SetPromptText (0x5AA60, src/game/game_010.cpp) as the game inlines it here (same copy as
// C_vt_003AB500.cpp's FeInlinePromptText).
static __forceinline void FeInlinePromptText(CFeSpriteDef *spr, CPromptTextView *view, CFont *font, const wchar_t *text, const CVec2 *pos,
                                             const CVec2 &pivot, const CVec4 *colour, int a, int b, int c,
                                             float height, float sizeY, int d, float maxWidth)
{
    view->font = font;
    view->text = text;
    view->scale = 1.0f;
    view->m_0c = 0.0f;
    view->m_10 = (unsigned char)a;
    view->type = (char)c;
    view->m_12 = 0;
    view->m_13 = (unsigned char)d;
    view->tableValue = g_hudPromptTable[b];
    CVec2 size;
    CVec2 unit(1.0f, 1.0f);
    int n = MeasurePromptText(&unit, view);
    float f;
    if (n > 0) {
        f = g_uiFadeTable[n].a - (0.5f - g_uiFadeTable[n].b) * 0.4f;
        if (f <= 0.0f)
            f = 1.0f;
    } else
        f = 1.0f;
    size.x = f * height;
    size.y = sizeY;
    if (maxWidth < size.x) {
        float ratio = maxWidth / size.x;
        view->tableValue *= ratio;
        f = ratio * f;
        size.x = maxWidth;
    }
    view->scale = 1.0f / f;
    PFN_FeSpriteDraw fn = 0;
    switch (c) {
    case 0:
    case 1: fn = (PFN_FeSpriteDraw)PromptDrawA; break;
    }
    CVec2 offset = pivot * size;
    spr->pos = *pos - offset;
    spr->size = size;
    spr->colour = *colour;
    spr->draw = fn;
}

// The calls' CVec2 arguments (pivot, a computed position) are expression temporaries in the game, packed into shared
// frame slots: by-reference parameters, then the address (w50b, as BA1C0's SetImageRef).
static __forceinline void PromptTextRef(CHudSprite *spr, const wchar_t *text, const CVec2 &pos, const CVec2 &pivot,
                                        int c, float height)
{
    spr->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_feFade.m_white, 1, 1, c, height, text, 0, FLT_MAX);
}
static __forceinline void TitleTextRef(CFeSprite *spr, const CVec2 &pos, const CVec2 &pivot, const unsigned short *text)
{
    spr->SetText(&pos, &pivot, &g_feFade.m_text, &g_feFade.m_text2, 26.0f, 1.5f, text, 0x21, FLT_MAX);
}

// FUNCTION: 0x000b8bc0 ?Func_B8BC0@C_vt_003AB478@@QAEXXZ (MATCHING m4x 49 -> MATCH: the second prompt's text read as an equal-arm ternary, the sprite through a local. Older: h14w 53 -> 49: the third prompt's position is written `[1] + [2]`, the anchor first; older: w50b 395 -> 382: the SetPromptText / SetText calls' pivot and computed position are by-reference temporaries (PromptTextRef / TitleTextRef, one fresh CVec2(0.5, 0.5) per call as the game: its pivot temps share the slot of the final loop's `c` at 0x30) and the title's `p` is a copy-init of g_fe4065A0[3] (only x goes through memory); still frame 0x44 vs 0x34: our ints v0/v1/v2/root start 8 bytes higher (a CVec2-sized slot at the very bottom is allocated and never referenced) and size / offset sit 8 higher than the game's 0x20 / 0x28; tried w50b with no change: `*pos - pivot * size` without the `offset` local, FeInlinePromptText taking the pivot as a float (by-value CVec2 is C2719); older: frame 0x44 vs game 0x34: address-taken CVec2 locals do not share the game's slots, and the schedule of the inline SetPromptText block differs (~300 diff lines, mostly offset-shifted copies); control flow, switch table, callee conventions (font=EAX/this=EDI, text=ECX), layer=EBX, edi=&m_0C and the rolled alpha loop agree; tried: for vs do-while loop (do-while rolls it), function-scope pivot and pos (frame 0x54), by-reference temporary pivot for the inline block, block-scoped pivot per call)
// h8w 346 -> 53: the driver links the real SetPromptText / MeasurePromptText / SetText bodies and escapes g_textBank and
// g_graphicsManager.m_font (207: the old stand-ins kept their pointer arguments, so the caller's vectors escaped); the common stores of
// case 7 and case 11 are written once after the if (VC duplicates the tail into both arms). Left: the second prompt's
// block only. The game keeps v1 in EDI from the compare to the text load, the new sprite in EDX and copies it to EDI
// last; ours reloads the sprite from m_sprites[2]. A sprite local or m_sprites[2] for the store takes EDI away from v1
// (143); about 60 forms of the block tried (slot pointers, by-reference helpers, text / font locals, statement orders).
// Builds the widget's prompt sprites for the current mode: a backdrop text (string 0x389) in m_0C,
// the mode's prompt text in m_10 (and a second one in m_14), and an optional title pair in m_1C/m_18.
// Then marks both heap layers and clears the alpha of all five sprites.
void C_vt_003AB478::Func_B8BC0()
{
    int v2 = 0xF90;
    int v0 = 0xF90;
    int v1 = 0xF90;
    int root = g_feFade.m_texDict.m_textureId;
    switch (m_mode) {
    case 1:
        v0 = 0xB32;
        break;
    case 2:
        v0 = 0xB33;
        v1 = 0xB34;
        break;
    case 3:
        v0 = g_fe395710[Raw<int>(0x78)][0];
        v1 = g_fe395710[Raw<int>(0x78)][1];
        break;
    case 4:
        v0 = 0xB2F;
        v1 = 0xB30;
        break;
    case 5:
        v0 = 0xB31;
        break;
    case 8:
        v0 = g_fe395728[Raw<int>(0x78)];
        break;
    case 7:
        if (Raw<int>(0x78) > -1)
            v2 = g_carTextIds[Raw<int>(0x78)];
        else
            v2 = 0x4EA;
        v0 = 0xB35;
        v1 = 0xB36;
        break;
    case 11:
        if (Raw<int>(0x78) == 3)
            v0 = 0xC9F;
        else
            v0 = Raw<int>(0x78) * 2 + 0xC30;
        v1 = v0 + 1;
        break;
    case 9:
    case 10:
        v0 = 0xCA1;
        v1 = 0xCA2;
        break;
    }
    m_sprites[0] = g_feFade.m_texDict.Alloc(root, m_layer);
    m_sprites[1] = g_feFade.m_texDict.Alloc(root, m_layer);
    {
        CFeSpriteDef *spr = m_sprites[0];
        FeInlinePromptText(spr, (CPromptTextView *)((char *)spr + 0x20), g_graphicsManager.m_font,
                           (const wchar_t *)g_textBank->strings[0x389], &kTitlePosition, CVec2(0.5f, 0.5f),
                           &g_feFade.m_white, 1, 1, 1, krTitleTextSize, krTitleTextSize, 0, FLT_MAX);
    }
    PromptTextRef((CHudSprite *)m_sprites[1], (const wchar_t *)g_textBank->strings[v0], kFirstLinePosition, CVec2(0.5f, 0.5f),
                  0, krLineTextSize);
    Raw<CVec2>(0x28) = m_sprites[1]->pos;
    Raw<CVec2>(0x38) = m_sprites[1]->size;
    if (v1 != 0xF90) {
        CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(root, m_layer);
        m_sprites[2] = spr;
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos;
        pos = kFirstLinePosition + kLineStep;      // h14w: the anchor first (53 -> 49)
        // Both arms read the same text: a plain read loads it too early and moves v1 out of its register (m4x 49 -> MATCH).
        PromptTextRef((CHudSprite *)spr,
                      (const wchar_t *)(root ? g_textBank->strings[v1] : g_textBank->strings[v1]), pos, pivot, 0, krLineTextSize);
        Raw<CVec2>(0x30) = m_sprites[2]->pos;
        Raw<CVec2>(0x40) = m_sprites[2]->size;
    }
    if (v2 != 0xF90) {
        m_sprites[4] = g_feFade.m_texDict.Alloc(root, m_layer + 1);
        m_sprites[3] = g_feFade.m_texDict.Alloc(root, m_layer + 1);
        TitleTextRef((CFeSprite *)m_sprites[4], kCarNamePosition, CVec2(1.0f, 1.0f), g_textBank->strings[v2]);
        PromptTextRef((CHudSprite *)m_sprites[3], (const wchar_t *)g_textBank->strings[0xB26], kUnlockedPosition,
                      CVec2(0.5f, 0.5f), 1, krUnlockedTextSize);
        CVec2 p = kUnlockedPosition;
        CFeSpriteDef *s = m_sprites[3];
        p.x -= (s->size.x + s->pos.x) - s->pos.x;
        s->pos = p;
    }
    g_feFade.m_texDict.m_layers[m_layer].mode = 1;
    g_feFade.m_texDict.m_layers[m_layer + 1].mode = 1;
    CFeSpriteDef **sp = m_sprites;
    int n = 5;
    do {
        CFeSpriteDef *s = *sp;
        if (s) {
            CVec4 c = s->colour;
            c.w = 0.0f;
            s->colour = c;
        }
        sp++;
        n--;
    } while (n);
}


// Scalar times vector, scalar first (Layout's pulse scale of an element's base size).
static inline CVec2 ScaleVec2(float s, const CVec2 &v)
{
    CVec2 r;
    r.x = s * v.x;
    r.y = s * v.y;
    return r;
}

// The members of the widget Layout touches (offsets from `this`, which has the vptr and CFeWidget header).
struct SLayout478
{
    char           hdr[0x0C];
    CFeSpriteDef  *spr[5];              // +0x0C
    unsigned char  played[5];           // +0x20 (+0x24 is the cue flag of element 4)
    char           pad25[3];
    CVec2          pos[2];              // +0x28 base position of elements 1 and 2
    CVec2          size[2];             // +0x38 base size of elements 1 and 2
    float          start[5];            // +0x48 when the element starts fading in
    float          end[5];              // +0x5C when it starts fading out (-1 = never)
    float          time;                // +0x70
};
typedef char CheckLayout478Time[offsetof(SLayout478, time) == 0x70 ? 1 : -1];

// esc683: the two cues through inline candidates. Layout is an aligned frame; its direct sound calls took
// FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 2). esc568's rule.
static __forceinline void LayoutCueA()
{
    g_sfx.Func_1423F0();
}
static __forceinline void LayoutCueB()
{
    g_sfx.Func_142420();
}

// FUNCTION: 0x000b9180 ?Layout@C_vt_003AB478@@QAEXXZ (MATCH, g1: the constants in the game's order too, see the comment in the body. History: esc599: datacheck: the game multiplies by 360 (0x3B1C1C) BEFORE pi/180; the split form `ph = ph * 360.0f; ph = ph * g_k3A1248;` gives that order but flips the start + fadeTime add operands (30, swapped operands too), so the one-expression form (wrong constant order, 24) stays; esc257: ddc's pulse block, `* g_k3A1248 * 360.0f` (radians first), ns = ScaleVec2(s, size) by value, h = (ns - size) * 0.5f and pos = base - h in one expression, 210 -> 24 (= ddc): frame and XMM numbering now right; left only s * size.x (game copies s: movaps xmm2,xmm0; mulss xmm2,[x]; ours loads x first), v.x * s and mixed orders same 24. Before: control flow, jump table, Play/_ftol2 calls, ebx=1 and the per-iteration sprite re-reads match; differs in XMM numbering (game loads 1.0 into XMM1 at the top and keeps inv in XMM2, ours XMM3/XMM1), frame 0xa8 vs 0x88 (game has more distinct CVec2 temp slots and separate ClampF slots) and the stack offsets that follow; tried: sprite cached in a local (worse, ebx lost), re-read v->spr[i] each use (best), else-arm for c.w (219, worse), split clamp arg (210, tie), named one=1.0f constant (213), inv computed before the colour copy (210, tie); suspect: the ClampF inline stores its 0/1 bounds to stack slots before the division (game 0x1c/0x5c slots) and the CVec4 copy order; best score 210)
// Animates the five elements (this=EDI): fades each in over its duration, runs the per-element effect
// (sound cue, pulse, alpha) and fades it out again once its end time has passed.
void C_vt_003AB478::Layout()
{
    SLayout478 *v = (SLayout478 *)this;
    for (int i = 0; i < 5; i++) {
        if (!v->spr[i])
            continue;
        if (v->start[i] > v->time)
            continue;
        g_feFade.m_texDict.m_layers[kLayoutLayer[i] + m_layer].mode = 0;
        float t = ClampF((v->time - v->start[i]) / kLayoutFadeTime[i], 0.0f, 1.0f);
        float inv = 1.0f - t;
        CVec4 c = v->spr[i]->colour;
        c.w = 1.0f;
        if (i == 3)
            c.w = 1.0f - inv;
        v->spr[i]->colour = c;
        switch (i) {
        case 0:
        case 3:
            v->spr[i]->m_2C = krMessageBlinkScale * inv;
            if (!v->played[i]) {
                SfxPlayInline(g_sfx.m_channelB, 0xB9A33E7654300000ui64, 0.7f, 1.0f, false, 0.0f);
                v->played[i] = 1;
            }
            break;
        case 1:
        case 2: {
            // g1: 360 first, then pi/180, as the game (0xB930F): the inner parentheses keep that order. The volatile read
            // keeps start[] loaded before the fade time (6 without it; 15 plain forms 6-30).
            float s = (Sin(((v->time - (*(const MATCH_VOLATILE float *)&v->start[i] + kLayoutFadeTime[i])) * 360.0f) *
                           g_k3A1248) * 0.05f + 1.0f) *
                          (1.0f - inv) + 0.001f;
            CVec2 ns = ScaleVec2(s, v->size[i - 1]);
            CVec2 h = (ns - v->size[i - 1]) * 0.5f;
            v->spr[i]->pos = v->pos[i - 1] - h;
            v->spr[i]->size = ns;
            if (!v->played[i]) {
                LayoutCueA();
                v->played[i] = 1;
            }
            break;
        }
        case 4:
            if (!v->played[4]) {
                LayoutCueB();
                v->played[4] = 1;
            }
            *((unsigned char *)v->spr[i] + 0x37) = (unsigned char)(inv * 255.0f + 0.5f);
            break;
        }
        if (v->end[i] != -1.0f) {
            float end = v->end[i] + v->start[i];
            if (v->time > end) {
                float t2 = ClampF((v->time - end) * 2.0f, 0.0f, 1.0f);
                float inv2 = 1.0f - t2;
                if (inv2 == 0.0f) {
                    g_feFade.m_texDict.m_layers[kLayoutLayer[i] + m_layer].mode = 1;
                } else {
                    CVec4 c2 = g_feFade.m_white;
                    c2.w = inv2;
                    v->spr[i]->colour = c2;
                }
            }
        }
    }
}

// FUNCTION: 0x000b95b0
// Registers the widget (6 layers) and clears its state; the layout is still raw offsets.
// esc48_constsched: the trailing +0x24/+0x38 clear is a 5-trip loop; with the (unrolled) loop in the function the
// shared `mov dl,1` is loaded at its first use (after the 0x65 store), as in the game; written out it is hoisted.
void C_vt_003AB478::Init()
{
    Register(6);
    Raw<int>(0x20) = 0;
    Raw<int>(0x4C) = 0;
    Raw<int>(0x50) = 0;
    Raw<int>(0x54) = 0;
    Raw<int>(0x58) = 0;
    Raw<bool>(0x65) = false;
    Raw<bool>(0x66) = Raw<bool>(0x67) = true;
    for (int i = 0; i < 5; i++) {           // two 5-entry int arrays at +0x24 and +0x38
        Raw<int>(0x24 + i * 4) = 0;
        Raw<int>(0x38 + i * 4) = 0;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
