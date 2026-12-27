# Matching notes: src/frontend/widgets/rewardtext.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "core/rdataconst.h"`
g_k3A1248 (pi/180: the game reads the .rdata object, esc208)

`extern const int g_fe395710[3][2] = { { 2871, 2872 }, { 2873, 2874 }, { 2875, 2876 } };`
0x00395710 (b6x: a row per layout mode m_78, as g_fe395728)

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.

## 0x000B8850 C_vt_003AB478::Setup

FUNCTION: 0x000b8850
(esc325 9 -> MATCH: the five bytes at +0x20 are cleared by a byte loop. The loop's own zero (`xor ecx,ecx`,
stored as `mov [+0x20],ecx / mov [+0x24],cl`) is not shared with the bool `m_0B = false`, which stays
`mov byte,0`; with two separate constant-0 stores (int + char) the byte zeros were CSE'd and +0x0B took CL.
memset(.., 0, 5) gives the same split but addresses through `lea edx,[eax+0x20]` (21). esc252: the +0x48 block
written through a `float *c` and m_mode re-read from memory as in the game.)
Resets the widget for `mode` and loads that mode's colour/size tuning, then lays it out.

## 0x000B8A10 C_vt_003AB478::Release

`f = g_2dCorners[n - 1].x - (0.5f - g_2dCorners[n - 1].y) * 0.4f;`
(q35x) the text's last corner

The calls' CVec2 arguments (pivot, a computed position) are expression temporaries in the game, packed into shared
frame slots: by-reference parameters, then the address (w50b, as BA1C0's SetImageRef).

## 0x000B8BC0 C_vt_003AB478::Func_B8BC0

FUNCTION: 0x000b8bc0 ?Func_B8BC0@C_vt_003AB478@@QAEXXZ (MATCHING m4x 49 -> MATCH: the second prompt's text read as an equal-arm ternary, the sprite through a local. Older: h14w 53 -> 49: the third prompt's position is written `[1] + [2]`, the anchor first; older: w50b 395 -> 382: the SetPromptText / SetText calls' pivot and computed position are by-reference temporaries (PromptTextRef / TitleTextRef, one fresh CVec2(0.5, 0.5) per call as the game: its pivot temps share the slot of the final loop's `c` at 0x30) and the title's `p` is a copy-init of g_fe4065A0[3] (only x goes through memory); still frame 0x44 vs 0x34: our ints v0/v1/v2/root start 8 bytes higher (a CVec2-sized slot at the very bottom is allocated and never referenced) and size / offset sit 8 higher than the game's 0x20 / 0x28; tried w50b with no change: `*pos - pivot * size` without the `offset` local, FeInlinePromptText taking the pivot as a float (by-value CVec2 is C2719); older: frame 0x44 vs game 0x34: address-taken CVec2 locals do not share the game's slots, and the schedule of the inline SetPromptText block differs (~300 diff lines, mostly offset-shifted copies); control flow, switch table, callee conventions (font=EAX/this=EDI, text=ECX), layer=EBX, edi=&m_0C and the rolled alpha loop agree; tried: for vs do-while loop (do-while rolls it), function-scope pivot and pos (frame 0x54), by-reference temporary pivot for the inline block, block-scoped pivot per call)
h8w 346 -> 53: the driver links the real SetPromptText / MeasurePromptText / SetText bodies and escapes g_textBank and
g_graphicsManager.m_font (207: the old stand-ins kept their pointer arguments, so the caller's vectors escaped); the common stores of
case 7 and case 11 are written once after the if (VC duplicates the tail into both arms). Left: the second prompt's
block only. The game keeps v1 in EDI from the compare to the text load, the new sprite in EDX and copies it to EDI
last; ours reloads the sprite from m_sprites[2]. A sprite local or m_sprites[2] for the store takes EDI away from v1
(143); about 60 forms of the block tried (slot pointers, by-reference helpers, text / font locals, statement orders).
Builds the widget's prompt sprites for the current mode: a backdrop text (string 0x389) in m_0C,
the mode's prompt text in m_10 (and a second one in m_14), and an optional title pair in m_1C/m_18.
Then marks both heap layers and clears the alpha of all five sprites.

`pos = kFirstLinePosition + kLineStep;`
h14w: the anchor first (53 -> 49)

Both arms read the same text: a plain read loads it too early and moves v1 out of its register (m4x 49 -> MATCH).

esc683: the two cues through inline candidates. Layout is an aligned frame; its direct sound calls took
FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 2). esc568's rule.

## 0x000B9180 C_vt_003AB478::Layout

FUNCTION: 0x000b9180 ?Layout@C_vt_003AB478@@QAEXXZ (MATCH, g1: the constants in the game's order too, see the comment in the body. History: esc599: datacheck: the game multiplies by 360 (0x3B1C1C) BEFORE pi/180; the split form `ph = ph * 360.0f; ph = ph * g_k3A1248;` gives that order but flips the start + fadeTime add operands (30, swapped operands too), so the one-expression form (wrong constant order, 24) stays; esc257: ddc's pulse block, `* g_k3A1248 * 360.0f` (radians first), ns = ScaleVec2(s, size) by value, h = (ns - size) * 0.5f and pos = base - h in one expression, 210 -> 24 (= ddc): frame and XMM numbering now right; left only s * size.x (game copies s: movaps xmm2,xmm0; mulss xmm2,[x]; ours loads x first), v.x * s and mixed orders same 24. Before: control flow, jump table, Play/_ftol2 calls, ebx=1 and the per-iteration sprite re-reads match; differs in XMM numbering (game loads 1.0 into XMM1 at the top and keeps inv in XMM2, ours XMM3/XMM1), frame 0xa8 vs 0x88 (game has more distinct CVec2 temp slots and separate ClampF slots) and the stack offsets that follow; tried: sprite cached in a local (worse, ebx lost), re-read v->spr[i] each use (best), else-arm for c.w (219, worse), split clamp arg (210, tie), named one=1.0f constant (213), inv computed before the colour copy (210, tie); suspect: the ClampF inline stores its 0/1 bounds to stack slots before the division (game 0x1c/0x5c slots) and the CVec4 copy order; best score 210)
Animates the five elements (this=EDI): fades each in over its duration, runs the per-element effect
(sound cue, pulse, alpha) and fades it out again once its end time has passed.

## 0x000B95B0 C_vt_003AB478::Init

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
