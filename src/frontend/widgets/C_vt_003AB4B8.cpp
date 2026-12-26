// Front-end widget C_vt_003AB4B8 (config/tu_split.csv, 0xC2D90-0xC33xx, g_widgetMgr+0x5E20):
// the split-screen player badges. (W4D)
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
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
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "score/scoremessage.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"
#include "render/graphicsmgr.h"

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants292(float r) { return r * krListTop; }      // 0x00396218, optional in core/consts/layout.h

// Link-only (RULES p572): every widget constructor reloads g_feFade.m_nextLayer/g_feFade.m_widgets after its stores and the game never
// takes their addresses; the harness escapes them, in the final link LTCG would hoist the loads (the ~12 CFeWidget Init
// functions). /OPT:REF drops the array.
__declspec(selectany) void *volatile g_linkEscapeFeWidget[] = { &g_feFade.m_nextLayer, &g_feFade.m_widgets };

// FUNCTION: 0x000c2d90
// Registers the widget (2 layers) and clears the two badge slots; the filler strings at +0x50 and
// +0x150 are emptied too.
void C_vt_003AB4B8::Init()
{
    Register(2);
    m_backdrop = 0;
    m_disabled = false;
    for (char i = 0; i < 2; i++) {
        m_label[i] = 0;
        m_frame[i] = 0;
        Raw<unsigned short>(0x50 + i * 0x100) = 0;
    }
}

// FUNCTION: 0x000c2df0 (f7d 14 -> MATCH: `pad` is "the player's pad or -1 when the player is inactive" (`if (m_b3b[i] == 0) pad = -1; else pad = padOfPlayer[i];`, the form 0x82FC0 uses), tested with `pad != -1`, and cp is formed from padOfPlayer[i] before it: the assignment in the else arm is the game's pad spill after `cmp cl,0xff`, and padOfPlayer becomes the loop's base; a `?:` for pad 6, cp from a `raw` local 14, cp inside the if 50. History: esc338: 49 -> 14: `CPad *cp = &pads[pad]` declared before a `bool on = m_b3b[i] && pad != -1` local keeps the pointer materialised before the tests (game add eax,0x4ae724; [eax+4]); on declared before cp: 49; cp = 0 when inactive then if (cp): 25 (extra test eax,eax); left: the IV base (game walks padOfPlayer with m_b3b at [edi+2], ours m_b3b with pad at [edi-2]) and the pad spill (game after cmp cl,0xff, ours right after the load); CreateEntry(i, padOfPlayer[i]) fixes the IV base but reloads pad (32); a `pp` pointer walk over padOfPlayer (m_b3b = pp[2]) also gives the game's IV base at the same 14 (init order and the spill left), with CreateEntry(i, *pp) 37; esc338 also tried: && cp in one condition, else-if, pad assigned inside the condition (43), static inline ActivePlayerPad returning the pointer (43); m31: with the real ActivePadsConnected body (0x17750) as the harness stand-in the prologue, the 0x17750 call (EDX) and the epilogue match; left: the per-player loop allocation: the game walks padOfPlayer in EDI and the label array in EBP, tests pad before m_b3b ([edi+2]) after computing &pads[pad] (imul 0x188) up front; ours walks the label in EDI, pads in EBP and tests m_b3b first; tried: &pads[pad] local before the test, m_b3b local, pointer-walked loop (55); suspect: the game reads the g_onlineActivePlayer/g_onlinePlayers globals (0x4AED45/0x4AE724, constant addresses) not g_game.input; untested because the harness driver lacks their definitions (harness/app/boottask.drv.cpp defines them); best score 14)
// Slot 0: create or free the badge of each local player as their controller goes away or comes
// back; nothing is shown while every active pad is connected.
void C_vt_003AB4B8::Slot0(int arg)
{
    if (!m_disabled && !g_game.input.ActivePadsConnected()) {
        if (!m_backdrop)
            MakeBackdrop();
        for (char i = 0; i < 2; i++) {
            CPad *cp = &g_game.input.pads[g_game.input.padOfPlayer[i]];
            // the player's pad, -1 for an inactive player (the same test as 0x82FC0's `pad`)
            char pad;
            if (g_game.input.m_b3b[i] == 0)
                pad = -1;
            else
                pad = g_game.input.padOfPlayer[i];
            if (pad != -1) {
                bool unplugged = cp->device->port == -1;
                if (!m_label[i]) {
                    if (unplugged)
                        CreateEntry(i, pad);
                } else if (!unplugged) {
                    FreeEntry(i);
                }
            }
        }
        return;
    }
    Reset();
}

