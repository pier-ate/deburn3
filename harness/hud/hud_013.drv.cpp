// Harness driver for src/hud/hud_013.cpp (speed accessor).
#define H13_SETTEXT_SAME
#include "hud/racestate.h"
#include "hud/hud013widget.h"
#include "common/conv.h"
#include "common/leafclob.h"
#include "core/textbank.h"
#include "frontend/feheap.h"

CPlayerCar g_cars[2];
CPlayerCar *volatile g_carPtr = &g_cars[0];
float g_out;
static void (*volatile g_fp)();
int g_sink13;
CB3HUDScoreList g_w13;                  // keeps the vtable (Update) alive

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // 0x16CE12: the car pointer in EAX, the result in XMM0.
    g_out = g_carPtr->GetSpeed() * 4.0f;
    g_w13.Init();                       // 0x52CE7 HudInitModeWidgets: this=ESI
}

// ---- stand-ins for Func_58F80 (0x58F80) ----
int g_language;
UTF16 g_minusSign, g_decimalPoint;
CB3HUDManager g_hudManager;
void *g_fe_4608F4;
static volatile int g_fmtSink;
static volatile float g_fmtF;
// 0x1B2EF0 IntToWStr: out=EAX, value=ECX, minDigits and separator on the stack (caller pops).
UTF16 *IntToWStr(UTF16 *out, unsigned value, int minDigits, UTF16 separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    g_fmtSink = (int)out;
    g_fmtSink = value;
    g_fp();
    g_fmtSink = minDigits + separator;
    return (UTF16 *)g_fmtSink;
}
// 0xF67B0 MeasureFeText: text=EAX, flags on the stack (caller pops), width in XMM0; a leaf in the game
// (XMM5-7 survive it).
float MeasureFeText(const unsigned short *text, unsigned char flags)
{
    CONV_STACK(flags);
    CLOB_XMM2(); CLOB_XMM3();   // esc418: the game's set is XMM0-3 (xmmclobber FEWER!)
    return (float)text[0] * g_fmtF + flags;
}
// 0x1C1A60 Draw2DImage: only its address is taken.
struct CFeSprite;
struct CFeImageCtx;
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { g_fmtSink = (int)spr + (int)ctx; }
void *volatile g_pinDraw2D = (void *)&Draw2DImage;

// ---- stand-ins for Init (0x58AD0) ----
CRaceState g_raceState;
float g_hudGridRight, g_hudGridLeft;
CTextBank *g_textBank;
// esc312: re-escaped g_raceState (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape13[] = { &g_hudManager.barColour, &g_hudManager.colourHi,
                                      &g_hudManager.white, &g_hudManager.colourMid, &g_textBank, &g_raceState };
static volatile int g_initI;
static volatile float g_initF;
static CVec2 *volatile g_initAl;
static __declspec(noinline) void RegSink(int player, CB3HUDManager *owner, int nPools)
{
    g_initI = player;
    g_initI += (int)owner + nPools;
    g_fp();
}
// 0x4E100 CB3HUDComponent::Init: this on the stack, player=EAX, nPools=ECX, 4 ints on the stack (ret 0x14).
bool CB3HUDComponent::Init(int nPools, int player, int nSprites, int nTexts, int anchor, int flags)
{
    CONV_STACK_THIS(); CONV_STACK(nSprites); CONV_STACK(nTexts); CONV_STACK(anchor); CONV_STACK(flags);
    g_initI <<= nPools;
    m_flags = flags;
    m_anchor = anchor;
    m_nPools = nPools;
    m_player = player;
    RegSink(player, m_owner, nPools);
    g_initF = 1.0f;
    CVec2 al(1.0f, 2.0f);
    g_initAl = &al;
    return true;
}
// 0x1C6850 CFeTexDict::Alloc: the real out-of-line body (this=ECX, layer=EAX, parent on the stack: Func_58F80 calls it).
// w32c: the game inlines it into Init instead, which hud_013.cpp expands itself (InitAllocSprite); one `inline`
// definition with a member-pointer pin (esc431) gave Func_58F80 the declared convention and merged its two calls.
CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
{
    CFeHeap *heap = m_layers[layer].blocks.heap;
    CFeBlockList *list = &m_layers[layer].blocks;
    CFeBlock *block = heap->freeList;
    if (block) {
        heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        // esc441: render2d_006's FeMoveBlock link form (used read once, `b->next = used` in both arms): the
        // game's `mov [eax],ecx` in both arms of Init's inlined copies.
        CFeBlock *used = list->used;
        if (!used) {
            block->next = used;
        } else {
            block->next = used;
            used->prev = block;
        }
        list->used = block;
    }
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)((char *)spr + 0x38) = parent;
    return spr;
}
void DrawSplitBar(CHudSprite *spr, void *ctx) { spr->u = *(float *)ctx; }
int g_h13SetTextSink;
void (*volatile g_h13SetTextFp)();
// 0xF68E0 SetText: this and 7 more on the stack (ret 0x20), text=EAX, pivot=ECX.
// esc52: pointer params kept on the stack with `volatile` (same callee code as CONV_STACK) so the
// caller's CVec2/CVec4 locals don't escape (CONV_STACK on a pointer param costs the caller a 16-byte slot).
void CFeSprite::SetText(const CVec2 *volatile pos, const CVec4 *volatile colour, const CVec4 *volatile colour2,
                        float height, float scale, unsigned char flags, float maxWidth, const CVec2 *pivot,
                        const wchar_t *text)    // esc230: CHudSprite::SetText is a view of this (hudwidget.h)
{
#ifdef H13_SETTEXT_SAME
    // esc431: hud_012.standins.cpp's form (pos pinned too, text/pivot summed into an OWN sink with an own call)
    // gives conv SAME, but 0x58AD0 429 -> 424 and 0x58F80 1259 -> 1278: off. CONV_STACK(pos) with the shared
    // g_initI sink put pivot on the stack too (ret 0x24; 426 / 1299). The default form has pos=EDI.
    CONV_STACK_THIS(); CONV_STACK(height); CONV_STACK(pos);
    CONV_STACK(scale); CONV_STACK(flags); CONV_STACK(maxWidth);
    g_h13SetTextSink = (int)text;
    g_h13SetTextSink += (int)pivot;
    g_h13SetTextFp();
#else
    CONV_STACK_THIS(); CONV_STACK(height);
    CONV_STACK(scale); CONV_STACK(flags); CONV_STACK(maxWidth);
    g_initI = (int)text;
    g_initI += (int)pivot;
    g_fp();
#endif
    this->pos = *pos;
    this->colour = *colour;
    this->colour.w = colour2->w + height + scale + maxWidth + flags;
}

// Base-class virtuals the vtable references (0x4E1B0 / 0x4E2F0).
void CB3HUDComponent::UpdateTransition(float t, bool fadeIn, int a, int b) { CONV_STACK(t); CONV_STACK(a); g_sink13 = (int)t + a + b + fadeIn; }
void CB3HUDComponent::Slot2(bool on, int state, int prev) { CONV_STACK(on); CONV_STACK(state); CONV_STACK(prev); g_sink13 = state + prev + on; }