// FUNCTION: 0x000c2ed0
// The two entry pairs go through a rolled do/while over &m_label[] (frame = p[-2]); layer+1 is read inside the loop body.
void C_vt_003AB4B8::Reset()
{
    CONV_STACK_THIS();
    m_active = false;
    if (m_backdrop) {
        g_feFade.m_texDict.Free(m_layer, m_backdrop);
        m_backdrop = 0;
    }
    CFeSprite **p = m_label;
    int n = 2;
    do {
        int layer = m_layer + 1;
        if (*p) {
            g_feFade.m_texDict.FreeInline(*p, layer);
            *p = 0;
            g_feFade.m_texDict.FreeInline(p[-2], layer);
            p[-2] = 0;
        }
        p++;
        n--;
    } while (n);
}

extern float g_fe_570394;               // 0x00570394 (anchor of the player badges)
// One 8-byte pair (h7w): declared as two floats and read as a CVec2, its y fell on whichever global the link put next.
#include "core/vec2init.h"
extern SVec2Init g_fe_406E10Data;  // 0x00406E10 badge frame padding (6, 6)
#define g_fe_406E10 ((CVec2 &)g_fe_406E10Data)

// esc44 wrapper (esc73): CreateEntry's own CVec2/CVec4 locals took WStrFormat 0x1B2FF0's EBX param (arg4) away
// in the whole program through its direct call of FormatInt 0x589E0.
static __forceinline void EntryFormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    FormatInt(value, dst, fmt);
}

// FUNCTION: 0x000c2fc0
// (h6w 6 -> MATCH: the frame's size and position read m_label[slot] at each use. Earlier notes: h5w 45 -> 6:the padding is the global CVec2 itself, not a copy (28), offset
// stored through a params pointer (12), the text width is the x of a CVec2 local without CONV_EXPOSE (6: all stack
// slots right); left: one load order, the game adds pad2.x + label->size.x, ours label->size.x + pad2.x (y agrees);
// 20 spellings of the sum: 6 or 41-130. Before: 45; f43j 88 -> 45: CONV_EXPOSE(height) (local-exposure sweep; f11b's frame
// table already had the game's {height, black} slot 0x40: the game stores height there in the entry block,
// `movss [esp+0x40],xmm0` at 0xC2FE6, and ours kept it in a register until the call): the frame is the game's
// 0x48. white exposed 82, anchor 85, the other locals the same or worse. esc678: 88 with the real SetupTextBox in the harness (C_vt_003AB4B8.r2d5.cpp; = the whole-program score; the 76 below was against the clobber-set stand-in); frame 0x38 against the game's 0x48: ours shares white's slot with black, the game keeps black apart (0x40, shared with height) and shares white's with number/texture; tried esc678 against the real callee: {white, pivot, call} block, {black .. Place} block, black declared first, `pad2 + label->size`, in all 12 combinations: 88 each (scopes do not move the packing); `text` declared before `number`: 143. esc415 187 -> 76:the params are a member array indexed from `this` (SBadgeView: this + slot*24 + 0x20.., font via the slot*3+6 index for free), Place gets a fresh CVec2(0,0) pivot (the game multiplies by its XMM7 zero, not the escaped `pivot`), pad*2 is computed before `label` is loaded, and the SetupTextBox stand-in clobbers XMM0-5 only (xmmclobber MORE!) so XMM7 lives across it. Left: the frame packing (game white at 0x10 over the texture/number slot, pivot 0x30, pos 0x38, height 0x40 shared with black; ours number 8, height 0x18, pivot 0x20, pos 0x28, white 0x30), offset.y stored before the &params lea, pad.x/pad.y/2.0 in XMM1/XMM0/XMM2 rotated. Tried esc534: {number+format} and {white, pivot, SetupTextBox} as two blocks, or as two forceinline helpers
// of a local struct: 143 (frame 0x38, packs more than the game's 0x48); number block alone also worse.
// Tried esc415: white/pivot block-scoped (114), number block-scoped (132), offset as a CVec2 copy (118), y-then-x (76), `pad2 + size` (76). Older: pos/height declaration order x2, params through pointer vs array view, padding as two floats)
// f11b (88, no change): the two frames as lifetime sets. Game: 0x10 {texture, number, white, operator results},
// 0x28 {text pointer, operator r}, 0x30 {pivot, anchor}, 0x38 {pos}, 0x40 {height, black}. Ours: 0x10 {texture,
// number, pivot, anchor}, 0x18 {text pointer, operator results}, 0x20 {height, r}, 0x28 {pos}, 0x30 {white, black}.
// So the game's white takes the number slot and black the height slot; ours gives the number slot to pivot. Tried
// (variants): pivot declared before white 88, height computed after FormatInt 110, pos after FormatInt 140, white
// set up at the top or before `number` 123, black set up before SetupTextBox 123, height and pos late 167.
// ptrescape.py: both callees only read the locals on both sides (no escape difference).
// Creates the badge of one local player: a text box with the player number and a black frame
// around it.
void C_vt_003AB4B8::CreateEntry(unsigned char slot, char car)
{
    int layer = m_layer + 1;
    int texture = g_feFade.m_texDict.m_textureId;
    CVec2 extent;                       // h5w: only x is used; as a CVec2 it keeps the game's stack slot, shared with black
    extent.x = g_fe_570394 - 40.0f;
    CVec2 pos(50.0f, (float)slot * 135.0f + 105.0f);
    m_label[slot] = (CFeSprite *)g_feFade.m_texDict.Alloc(texture, layer);
    m_frame[slot] = (CFeSprite *)g_feFade.m_texDict.Alloc(texture, layer);
    struct SBadgeView { char pad[0x20]; CFeTextBoxParams params[2]; };
#define all (((SBadgeView *)this)->params)
    CFeTextBoxParams *params = &all[slot];
    params->offset.x = 1.1f;
    params->offset.y = 1.1f;
    all[slot].size = 28.8f;
    all[slot].scale = 0.0f;
    all[slot].font = g_graphicsManager.m_font;
    all[slot].a = -1;
    all[slot].b = -1;
    int number = car + 1;
    UTF16 *text = (UTF16 *)((char *)this + 0x50 + slot * 0x100);
    EntryFormatInt(&number, text, (const UTF16 *)g_textBank->strings[1]);
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    CVec2 pivot(0.0f, 0.0f);
    ((CFeSpriteDef *)m_label[slot])->SetupTextBox(extent.x, &pos, &pivot, (const CFeFade *)&white, text, &all[slot], 0x67, 2);
    CVec4 black;
    black.x = 0.0f;
    black.y = 0.0f;
    black.z = 0.0f;
    black.w = 1.0f;
    const CVec2 &pad = g_fe_406E10;
    // matching: the label through the member at each use, no pointer local (6 -> 0; with one 41)
    CVec2 size = m_label[slot]->size + pad * 2.0f;
    m_frame[slot]->Place(m_label[slot]->pos - pad, CVec2(0.0f, 0.0f), size, black, Draw2DSprite);
#undef all
}

// FUNCTION: 0x000c3260
void C_vt_003AB4B8::FreeEntry(unsigned char slot)
{
    int layer = m_layer + 1;
    if (m_label[slot]) {
        g_feFade.m_texDict.Free(layer, m_label[slot]);
        m_label[slot] = 0;
        g_feFade.m_texDict.Free(layer, m_frame[slot]);
        m_frame[slot] = 0;
    }
}

// FUNCTION: 0x000c32a0
// A half-transparent black rectangle over the whole screen.
void C_vt_003AB4B8::MakeBackdrop()
{
    // matching: the texture id read into a local before the Alloc call (permuter_tier2_1104; inline in the call it
    // scored 12, ECX/EDX swapped in the CVec2 temp copies)
    int texture = g_feFade.m_texDict.m_textureId;
    CFeSprite *s = (CFeSprite *)g_feFade.m_texDict.Alloc(texture, m_layer);
    m_backdrop = s;
    CVec4 black;
    black.x = 0.0f;
    black.y = 0.0f;
    black.z = 0.0f;
    black.w = 0.5f;
    s->Place(CVec2(0.0f, 0.0f), CVec2(0.0f, 0.0f), CVec2(640.0f, 480.0f), black, Draw2DSprite);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
SVec2Init g_fe_406E10Data = { 6.0f, 6.0f };              // 0x00406E10
float g_fe_570394 = StartValue(580.0f);                  // 0x00570394
// ==== end of data ====
