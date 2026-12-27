# Matching notes: src/frontend/widgets/postevent.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const float g_k398378   = 340.0f;`
0x00398378 (q37x: the copy all code reads)

`extern const float g_k3983BC   = 294.0f;`
0x003983BC (q37x: the copy all code reads)

esc665 (esc500/esc568 wrapper): AddTime's aligned callers in this object carried their context through its direct
FormatTime call down to FormatArgs 0x641C0, which then took `b` on the stack in the whole-program link (game:
a/b/c = EAX/ECX/EDX). Found with 2-object sublinks flow/formattext + each FormatTime caller (`ebxhunt.py sub --ltcgfull`);
the second edge is screens/groupboard's BoardApplyTime.

esc683: this component's sound cues through inline candidates (its Play calls use sfxplayer.h's SfxPlayInline).
Six of its functions have a realigned frame (0xE5570, 0xE6CB0, 0xE6F60, 0xE7640, 0xE8BC0, Slot0 0xE9900); a
direct call from one of them, or from a function they call, to a CSfxPlayer cue took FindSound 0x1C9E50's id
out of EBX for the whole program (hubscan depth 2). esc568's rule.

`#include "game/teamcrashtally.h"`
the two numbers shown by the crash-breaker screen (0x004D4960; f42h: was `extern int g_fe_4D4960[2]`)

## 0x000E3B70 DrawFeRowText

FUNCTION: 0x000e3b70 (h1j 89 -> MATCH: the first block's 0.2 goes through a double conversion (35 -> 0). 89 -> 35: the second block's growth is `(size * params[0]) * 1.0f`, the first block's expression with a scale of 1 (the game's extra copy of a copy through [esp+0x18]/[esp+0x28]); left: block 1's params[1] stays in XMM0 in the game (ours copies it to XMM1) and its `temp + size` addss operand roles; tried for that: an inline GrowText(size, amount, scale) helper, by reference, named grow, a K local (all 35), params[1] through a local 33, `sum + r.size` 62, member-wise 87. History: frame 0x44, calls, constants and control flow match; the CVec2 temporaries differ: the game keeps the grown size in XMM registers (stored to r.size after the pos sub) where ours stores it first and reloads; tried: one expression per statement, named grow/grow2/d/h, named ns stored after pos, separate second local (frame +0x20, fixed by reusing r); esc422: `r.size += ..; r.pos += ..;` (CVec2::operator+=) in both blocks keeps the sums in XMM and stores them straight into r: 209 -> 89; member-wise `r.size.x = g.x + r.size.x` 135 (both blocks) / 122 (first block only), `r.size += r.size * params[0]` without grow = with grow; left: block 1 adds size.x + g.x (game loads the scaled temp then adds the register: `addss xmm0,xmm1`), block 2 lacks the game's second round trip of grow through [esp+0x18]/[esp+0x28] (a copy of a copy), XMM0/XMM1 swapped in block 1; best score 89)

esc422: compound `+=` (CVec2::operator+=): the sum stays in XMM registers and goes straight
into r, where `r.size = x + r.size` built a temporary first (209 -> 89)
h1j: the factor converted through double keeps the scale in its own register (35 -> MATCH; found by the permuter)

m15w: two statements, so 90 is multiplied first as in the game (0xE3CF3; one expression swaps the two constants)

`r.size += (r.size * params[0]) * 1.0f;`
h1j: the first pass's form with a scale of 1 (89 -> 35)

## 0x000E3E90 CB3PostEventComponent::Init

The same with the 1.0f (pool 0x3B168C) passed in: SetRowType loads it once into a register at entry and
stores it for both the node and the row (esc255; six g_k3B168C[0] reads reload it per store, 143 vs 24).

## 0x000E3F20 CB3PostEventComponent::SetRowType

FUNCTION: 0x000e3f20 ?SetRowType@CB3PostEventComponent@@QAEXHHH@Z
esc610 24 -> MATCH: invSize written through a named `CVec2 *invSize = &spr->invSize` (the esc590 slot form on
the sub-object; a float* slot on x alone, on y, or on both stays 24). History (esc306 behaviour fix: invSize.x (+0x20) is k*38/width*30 and invSize.y (+0x24) k*19/width*30 [game 0xE4093/0xE409B: xmm0 = k*19 -> +0x24, xmm7 = k*38 -> +0x20]; the old body had them swapped and scored 24 only because the harness masks the pool addresses; the fixed body also scores 24, same rows; tried after the fix: x store between the pos temporary and the pos store (60+), y-then-x statement order (25); score 24 again (esc255: esc240's incomplete-array g_k3B168C made every read a reload, 143; one `const float one = g_k3B168C[0]` local for the node, row and k/inv, scale its own copy); esc202: 119 -> 24: `CVec2 sz(width, 30.0f)` first with a literal height (the game folds pivot.y*30 = 15.0f), k*19/k*38 as ky/kx locals, inv = 1/sz.x, invSize = k? * inv * sz.y, `pos = anchor - pivot * sz` through the CVec2 operators (the game's stack temporaries), and item->m_04 re-read after FeCopySprite; left: only the invSize.x multiply/store is scheduled before the pos store where the game puts it after pos.x; tried: y before x (25), x after pos/size (79), x after pivot/anchor (25), CVec2(kx*.., ky*..) ctor (44), CVec2(kx,ky) * s (91-107), h local (123); best score 24)
Makes item `index` a row of kind `b` (a is its type): a centre node under the row's root and a
background bar sprite (width by kind), plus a dimmed copy for types from 6 up.

`CVec2 *invSize = &spr->invSize;`
esc610: through a named pointer the x store lands before pos.x (24 -> MATCH)

## 0x000E4270 FeRowSetCaption

FUNCTION: 0x000e4270 ?FeRowSetCaption@@YIXPAVCB3PostEventComponent@@HHH@Z
esc277: matched by the harness, not the body: the order of the zero (xorps xmm1) and 0.5 (movss xmm2) loads
after the Alloc call followed the callee SetupFontText's body; the TU's stand-in file now uses the game's
body (FE_FONTTEXT_GAMEBODY). Before that ~20 source shapes (declaration order, named zero, field stores,
helpers) all scored 6.
Gives item `index` a 28 high caption sprite (text id `textId`) at its left edge + 20.

## 0x000E4340 FeRowSetLabel

FUNCTION: 0x000e4340 ?FeRowSetLabel@@YIXPAVCB3PostEventComponent@@HPAUCFeSpriteDef@@HMM@Z
esc195: spr (EBX) was re-homed on the stack by the aligned callers' direct calls; every caller now goes through
the FeRowLabel wrapper below (no aligned object), E6CB0 calls Func_E6C40 through FeRowSetup, and the driver no
longer calls E6C40 directly from its aligned helpers. spr third in the declaration = the game's set-up order.
Gives item `index` a 36 high text sprite (`spr` is really the string; slot `slot`) right of its first sprite.

## 0x000E4410 FeAddPromptSprite

FUNCTION: 0x000e4410 ?FeAddPromptSprite@@YGX_NPAVCB3PostEventComponent@@HHH@Z
(esc195 FeRowPrompt wrapper put w in EBX; esc196: the layer read before the item address gives flag=AL,
index=ECX like the game: MATCH)
Adds a prompt text sprite (slot `dst`) at the right end of sprite `src` of item `index`.

esc195 (esc44 form): every caller calls FeRowSetLabel through this wrapper, which holds no aligned object.
Called directly from the aligned bodies (E5570/E68F0/E7640/E6F60 CVec2/CVec4 locals, E5270's dead CVec2),
LTCG re-homes the string param `spr` on the stack (`push ebx; mov ebx,[ebp+8]`, ret 0xC) for every caller;
the game passes it in EBX (ret 8). The pre-inlining direct caller decides, so the wrapper keeps EBX.
The same wrapper for FeRowSetNames 0xE79A0 (index=EBX in the game): E6200 124 -> 88, E6B70 46 -> 37, E79A0
82 -> 75 (E9C50 110 -> 113).

`f = g_2dCorners[n - 1].x - (0.5f - g_2dCorners[n - 1].y) * 0.4f;`
(q35x) the text's last corner

## 0x000E44D0 CB3PostEventComponent::Func_E44D0

FUNCTION: 0x000e44d0 ?Func_E44D0@CB3PostEventComponent@@QAEXHHH@Z (esc242: matches with decompdecomp's body; earlier note: body, convention (this=ECX, index=EAX, ret 8), frame, every call and the inlined SetPromptText float code match; left: callee-saved homes and the head schedule: game has this copied to EDI, layer=ESI (reused as the view pointer), item=EDI, spr=EBX and the text pointer spilled to [esp+0x10]; ours item=ESI, layer=EDI, text=EBX, spr=EDI, view in a scratch reg; tried: heap/item/layer order (item first fixes this/index regs), view pointer passed separately, layer inlined at the Alloc call, Measure stand-in clobbering XMM (needed))
Gives item `index` a 30 high title text sprite (the text of id 0xBF4, formatted) right-aligned
20 left of the item's sprite `refSlot`, stored as sprite slot `slot`.

==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
address order; .bss in predicted name-hash order (docs/research/bss-order.md).
(q35x) The header's three names are this file's own constants above (they were floats of their own: a second copy of each number in the program).

## 0x000E46D0 CB3PostEventComponent::Func_E46D0

FUNCTION: 0x000e46d0 ?Func_E46D0@CB3PostEventComponent@@QAEXHMHH@Z
esc280: matched (8 -> 0) by giving the FormatTitleText 0x5A920 stand-in the game's body (FE_TITLETEXT_GAMEBODY
in the stubs: the real one is not a leaf, it calls WStrNCpy); the last difference was `lea eax,[eax+eax*8]`
scheduled after the layer movsx. esc196: 107 -> 8 (SetPromptText stand-in reads pos/pivot/colour, layer read
before the item address, g_textBank read at its use, the driver call out of AlignedHelper).
Gives item `index` a 36 high prompt text sprite (slot `a`, text `b`, pivot x `v`) right of its first sprite.

## 0x000E47B0 CB3PostEventComponent::Func_E47B0

FUNCTION: 0x000e47b0 (uv on the stack unless E6F60 calls it through the FeRowBadge wrapper and the driver's
ProviderE47B0 runs outside the AlignedHelper chain; the m_layer read first, as in FeRowSetText/E4840, gives the
game's this=EDX, index=ECX, uv=EAX: MATCH)
Gives item `index` a 64x64 image sprite (uv rectangle `uv`) under its first sprite, as slot `slot`.

## 0x000E48E0 CB3PostEventComponent::Func_E48E0

FUNCTION: 0x000e48e0 ?Func_E48E0@CB3PostEventComponent@@QAEXHHHM@Z
esc196: MATCH from three causes together: (1) the FeRowIcon wrapper at every call (E5570 is an aligned body, and
the driver's call moved out of the AlignedHelper chain): icon left the stack; (2) the layer read before the item
address (`layer = m_layer + 2` first): this=EDX, icon=EAX like the game (item first: this=ECX, icon=EDX);
(3) g_fe_571A24 not in the driver's escape array (the game hoists its load above the item store).
Gives item `index` a 40 high icon sprite (texture and flags of icon `icon`) at x, as slot `slot`.

esc196: the same wrapper for Func_E48E0 (icon=EAX in the game; E5570 is an aligned body).

esc195: the same wrapper for FeAddPromptSprite 0xE4410 (this=EBX in the game): E4990 22 -> 18, E5270 143 -> 141.

## 0x000E4990 CB3PostEventComponent::Func_E4990

FUNCTION: 0x000e4990 ?Func_E4990@CB3PostEventComponent@@QAEXHHHPAUCFeSpriteDef@@0_N1@Z
(esc195 FeRowLabel/FeRowPrompt wrappers 46 -> 15; esc196: FeAddPromptSprite 0xE4410's own convention fixed
(layer first) and declared (flag, w, index, ...) by R9: MATCH)
Sets item `index` up with a type, a text and a sprite (plus a prompt text), and an optional
second sprite with its own prompt text.

## 0x000E4A30 CB3PostEventComponent::Func_E4A30

FUNCTION: 0x000e4a30 ?Func_E4A30@CB3PostEventComponent@@QAEXXZ (esc242: matches with decompdecomp's body; earlier note: esc235: 85 -> 71: the block take as its own inline helper with `if (!block) return 0;` (FeBlockTake) gives the game's `xor eax,eax; jmp` null arm; left: the game keeps parent in EDI and &kids in EDX (lea edx,[eax+0x40]) where ours folds kids into [ecx+0x44], and the final 8-dword fill goes through `lea eax,[esi+0x1d8]` + ECX value; tried (esc235): pointer-walk fill loop (79), short pair fill (74), tail pointer before the clear loop (71); earlier: body, stores and loop match; the inlined AddChild differs: game keeps the parent in EDI (mov edi,eax) and works through lea edx,[parent+0x40] with [edx+4] for kids.used, materialises the null block with `xor eax,eax; jmp`, ours folds to [ecx+0x44] and je-skips; shifts everything after; tried: forwarding helper, local kids/heap pointers, open-coded, if/else null arm, do-while loop, int/short tail store loops)
Builds the row widget: a root node under the front end's, empty item/sprite tables and a text buffer.

## 0x000E4CF0 CB3PostEventComponent::Func_E4CF0

esc600: IntToWStr written in an inline candidate at every call in this TU. The direct calls (Func_E7A70,
Func_E68F0 (aligned), FeFindRowSource, FeFindRowSprite) took IntToWStr's dst out of EAX for the whole program
(sublink string/wstring + this TU: only all of them together restore it; the game keeps EAX). Same rule as
worldtime's RaceMsgDigits (esc598); harness scores unchanged.

## 0x000E4E10 FeFindRowSource

FUNCTION: 0x000e4e10 FeFindRowSource (f43i MATCH 4 -> 0: `CONV_EXPOSE(flag)` as the first statement (mode / found equally; the dead `lea` of a stack parameter is what the f18a / f38e lists were missing: the track pointer then takes EBX); history: NONMATCHING w30b 30 -> 4: the final `switch (flag)` has its `default: return 0;`
arm FIRST (before `case 0x20`): VC then keeps the shared `return 0` block after case 0x20's `mode` test (the game's
`cmp eax,0x20; jne ret0; test mode; je body; ret0: ...; body:`) instead of right after the dispatch (30 -> 4, 0 lost);
left: the track pointer (`track`) sits in EBP, the game's EBX (it shares EBX with recB, which is dead there; ours
avoids it: car/EBP in both); tried: recB assigned 0 in each branch instead of one initialiser (246), `track` and
`car` declared at function scope (4, same code). f13d 194 -> 30: BEHAVIOUR FIX the 0x20 row's early exits (no net record, money == -1) return result without writing *found (ours stored false); result is address-exposed (CONV_EXPOSE: the game keeps it in [esp+0x14] on every path and reloads it at 0xE51BE instead of folding 0; 191 -> 44); the text-heap slice through a local before `result =` in rows 2 and 8 (row 4 matches with the direct form), `*p = minus; v = -v; p++`. Left: the track record pointer sits in EBX in the game (ours EBP, like `car`), and the shared `return 0` block sits after row 0x20's mode test (ours at the switch default); `if (flag != 0x10) { if (flag == 0x20) {..} return 0; }` scores 209, `if (flag != 0x20 || mode) return 0` and a fall-through default 80. MVP draft from the disassembly, mvp_loop52)
f18a (4, nothing moved; 23 more forms): all 4: a named track index, recB declared first / before result / after net,
track and car at function scope, an else arm for the car rows, a `tables` pointer, char* track, the first switch's
default first, case 0x10 before 0x20, CONV_EXPOSE(result) placed late; worse: recB uninitialised (94) or zeroed per
arm (37-169), a named table pointer (18), no CONV_STACK pins (26), result volatile (39), no CONV_EXPOSE / an
address-only pin (137). The dead `__asm lea` is the only form found that keeps result in its slot: whatever the
original used for that (a by-reference helper?) is probably also what frees EBX for `track`.
f38e (4, same rows, but all four dead-asm pins are gone): the track rows fall out of their `if`, the car rows sit
in the else and break, and ONE `return result` ends the function: result then has several reaching values at the
0x20 row's breaks, so VC cannot fold the null and reads the slot as the game does (CONV_EXPOSE and the three
CONV_STACK pins removed; row 4's slice through a `buf` local like row 8). Left: `track` in EBP, game EBX. EBX also
holds the entry zero (result's null, the mode == 1 arm's `cmp r,ebx`): with a non-zero initial result track takes
EBX (diagnostic f2), and with the track rows' RecordHeldBy loop replaced by one compare too (n4); more uses of
track (+1..+3), no car pointer, a constant instead of mode in either loop, do-while / flag / row-pointer /
by-reference / (tables, kind) helper forms, held locals, declaration orders of result / recB / net and direct
returns in any arm all leave it in EBP (about 100 variants, build/agent_f38e/e4e10*.py).
The value text of results row `flag` for player `mode` (0/1): 1 best lap time, 2 a signed count (+0x68),
4/8 distances (+0x64 longest drift?, +0x5C longest oncoming?), 0x10 the money total, 0x20 money of the race;
*found = whether the player holds the record (the track's / car's five-entry tables in g_progress). Online the
values come from the net result records. Null when the row has no value.

`CONV_EXPOSE(flag);`
f43i: 4 -> MATCH (flag / mode / found each give it): the stack parameters are read from their slots

One return for the track rows and the car rows: the 0x20 row's early exits leave *found alone and
reach it with result still null (0xE51BE reads the slot, f13d / f38e).

## 0x000E5270 CB3PostEventComponent::Func_E5270

FUNCTION: 0x000e5270 ?Func_E5270@CB3PostEventComponent@@QAEXXZ
Adds a row for every flag bit (1..0x20) set in the front end request: type, text, sprite label and
prompt sprite(s).
(esc235: MATCH with plain bools + CONV_ALIGN_OBJ() and the `spr2 = 0; if (D4D) spr2 = ..; if (!spr2) {..}
else E4990` arm order. The game's EBP frame with no `and esp` and a/b at the top of the frame is a deleted
CVec2 (W class); the 8-aligned {b,a} pair struct gave the frame but put the pair below the spills (16), a
double (CONV_ALIGN_NEED) or no aligned object gave an ESP frame (93).)

## 0x000E54F0 CB3PostEventComponent::Func_E54F0

`Func_E4BD0(0, m_138, g_k398CC0, 44.0f, 0.0f);`
q33x: a plain number: 0x39697C is heading.cpp's krRowIconWidth

Link-only escape (p572, esc229 linkctx.py kind 2): the widget harnesses escape these. /OPT:REF drops the array.

esc607: 0xE5570 calls CNetSession::FindSlot 0xFE590 out of line (this=ESI, id=EDI) while 0xE59A0 expands it:
a forwarding wrapper under inline_depth(0) keeps the call (esc548's form).

esc679: the expanded form for 0xE59A0 (the whole-program link called the member there; the game
expands it).

h10w: SetRowType 0xE3F20 expanded for the default bar (b = 4): the row's node, its bar and, for the types from 6
up, the dimmed second bar.

Equal arms (m15w): one more use of `parent`, no instruction; it then takes EDI and the row EDX (30 -> 0).

`CVec2 *invSize = &spr->invSize;`
esc610 slot form (0xE3F20)

## 0x000E5570 CB3PostEventComponent::Func_E5570

j1x (115, no change): as a member function (this on the stack) 113; ~100 forms of the head (node, layer, anchor, invSize).
h10w 202 -> 115: the head is SetRowType inlined (SetRowTypeSplit); the place search is an inlined function with
its own returns; the mode pointer is read before the player test.
l3x 115 -> 16: FeCopySprite 0xD3CB0 is `extern inline` (its COMDAT copy makes the callers treat it as clobber-all, so
the anchor's 0.0 is not carried over it); member function (index addressing [slot+this]); the mode pointer read before
the player pointer; the score stores written in both arms. Left: in the score arms the game copies score to EAX and
keeps &g_playerScore[racer] in ECX (a store after the if gives that, but swaps the homes of row / parent: 30).
FUNCTION: 0x000e5570 ?Func_E5570@CB3PostEventComponent@@QAGXHHH@Z (m15w 16 -> MATCH, 15 builds: one score store behind the if (30), then an equal-arm store on `(int)parent > 0` in the head. Older: m8w 16 unchanged, 21 forms: chained or copied score stores in the arm 16, the score cell by reference 53 / 57; on the 30 form (`shown = score` in the arm, one cell store after the if) 12 forms of the inlined head (parent local, item / type store order, equal arms) 30-115. w57d 209 (no change, only read): the 53 regalloc rows are one choice: the game loads row into EDX first (`mov edx,[ebp+0xc]`, lea ecx,[edx+edx*8]) and homes parent in EDI, ours homes row in EDI and parent in EDX, so every later `[ebx+edx]` / reload row differs; the head float registers (denominator xmm5 / sz.x xmm3 vs ours xmm3 / xmm5) follow; w49ad 214 -> 209: isRacer declared before `online` (the game stores [esp+0x16]=1 before [esp+0x17]=al), `lobbySlot` NOT initialised (the game never writes its slot on the p == NULL path: no `mov [esp+0x18],0`; it is only read when `online` and the player exists), textIdx as `int textIdx = racer; if (g_frontEndRequest.m_teams) textIdx += 0x242; else textIdx += 0x2f4;` (the game branches: add eax,0x242 / jmp / add eax,0x2f4; the ternary `racer + (f ? 0x242 : 0x2f4)` is the branch-free neg/sbb/and form); tried and worse: the anchor as an inline `CVec2(g_fe_571A14, 0.0f) - pivot * sz` (223) or declared after the invSize stores (230) (the game loads anchor.x only after the pivot*sz temp stores, but those forms move the other loads), item / layer / parent declaration orders (215 / 209, no gain), `CVec2 corner = pivot * sz` temp (209, no change); left: the game's callee-saved homes (parent EDI, row reloaded into EDX; ours row in EDI, parent in EDX), the head float schedule (denominator / sz.x / 30.0 registers xmm5/xmm3/xmm4 vs ours xmm3/xmm5/xmm4 plus an early anchor.x load) and the zero-register reuse (the game re-zeroes xmm0 / xmm2 before the two calls; ours keeps one xmm2). Before: esc613 235 -> 214: the
invSize pointer stores after the pivot/anchor locals (the game stores invSize right before pos); esc607 370 -> 235: FindSlot 0xFE590 called out of line through LobbyFindSlot (inline_depth(0) wrapper) with the harness copy emitted by `extern inline` instead of a member-pointer pin: this=ESI/id=EDI as the game (the pin made it thiscall ECX + stack); esc567 378 -> 370: the driver no longer escapes &g_hudGridBottom/&g_hudGridTop (tools/escprune.py); esc367 404 -> 378: `one` = the literal 1.0f, not g_k3B168C[0]; esc260: 422 -> 404 with `const float one` for the six 1.0 stores (the game loads 1.0 once); esc202: 410 -> 380 with SetRowType's bar set-up form; convention (4 stack args, ret 0x10), frame 0x24 and call sequence match in shape; callee-saved homes differ: game w=EBX, item=ESI, parent=EDI with row reloaded from [ebp+0xc] (ours w=ESI, item=EDI, row=EBX), so the sprite float schedule shifts; tried: CONV_STACK on all four params (needed: else w arrives in ESI, ret 0xc), item declared after AddChild (worse), volatile row (worse); permuter candidate)
Sets up the result row item `row` for racer `racer` (result slot `slot`): a centre node, a bar sprite of the
default row width and a second (copied) sprite, the racer's place and score from the lobby (online) or the
race (offline), then the caption, the name text, the label and the place/score figures.

## 0x000E59A0 Func_E59A0

`component->Func_E4BD0(0, component->m_138, 232.0f, 38.0f, 0.0f);`
q33x: 0x395BF0 is carousel.cpp's krFirstRowY, 0x399654 listbar.cpp's krTabLeftWidth

## 0x000E5B10 CB3PostEventComponent::Func_E5B10

FUNCTION: 0x000e5b10 ?Func_E5B10@CB3PostEventComponent@@QAEXHHHPAUCFeSpriteDef@@0@Z
esc195: matched once FeRowSetLabel took spr in EBX (FeRowLabel wrapper, spr third) and the SetupFontText
stand-in clobbers XMM3 like the game's (the 1.0 then lives in XMM4 across the two label calls).

esc44 form: BreakerKind called through a wrapper that holds no aligned object, so it keeps its third
register parameter (state=EDX, as the game).

## 0x000E5B90 FeFindRowSprite

FUNCTION: 0x000e5b90 ?FeFindRowSprite@@YGPAUCFeSpriteDef@@HPAVCB3PostEventComponent@@IH@Z (m13w 60 -> MATCH, 25 builds: case 0x40's
`(mode == 0) * 0x27E0` in equal arms on itself takes one step out of the EAX / ECX / EDX rotation; case 0x100's !recB arm then has other
registers than the arm below, so it can index the tag word like it without being merged. Older: k4x 68 -> 64: no `goto notext` / `goto fmt` any
more: every no-value arm returns RowText(0x9CC) itself and case 8 has its own copy of case 0x200's tail (VC merges the
copies, but only after they have advanced the EAX / ECX / EDX rotation: cases 0x10, 0x20 and 0x80 now have the game's
registers). Left: the same rotation is one step off from case 0x40's !res arm on, and case 0x100's !recB arm; k2x 84 -> 68: recB cleared again in the
offline arm gives recB EBP / id EBX as in the game; k1x 113 -> 84: the blocks and
every branch are the game's now (fail block behind the success return, three return copies). Left: recB EBX / id EBP (game the
other way round), the register rotation of the return copies, one mov in case 0x100's !recB arm; ~190 forms. h16w 165 -> 113: the net players through g_netSession, and in case 0x40 the `b == 0xFF` test and the !res arm each with a return of their own (`if (res) a = ..; else {..}`), only !recB / !recA share fail40; 560 builds. Left: case 0x100's !recB return is merged with the shared block (the game keeps a full copy), the homes of id and recB swapped, the slots of result and t; f43b 165 unchanged, 16 variants: two causes. (1) recB's zero / pointer lives in EBP and the two-player id in EBX in the game, the other way round in ours (regwebs: same webs, homes swapped; declaration order of recB / result / net, one function-scope id: no change). (2) The game keeps THREE full `return RowText(0x9CC)` copies (case 0x40's !res arm at 0xE5FA0, its fail block at 0xE5FFA laid out AFTER the kind return, case 0x100's !recB arm) and jumps to the shared notext block from cases 4 / 0x80 / 0x100's second test; ours puts the fail block at its last goto (in front of `a = res[0x94]`) and merges case 0x100's two tag stores. `if (!recA) goto fail40;` keeps the block there with the branch inverted (178); `goto notext` in the fail block and the !res arm scores 140 but removes the game's return copies (457 instructions for 473: further from the game's shape, not kept); goto notext everywhere 221. Before: draft from the disassembly, mvp_loop55; esc607 169 -> 165: BreakerKind called through the (unused until now) esc44 RowBreakerKind wrapper takes state=EDX as the game (was a, b in EAX/ECX and state on the stack); esc202: 1064 -> 1047, index now arrives in EAX (the `int t = index*2 + 0xEC` short index; the pointer form `(short *)w + 0xEC + index*2` put index in EDX) which fixed 0xE6200's call set-up; the body itself is not iterated)
The value text of RACE RESULTS row `bit` for player `mode`: 1 points (+0x4C; series total in a series),
2 the place name, 4 a time (+0x0C), 8 takedowns (+0x68; series total), 0x10/0x20/0x80 money (+0x84/+0x90/
+0x98), 0x40 the breaker kind's name, 0x100 the race money plus the extra, 0x200 a count (+0x88). The row's
tag word (w's shorts at 0xEC + index*2 + mode) starts at 0x400 and becomes `bit` when the row has no value;
the text is then 0x9CC. Online the values come from the net result records.

`recB = 0;`
k2x: cleared again here (homes of recB and id: 84 -> 68)

`{`
k4x: a copy of case 0x200's tail; VC merges the two

matching (m13w): both arms are the same offset; written so, the value does not advance the compiler's
EAX / ECX / EDX rotation, and every register from the !res arm below on is the game's

k1x: the whole success path inside the test puts the shared fail block behind its return, as in the game

esc196: the same wrapper for E7640 (an aligned body) -> Func_E6CB0 (index=EDX in the game).

## 0x000E6160 FeTextIdForBit

`case 1:`
its own arm (same body as default): table entry 0 -> range 1..16 (esc22)

## 0x000E6200 CB3PostEventComponent::Func_E6200

FUNCTION: 0x000e6200 ?Func_E6200@CB3PostEventComponent@@QAEXXZ (i4x 14 -> MATCH: the row type set by an if / else into a local. History: esc202: 88 -> 14: FeFindRowSprite now takes index in EAX (its body keeps `index*2 + 0xEC` as an int), FeRowSetNames declared (w, a, index) (R9: both sites set EBX, EAX, ECX), and `spr2 = 0; if (D4D) spr2 = ..; if (!spr2) {..} else E5B10` gives the game's arm order (the `||`/`&&` short-circuit, nested-if, goto and do-while forms all keep the E5B10 arm inline, 80); left: after SetRowType/FeRowSetText the game takes EAX first for the bank chain and g_fe_571A54 (ours ECX, EDX, EAX); esc195: 124 -> 88 with the FeRowNames/FeRowLabel wrappers (FeRowSetNames index now EBX, the label set-up is the game's); left: the FeFindRowSprite 0xE5B90 stand-in index ECX vs EAX and the spr2 branch layout (game `jne` to the E5B10 tail placed last); earlier: body/flow written from the disassembly; callees differ: 0xE79A0 index must be EBX (ours pushed, NONMATCHING FeRowSetNames), 0xE4340 spr=EBX (NONMATCHING FeRowSetLabel), and the 0xE5B90 stand-in takes index in ECX not EAX (tried __stdcall free fn, return from a global, index*2+0xec first use); 4 attempts)
f38e (14, nothing moved; 24 variants, build/agent_f38e/e6200*.py): ours is exactly one scratch turn ahead from the
bank chain on (game EAX, ECX, EDX then EAX for g_fe_571A54; ours ECX, EDX, EAX then ECX), every row before it
equal: the game's IL has one short-lived value fewer (or two more) in front. Not it: a named type / text / offset
/ strings / flag local, the type computed before `index`, `(c ? 3 : 0) + 1`, `c != 0 ? 4 : 1`, `!c ? 1 : 4`,
(bool) cast (all 14); spr2 through a RowSecondSprite inline, a ternary or if / else initialiser (14); `||` / `&&`
/ positive-test arm orders 80; `(c != 0) * 3 + 1` 32; an if-assigned type 28; SetRowType(m_138, ..) before the
index local 23.
The row-adding pass for the second front-end request word: a names row first when the session
has two players, then a row per set bit (type, text, sprite label, or the two-sprite variant).

`int type;`
i4x: an if / else, not `? :` in the call: the scratch rotation below follows it

esc682 (esc568 wrapper; tools/hubscan.py depth-2 culprit of WStrFormat 0x1B2FF0's EBX): the aligned Func_E6320
called FormatInt 0x589E0 directly.

h1j: the split bar's set-up as one helper. 0xE6320's second block ends with the bar's own colour copied onto
itself (`movaps xmm0,[eax+0x10]; movaps [eax+0x10],xmm0`), so the colour is a reference parameter.

## 0x000E6320 CB3PostEventComponent::Func_E6320

FUNCTION: 0x000e6320 ?Func_E6320@CB3PostEventComponent@@QAEXHHHH@Z (h8w MATCH: 52 -> 8 with the real SetPromptText in the driver, 8 -> 0 with the last block's accesses through the item; h6w 81 -> 52 with 0xE68F0's driver change. Before: h1j 160 -> 81: both bar blocks are one inlined SetSplitBar(spr, anchor, pivot, size, colour); the second block matches but for one load; left: the first block's 1.0 is XMM1 in the game (ours XMM0, FeAddChildRowK / literal / `one` forms the same), it loads the centre g_fe_571A14 late and stores invSize.y before the position temporaries. Before: w50e 160 (no change, insns 218 game / 220 ours): the first block is SetRowType's body with type 3, kind 4 (m_1c8 = 3 / 4, width g_fe_5719C8) but is NOT an inlined SetRowType: a forceinline SetRowType body expanded here (SetRowType itself stayed MATCH) hoists the centre `g_fe_571A14` to entry (`movss xmm4,[..]` before the pushes) where the game loads it after the sprite maths, 178; `float scale = one` as in SetRowType and `one` declared before item/layer: no change; left: `one` is XMM0 here and XMM1 in the game (zero XMM2, width XMM3, 30.0 XMM4, the grid divisor XMM5; ours width XMM4 / 30.0 XMM3), the game computes inv = one/width AFTER k and loads 0.5 between (ours inv first, 169 -> 160 w49al), the wrap block's sums (xmm numbering and the sz2/anchor2 stack slots); esc567 182 -> 169: the driver no longer escapes &g_hudGridBottom/&g_hudGridTop (tools/escprune.py); esc367 221 -> 182: `one` is the literal 1.0f again, not the opaque g_k3B168C[0] that esc240/esc242's ddc body brought in (scorebisect: 182 -> 262 at e92ec5c5); the 38.0f literal is neutral; was 262 after esc240's g_k3B168C[] change: esc255 `one` local for the first bar block; esc202: 251 -> 182 with SetRowType's bar set-up form in both bar blocks (the wrap block: sz2/anchor2 CVec2s first, label->pos.x - 30.0f literal); left: the 1.0 hoist lands in XMM0 (game XMM1) from the AddChild stores on, which renumbers the rest; prologue, AddChild inline, Alloc, SetPromptText call and convention match; XMM numbering and the sprite maths schedule differ like SetRowType 0xE3F20 (game hoists 1.0 into XMM1, 0 into XMM2, width XMM3, 30.0 XMM4 at entry; ours XMM0/XMM1) and our frame is 0x10 bigger (sub esp,0x34 vs 0x24); tried: item before layer (fixed prologue order), whole-vector copies of the bar pos/size before the wrap maths, plain per-field reads)
Adds a tally row (this=EAX, index=EDX): a centre node and a bar sprite of the default row width,
then the text (a plain string for a count of 1, else textB with the count formatted in) centred
at x=320 in a text sprite, and the bar resized to wrap that text (60 wider, 30 left of it).

The bar grows to the label's width plus 30 on each side; row y and height stay. (h8w 8 -> MATCH: every access
through the item, no sprite / label locals.)

## 0x000E66B0 CB3PostEventComponent::Func_E66B0

FUNCTION: 0x000e66b0 ?Func_E66B0@CB3PostEventComponent@@QAEXXZ
(esc257 MATCH: the third sum as one `n += count - used` statement per list, skipping 3; esc290: written
0 up to 5 so the code reads 5 down to 0 like the game; 5-first source reads the lists in reverse order, which
the address-masking harness still called a MATCH)
Adds a row for each non-zero tally count (this=ESI).

## 0x000E6780 Func_E6780

`comp->Func_E4BD0(firstRow, comp->m_138, 330.0f, krTotalRowY, colX);`
q33x: 0x38875C is crashstyle.cpp's krBreakerWidth

esc196: the same wrapper for the aligned E6CB0/E68F0 bodies -> Func_E46D0 (this copied to EBX in the game).

## 0x000E68F0 CB3PostEventComponent::Func_E68F0

FUNCTION: 0x000e68f0 ?Func_E68F0@CB3PostEventComponent@@QAEXHMM@Z (h8w MATCH: the driver links the real SetPromptText and MeasurePromptText; h6w 45 -> 6, 0 in the whole-program link (h4 snapshot): the driver escaped g_fe_571A14 / g_fe_5719C8, which the game reads once. Left in the harness only: one load of g_fe_571A14 two instructions early; ~50 driver forms tried. Before: h1j 75 -> 45: the bar position is one CVec2 expression after the invSize stores, and the text cursor is set after the count is read; left: the width / 30.0 loads, the item->m_00 store and the invSize stores come later in the game; tried: statement-order grids 45-96, the SetSplitBar helper 48-49. esc613 82 -> 75: the invSize
pointer stores after the pivot/anchor locals; kx before ky, plain invSize stores 82; a pos temp before invSize 98;
item->m_00 later 82 (slot 75); esc567 90 -> 82: the driver no longer escapes &g_hudGridBottom/&g_hudGridTop (tools/escprune.py); esc507 120 -> 103: g_fe_571A14 read at the
anchor, not into a `centre` local at the top (ours hoisted it into XMM3 across the calls; the game loads it at 0xE6A33);
left: item->m_00 store and the invSize stores scheduled later in the game (moving them in source: 112, 136); esc367 145 -> 120: FeAddChildRow's six stores are literal 1.0f, not the opaque g_k3B168C[0]; esc202: 166 -> 130 with SetRowType's new bar set-up form (sz first, literal 30, ky/kx, CVec2 operators); structure/stores/branches right (SetRowType(n,4,4) inlined + two signed-figure labels); the float constants are scheduled differently (game hoists 30.0/0.5/1.0 into XMM4/XMM1/XMM3 early, same unsolved SetRowType 0xE3F20 issue); IntToWStr stand-in dst goes to the stack here (aligned caller) not EAX, and FeRowSetLabel 0xE4340 (NONMATCHING callee) takes its string on the stack; tried: one attempt only, SetRowType body open-coded; esc347: esc242's imported body dropped the 38/19 factors of invSize (behaviour bug, fixed); 130 was measured with the old pushed-dst IntToWStr stand-in, the faithful dst=EAX one (esc242) gives 145 with this form (ddc's head + factors 152))
Adds the two-figure row at `n`: SetRowType(n, 4, 4) inlined (a centre node and a bar of the kind-4
width), then the two signed figures TeamCrashTally().m_numbers[1] and [0] as labels at offsets `b` and `a`.

`CVec2 sz(krRowFullWidth, krPromptIndent);`
esc202: SetRowType's bar set-up form (0xE3F20)

esc347: the game multiplies by 38 (0x399654) and 19 (0x3A5594) here (0xE6A09/0xE6A11); esc242's
imported body had dropped both factors (behaviour bug)

`CVec2 *invSize = &spr->invSize;`
esc610 slot form (0xE3F20)

`spr->pos = CVec2(krBarEndX, 0.0f) - CVec2(scale, 0.5f) * sz;`
h1j: as temporaries (75 -> 71)

`UTF16 *dst = text;`
h1j: after the count is read, and v negated first (71 -> 45)

## 0x000E6C40 CB3PostEventComponent::Func_E6C40

FUNCTION: 0x000e6c40 ?Func_E6C40@CB3PostEventComponent@@QAEXHHPAUCFeSpriteDef@@H@Z
esc195: spr (EBX, forwarded) arrives direct once E6CB0 calls this through FeRowSetup and the driver no longer
calls it from its aligned CallerA/AlignedHelper frames (the game's only caller is E6CB0).

esc195 (esc44 form): Func_E6CB0's body holds CVec4 copies (`and esp,-16`), and a direct call from it into
Func_E6C40 re-homes the EBX string param of E6C40 and FeRowSetLabel 0xE4340 on the stack (the pre-inlining
direct caller decides). Calling through this wrapper, which holds no aligned object, keeps spr=EBX.

## 0x000E6CB0 CB3PostEventComponent::Func_E6CB0

FUNCTION: 0x000e6cb0
(esc195 FeRowSetup wrapper: 31 -> 12; esc196: driver call moved from the AlignedHelper chain to HarnessEntry
(index EDX, ret 8: 12 -> 5; the FeRowCarItem wrapper in E7640 alone did not do it), then the SetPromptText
stand-in reads pos/pivot/colour so Func_E46D0 keeps v in XMM2 (the `xorps xmm2`): MATCH)
Sets item `index` of the row up: a/b stored per item, then type and text; a type-0xB item gets
two extra sprites and its two sprites 3 and 4 coloured.

## 0x000E6D40 FeRowRefreshItem

esc235 (esc44 form): E6F60 is an `and esp,-16` body; called directly from it, Func_E47B0 loses its third
register param (uv on the stack, ret 8). The game passes uv=EAX/index=ECX/this=EDX (ret 4). Both halves are
needed: this wrapper and the driver's ProviderE47B0 outside the AlignedHelper chain (42 -> 38 without it, 15 with).

## 0x000E6F60 CB3PostEventComponent::Func_E6F60

esc542 (esc500): Func_E7640 holds an aligned frame; a call written directly in it re-homes
FindNextCar's EBX cls onto the stack, a call written in an inline function does not (the game
passes cls in EBX).

## 0x000E7640 CB3PostEventComponent::Func_E7640

FUNCTION: 0x000e7640 ?Func_E7640@CB3PostEventComponent@@QAEXH@Z
h7w 75 -> MATCH: each row through the inlined FeGoalRow (start stored first, the two arrays indexed instead of
`Raw<int>(0x1a0 + idx * 4)`), one call per arm. Earlier notes: h1j 75: an EAX/ECX/EDX rotation, ours has one more temporary between `r` and `spr` in each arm; tried: array views, spr through Raw or a cast, r first 75, short index 106, no r local 150, no index local 191. esc623 104 -> 75: FindNextCarInl called in
each arm (the game's shared `push lim; call 0x158B10` is VC's tail merge of three calls: case 0/2 share `mov ecx,[esp+0x14];
push ecx`, case 1's push uses EDX so it stays in its arm); g_44D14C now in EDI as in the game; left: case 2/0 hold spr in
EDX and spill it between `push 4` and `push 0xa` (ours EAX, spill after), case 1's r in EDX and its own lim push; esc542 145 -> 104: switch with `default: mode = 0;` falling into `case 0:` gives the game's explicit 0 test (`sub ecx,0; je; dec; je; dec; jne`) 112; FindNextCar called through the `inline` FindNextCarInl (esc500: cls in EBX, conv SAME) 104; left: cases 0/1 push lim inside the arm and jump past case 2's push at the join (cross-jumping), case 1 keeps g_44D14C in EDI (ours EBX), idx/spr slots; tried: spr/idx declared first or at function scope (112-122); esc235: 205 -> 161: CONV_ALIGN16_OBJ() gives the game's `and esp,-16` frame (sub 0x18; 184) and an if (mode == 2) / else if (mode == 1) / else chain (161); left: the game's mode test is a switch-style chain with case 0 explicit (`sub ecx,0; je C0; dec ecx; je C1; dec ecx; jne C0`, case 2 block first, case 0 = default last) and each block's stores scheduled lim/m_138/req first with lim spilled to [esp+0x14]; tried: switch with `default: case 0:` / `case 0: default:` / 0,1,2 source order (all 184, MSVC reorders), separate identical default block (181), mode==0-first if chain (188), CONV_ALIGN16_OBJ in a static inline helper (deleted, 205); esc195: 263 -> 213 with spr=EBX for FeRowSetLabel (FeRowLabel wrapper, spr third); the frame/EBX-index notes below still stand; best score 213; earlier: the game has an `and esp,-16` EBP frame (entry-unaligned provider: its callees SetRowType/FeRowSetText/FeRowSetLabel/Func_E6CB0/FeRowRefreshItem all hold aligned frames) and keeps the index in EBX with the profile limit in [esp+0x14]; ours has no frame and uses EBP for the index; the control flow (mode 2 first, shared FindNextCar tail, two-row epilogue) and the callee argument sets are written from the disassembly, but five of the callees are this TU's own NONMATCHING bodies with other conventions (FeRowSetLabel spr on the stack); sv16_04: g_profile read once into `prof` at the top = the game's entry `mov eax,[g_profile]`, which moves mode to ECX (caller 0xE78B0 now MATCH); best score 263)
Adds the three "cars to unlock" rows of the summary for `mode` (0, 1 or 2): each one a slot with
its limit and request value, a text-and-label row of type 10, then the next car of that class
(and, when there is one, a second row for it).

esc542: a switch whose default stores `mode = 0` and falls into case 0: the game tests 0
explicitly (`sub ecx,0; je C0; dec; je C1; dec; jne C0`, case 2 laid out first); with
`case 0: default:` as one label VC drops the 0 test.

## 0x000E78B0 CB3PostEventComponent::Func_E78B0

esc202: the colour copy written in FeRowSetNames' own body (`colour.v = g_fe_4A3490.v`, an __m128 temporary;
CVec4::operator= gives `and esp,-16`, esc30) made the body aligned-class: a `push ecx` entry pad the game does
not have. The same copy in a call-free forceinline helper keeps the plain entry (R11: an aligned object inside
an inline helper that calls nothing does not count).

## 0x000E79A0 FeRowSetNames

FUNCTION: 0x000e79a0 ?FeRowSetNames@@YAXPAVCB3PostEventComponent@@HH@Z
esc202: MATCH (75 -> 16 -> 0): the second text-bank string is read whenever g_frontEndRequest.m_twoPlayers is set (the game tests
`first` only for the first FeRowSetText call), and the colour copy moved into FeCopyColour (no entry pad).
Sets item `index` up as a two-line entry: line 0 (slot 0, only when there are two) and line 1
(slot 1) take the racers' names, or the front-end's two strings.

## 0x000E7A70 CB3PostEventComponent::Func_E7A70

FUNCTION: 0x000e7a70 ?Func_E7A70@CB3PostEventComponent@@QAEXMH@Z (matched m35x 20 -> 0, 32 builds: the dead compare in the minus arm, see
there. Older: m31w 20 unchanged, 7 builds: sign and digits as a struct, a helper, an index, a typed slot 20; slot by reference 34. m20w 20 unchanged, 13 builds: index kept in the later arms 20-105, the character load in equal arms 119. m15w 20 unchanged, 30 builds: `if ((int)plus > index) plus++; else plus++;` 37, others 20-162. m13w 20 unchanged, 51 builds; new: `index` still read after the '+' store (`plus = index ? plus + 1 : plus + 1`) puts the '+' pointer in EAX as in the game, but then `gained` takes EDX and both heap copies and the character ECX, the game the reverse: 37. m10w 20 unchanged, 10 forms: volatile reads / stores and equal arms on the '+' pointer 20. m8w 20 unchanged, 12 forms: one variable for both characters with the border 13, others 20-128. m6x, not applied: a BLOCK_BORDER before
PostDigits 13, with `(short)index` too 11; left then: the '+' pointer in EBX, game EAX. i5x 20, not applied: the separator read through a `const UTF16 &` helper scores 13, but FormatMoney 0x63F50, FormatDistance 0x640B0 and 0x7C210 then stop matching in the whole-program link (g_thousandSep's address escapes); 173 more plus / separator forms none below 13; h1j 41 -> 20: the digits go to a separate `digits` pointer set to text + 1 inside the minus arm, which also makes the old short index copy unnecessary; left: the '+' block keeps its pointer in EAX in the game (`mov eax,[row]; mov dx,[plus]; mov [eax],dx; add eax,2`), ours in EBX + lea; tried: plus forms, sign or separator read into a local, a PutGained helper, a row-buffer helper, a slot pointer: all 20; `(short)index` at that one read 11, not kept (it adds a movsx the game does not have). Before: esc367 43 -> 41: `one` = the literal 1.0f, not g_k3B168C[0]; esc341 60 -> 43: frame and slots now match; the 1.0 is one `one` local read after the fabs and before the branch (the game's movss xmm1,[1.0] between comiss and jb, reused by the tick test; 60 -> 51 -> 43); left: our `short index_0` copy gives `movsx ebx` where the game has `mov ebx` (1 byte, shifts every jump), and the "+n" prefix store's registers; dropping the short copy or an int copy costs the frame (119-133: index stays in its param slot); unsigned short same 43; earlier: if/else with Clamp(), default+if with `>`, Min(Max()) nested, value reuse of the top int)
Row count-up: the displayed amount of item `index` is (m_1a0 - m_180) scaled by (1 - t) (all of it when t
is ~0); formats the gained part as "+n" into the item's second buffer (mode 1) and the remaining value
(money for modes 2 and 6) into the first, plays the tick cue while 0 < t < 1 and more than 1 was gained.
f42i (41, no change; 17 variants): the copy-free form (118) has the game's entry (`mov ebx,[esp+0x1c]`) but
another three-way home choice: game value EBP, text ESI (spilled around the cue call, whose `this` is ESI),
gained ECX + spill slot; copy-free: value ESI, gained EBP, text on the stack. The short copy is what tips ours
to the game's choice. Every int-width copy folds to the same 118 (unsigned / long / const int, `*(int *)&index`,
copy + `index = 0`, the body as a forceinline helper in either parameter order); copy-free with text or gained
declared first, a `raw` local, the clamp in one statement 118, `value -= gained` after the text load 127, a
`rest` local 112.

`UTF16 *digits = text;`
h1j: a second pointer for the digits, set in the sign arm (41 -> 20)

m35x, needed for the match: equal arms, no code. The dead compare keeps `index` in EBX beyond the '+' block (so the '+'
pointer takes EAX) and is one more use of `value` (so it takes EBP before `gained`): tools/regorder.py

## 0x000E8260 __declspec

FUNCTION: 0x000e8260 ?Func_E8260@CB3PostEventComponent@@QAEXH_N@Z
Moves the sprites of item `index` two layers up (`up`) or down: each is re-allocated on its new layer
as a copy and the old one is freed.
h7w: a COMDAT in the game (`inline`): its caller 0xE84E0 reloads every float after the call.

## 0x000E8420 CB3PostEventComponent::SwapRows

FUNCTION: 0x000e8420 ?SwapRows@CB3PostEventComponent@@QAEXHH@Z
Swaps rows `a` and `b`: their type bytes, the 8 bytes their target positions (m_08) point at, the whole
items, and the selection byte (+0x1FA) when it names one of them. esc30: the game's type-byte operands are
[a + this + 0x1c0] (index register as SIB base); only integer address arithmetic `a + (int)this` in a member
gives that order (a free FeRowSwap(w, a, b) with the same form, and `(char *)this + 0x1c0 + a`, give [this + a]).
m_08 is re-read for the second store (the first store may alias it).

## 0x000E84E0 CB3PostEventComponent::Func_E84E0

h7w 91 -> 49: Func_E8260 as a COMDAT (`inline __declspec(noinline)`: 77 -> 61), the clock read through the member at
each use (a `clock` pointer local: 58), prog pinned with CONV_STACK_ASM (CONV_EXPOSE: 61), the last clock store
after the +0x1F9 reset. Left: the game re-reads dt from its parameter slot at the first add and at the join
after the m_134 block, ours keeps it in XMM2/XMM0; dt exposed or pinned, a separate `t`, a `past` local: no change.
m38x: named, not literals: each name is one symbol more, and with 8 or more of them (8 to 22 tried) dt's register is loaded again BEHIND the
0.25 constant after Func_E8260, as in the game (rule 200); with fewer in front of it.
(q37x) They are names of the function: the game's file has none of them among its constants, and a function's name leaves none.
FUNCTION: 0x000e84e0 ?Func_E84E0@CB3PostEventComponent@@QAEXM@Z (m38x 45 -> 0, 70 builds: m18w's split reload after the first E8A70 call; the
two registers it exchanged came from the constant 1 (tools/regorder.py: its saving fell from 1 to 0, two arms each making it again), which the
doubled `m_134 != 1` test in the row loop repairs; then the names above. HISTORY: m31w 45 unchanged, 18 builds: 1 to 14 named constants on m18w's 7 form, with and without the link's literal pool: all 7. m22w 45 unchanged, 31 builds: never-run copies of the helpers in front change neither m18w's 7 form nor the 59 form. m20w 45 unchanged, 47 builds: arms that keep dt's reload below the xorps give the row pointers EBX. m18w 45 unchanged, 50 builds; not applied, 7: m13w's row-loop form with the clock sum left plain, and
`dt = *(MATCH_VOLATILE float *)&dt;` right after the first E8A70 call and in an else arm of the m_134 test. Left then: only dt's reload above the `xorps` after that call. Split on `(int)this > 0`
in two equal arms the reload stands below the xorps as in the game, but EBX and EBP change places in the three row loops (59; every condition on `this` the same, k / pointer forms 59-148). m13w 45 unchanged, 40 builds; not applied, 13: m10w's 16 form with the clock sum stored through a
volatile as well (`*(volatile float *)&m_13c = m_13c + *(volatile float *)&dt`); left there: that sum loads dt first, and dt's
reload after the first E8A70 call stands above the xorps. m10w 49 -> 45, 25 builds: dt itself takes `m_13c - horizon`
after a copy (`elapsed`) for the two tests on the old value: gives the game's `movaps xmm2,xmm0`. Not applied, 16: on top of that the
first sum with a volatile read of dt (`m_13c + dt`), and in the row loop, right after the E8260 call, a volatile read of dt into a local,
a BLOCK_BORDER, then i1 / i0, the local in the last ClampF. Left then: that first sum loads dt before m_13c (a volatile m_13c gives the
order but drops the two reloads of dt in the arms, 40), and dt's reload stands above the `xorps` after the first E8A70 call.
m9w, not applied, 28 (42 builds): m_13c and dt read volatile in one sum; `past` = a volatile read of dt in both arms of the m_134 test, set before `horizon` in the first with a BLOCK_BORDER between the two, and used for the `<= 1.0f` test and the clamp. Every store and reload is then in place; left: `past` in XMM2 from the start (the game loads XMM0 and copies it), the 1.0f loaded after the subtraction, 0.25f after dt. h8w 49, no change: 118 forms of the clock add, horizon and the prog block; ours keeps dt in XMM2 from the first add, the game adds it from the param slot and reloads it on both ways into the join; h1j 134 -> 91: prog is memory-homed in the game (CONV_EXPOSE) and has no initial 0; left: horizon re-read from its slot and dt from the param slot in the row loop, and at the join after the m_134 block; tried: horizon exposed 160-194, dt exposed 147, prog assigned straight from the clamp 164, a separate t / past / c per block: no change. f43b: read only (134): the game's frame is 0x1C for our 0x14 (two more float slots: the fcos results of the two blocks at +0x14 / +0x18 and the horizon at +0x10, ours shares them) and its first cosine block is laid out after the m_134 block; not a statement-order case; tried earlier: dt as t / separate t, nested
tail-call placement, volatile first clock store (kept), split 360 and pi/180 multiplies, function-scope c,
prog=0 init, volatile horizon (228), volatile dt param (242), no volatile clock store (235), dropping the unused
ClampF ct (223; the game keeps that clamp: 334 insns vs ours 319); suspect: the game keeps horizon in a stack
slot ([esp+0x10], stored 0 then g_fe_571A7C) and reuses the dt slot for ph, which we don't reproduce; best score 206)
NONMATCHING (esc413 177 -> 134): BEHAVIOUR FIX: dt becomes the state clock only inside the m_134 == 1 block (the
game's m_134 != 1 path reloads the ORIGINAL dt param slot at 0xE868E; ours assigned dt = clock on both paths); the
0x571A7C test is `g > dt` with the frac arm first; `!(0.0f > dt)` / `dt <= 1.0f` give the game's comiss operand
order; the loop's d0 is dt again (the game spills it to the dt slot [esp+0x2c]). Left: frame 0x14 vs 0x1c (the
game has an unused [esp+0xc] slot and keeps cu/prog at [esp+0x14] instead of the dt slot; ours holds dt in XMM2
from the first addss, the game re-reads [esp+0x2c] at the merge) and horizon cached in XMM6 inside the loop.
Per-frame update of the rows in the "swap" state (m_134 1 or 2): pulses the selected row, then fades the
rows in and slides the tail rows past each other (m_1c8[0x30..0x35] = the flag bytes at +0x1F8..+0x1FD).

matching (m18w): dt read back from its slot in two equal arms, so that the zero is made again in front of it (0xE8675 / 0xE8678)

`float elapsed = dt;`
m10w: dt itself takes the difference, as in the loop below

`CONV_STACK_ASM(prog);`
h1j: the game keeps prog in its own stack slot

matching (m38x): the same test in two arms, no instruction: one more use of the constant 1, which gives k and the walked
pointers EBX / EBP as in the game

The asm Lerp with only `a` through a pointer local and `b` named directly in the asm (esc380): the
game's second Lerp in 0xE8A70 spills a constant `a` (`mov [esp+0x18],a; mov esi,[esp+0x18]`) but
loads `b` as an immediate (`mov edi,b`); vec4.h's Lerp spills both, LerpDirect folds both.

## 0x000E8A70 CFeRowItem::Func_E8A70

FUNCTION: 0x000e8a70 ?Func_E8A70@CFeRowItem@@QAEXMH@Z
esc380/esc383: matches with (1) the out-of-line Lerp for the first one (0x340E0: vec4.h's LerpCall, the
noinline direct form with stack a/b and the result slot in EAX; esc380 had pinned vec4.h's Lerp instead)
and (2) LerpSpillA for the inlined second Lerp. Earlier: (esc337) `m_04->pos = CVec2(x + d, y + d)` for the adjacent temp and int copies;
(esc30) `this` in EBX directly: SetItemsOfType reached only from a provider, CONV_ALIGN_NEED makes this
function W. sv23_05 had changed the header itself to `mov edi, b`, which inlined the first Lerp too.
Highlights one row item for `value` (0..1): grows the backdrop, moves the marker and blends the colours.

## 0x000E8B70 CB3PostEventComponent::SetItemsOfType

FUNCTION: 0x000e8b70 ?SetItemsOfType@CB3PostEventComponent@@QAEXHMH@Z
esc30: matches with the item in EBX once 0xE8A70 is W (CONV_ALIGN_NEED there) and its only driver caller is a provider (the game's 0xE8BC0).
Applies a value to every item of a type.

esc696: the game's `push ecx` pad in the whole-program link: an 8-aligned object of its own (deleted).
Func_E8A70's CONV_ALIGN_NEED alone leaves this function NEED-only and its realign16 caller 0xE8BC0 did
not align for it there (the harness driver's provider hid that).

p570: harness-visible this costs SetItemsOfType 0xE8B70 its match (its diff starts at the entry: the game has an `and esp,-16`
frame and type in ECX, `sub ecx,0` switch; ours, with the draft's constant-type calls (0xB/9/10), is frameless with type in EAX);
tried: CONV_ALIGN16_OBJ in the draft, the driver's provider calling the draft instead of SetItemsOfType, neither.
esc75: promoted. With the harness stand-in in CB3PostEventComponent.stubs.cpp removed (the p570 test linked the draft
next to that stand-in, /FORCE kept the first), SetItemsOfType and the other 25 matches hold (26/58 both ways).
esc75 (RULES esc44/esc43_traffic): E8BC0's 16-aligned body would re-home the EBX item parameter of 0xE8A70 two
levels below (via SetItemsOfType) on the stack; the call into that subtree goes through a wrapper with no
aligned object, so the pre-inlining direct caller of SetItemsOfType holds none.

m28w (m20r's lead, rule 200): named constants, not literals: each name moves the pool constants' symbols and with them
the order of the reloads behind the calls. The number counts, 11 of them: in the whole-program link 11 to 14 names give 0,
9 give 40 and 0 to 8 give 18; in the harness (with g_k3A69BC defined as in the link) 10 and 11 give 0, 9 give 40, 12 give 12.
p8x: 8 names and three plain numbers (cue volume, cue end, cue pitch): with 11 names 12 since the colours, the phase and the
timer are parts of g_feFade; 8 or 9 names give 0 in the harness.
(q37x) They are names of the function: the game's file has none of them among its constants, and a function's name leaves none.

## 0x000E8BC0 CB3PostEventComponent::Func_E8BC0

FUNCTION: 0x000e8bc0 ?Func_E8BC0@CB3PostEventComponent@@QAEXH@Z (MATCH m28w 18 -> 0: the named constants above. Older: m22w 18 unchanged, 46 builds: one or four never-run ClampF in front put 0.4's load before the reload, but 0.0's comes along (28). m18w 18 unchanged, 7 builds: volatile re-reads of the three floats after the calls 18-130. m15w 18 unchanged, 11 builds: 0.4 from the pool object g_k3B16E8 at any of the six sites 24-157. m13w 18 unchanged, 8 builds: clamp helpers with the zero as a local inside 20-53, MinF / MaxF 83. l3x 53 -> 18, also in the link (the links that looked worse exported four globals by mistake): loop 3's fade arm sets `fade` again, as the other two fade arms do (715 insns as the game); a helper that returns the test gives 25. Left: three reload ties after calls (the game restores the spilled fb / h / s1 between the 0.4 / 1.0 constants and the 0.0, ours fb before 0.4 and h / s1 after 0.0). No effect on them: one variable for any set of fb / b2 / h / s1 / f, a zero variable at eleven places, copies, references, declarations apart from the assignment; older: l2x 53 unchanged: loop 3's fade arms and the `f2 > 0` test behind them in one helper that returns the test (`if (f > 0 && f < 1) { fade[0] = f; return true; } fade[0] = -1; return f > 0;`) keep all the branches (715 insns as the game) and give 25 here, but 138 -> 162 in the whole-program link (0.4 in XMM3, not XMM2, through the function), not kept; older: i7x 53 unchanged: f28a's second `fade = g_feRowFadeA` (18 here) is also worse in the whole-program link, 138 -> 156; h18w 53 unchanged: loop 3's fade test named as a bool and tested negated gives 24 here (both stores kept, the -1 arm first) but 138 -> 160 in the whole-program link, not kept; h11w 53 unchanged: inner switch case 8 before 7/9/10/11, as the game's jump-table arms; older: h8w 53, no change: 137 forms of the fade arm (`f2 <= 0 || f2 >= 1`, nested ifs, fade[0], a bool, int copies, a switch), of h's scale and of the last cue block; only one row is missing (the second `jbe` of the fade arm), the other rows are its displacements; MVP draft from the disassembly and the Ghidra pseudo-C, round 65; this=EAX, dt on
the stack, ret 4, `and esp,-16` frame; f33a 53 unchanged, 27 more forms of loop 3's fade arm, none moves it: the else
value read back (`A[0] = A[1]` / through fade: 56), `(float)-1` / double literal, the loop-2 idiom (`if (in) { lit = A;
A[0] = f2; } if (!lit) A[0] = -1;` with a second pointer 53, with fade itself and no early assignment 63, [1] stored in
the arms 83), the early [1] store only + fade assigned in both arms (63), `A[1] = -1` again in the in-range arm (52: the
branches are the game's but VC keeps the second [1] store, 8 bytes more), inverted / do-while-break forms, a predicate
helper (expression, if/return, nested), value / store helpers, bool locals, a ternary store: all 53. What the arm needs
is a SECOND statement that VC removes later; only the fade re-assignment does that so far. The three reload ties: the
game restores the spilled local (fb / h / s1) after the non-zero constants and before the zero in all three, ours
before the 0.4 constant at +0x30B and after the zero at the other two; no source lever found. f28a found 53 -> 18 (715 insns as the game) with a redundant second `fade =
g_feRowFadeA` inside loop 3's in-range arm (as loop 2's arm); not kept (a redundant assignment that only places a
store: implausible source), so 53 stands. With it VC keeps `jbe; jbe; store f2; jmp; store -1`; without it the f2 store is hoisted above the second test in every
form of the test: 3-way chain, nested ifs, helpers, `*fade`: all 53; the assignment in the else arm 50, in both 61).
Left 18: three restore-order ties after calls (the game restores the stack value fb / h / s1 into XMM0 just before the
`xorps xmm1,xmm1` zero and after the 0.4 constant; ours restores fb first at +0x30B and the zero before h / s1 at +0x8xx).
No change (18): fb / h declared at function level, s1 reusing h, the busy test nested, renaming fb / h / s1 / cursor
(the order does not follow identifiers); worse: fb before f (28), `cursor += 0.4f` first (56), the busy store before
the cue (23), `!(h > 0.03f)` (45), `s2 == 0 && s1 > 0` (39). tools/xmmclobber.py: no callee pair differs.
f27a: 118 -> 53: loop 2 walks the rows by a position-slot pointer declared first in
the body with prev stepped back from it (the game's walker at +0x14 and `add edx,-8`; any form that names the row itself,
`&m_items[i]` or an item local, anchors the walker on the row: 94), loop 3 with an item local first in the body (the two
walkers' slots and lea order), `fade = g_feRowFadeA; fade[1] = -1.0f;` there, `colour.w = outB` above the next-car row
look-up, the end flag written to the field and tested from it (the game's `test al,al`). Left 53: loop 3's fade arm (the game
`jbe; jbe; store f2; jmp; store -1`, ours stores f2 before the second test; tried f27a: through fade in either or both arms,
negated forms, a ternary local, a bool for `f2 > 0`, the product recomputed, f for f2: 53..66) and three reload-order ties
after calls (a stack reload against the 0.0 / constant loads at +0x30B, +0x8xx; tried: s1 sharing h, a pulse local for
`h *= k`, the cursor add first, `a > 0 && b == 0`: no change / 76).
f26a: 387 -> 118 (714 insns, game 715): loop 1 reads m_1c8[i] at each use (no `type`
local: VC then walks a pointer and rebuilds i like the game), one function-level `float f` for every clamp * k product (the
game's single slot [esp+0x18]; four locals took four spill slots and shifted the rest), the first product reads g_fe_5719CC
itself, the next-car row looked up after Func_E7C40 off the field with `fade` declared above the call, the node alpha through
a declare-then-assign CVec4 copy of the re-read node, f before `cursor += 0.4f`, prev before prevType, loop 3's fade first,
the last `cursor += 0.25f` above the node writes. Left: loop 2's item walker sits on the m_08 field in the game (prev =
walker - 8) and on the item base here (`&m_items[i].m_08 - 8` compiles the same), loop 3's fade arm (`jbe; jbe; store;
jmp; store -1`, ours stores f2 before the second test; a ternary and a `lead` local are no better), `done` is a bool in AL
in the game (bool costs 3 here), three scheduling ties. w11d: 1243 -> 405 (700 insns, game 715), frame 0x84 = game. Levers: Cos() asm helper
(not (float)cos), PostEventCue1421D0 was infinitely recursive (behaviour fix), one shared `Pair p` for every item-position
copy (two Pair locals took a second slot: frame 0x94 and score 647 -> 422 with one), the arms in the game's physical order
(phase > 4 first, m_134 == 6 first, cursor >= clock first, `if (body) .. else prev = 0` with the skip around the work as
`if (body || prev)`), f0 = clamp * k before the lerps, fb = b * k hoisted, MaxF(g_k3A69BC, s) for the 0.05 floor; left: the
game walks m_1c8 / the items with pointers and rebuilds i (loop 1 keeps an index here), its loop-carried slots sit in another
order (f 0x18, k 0x1c, prev 0x20 vs ours k 0x18, prev 0x1c), prev is `item ptr - 8`, the node colour copy is a movaps
round trip through the frame slot (`colour.v = node->colour.v; colour.w = scale; ..` gave it but grew the frame to 0x94: 644))
Per-frame update of the summary rows (states 5/6): phases 2..4 re-colour the camera target; phase 5 runs the
reveal clock m_13c: each row slides in 0.4 s after the previous one (swoosh cue), its value counts up, the
coloured rows (types 5/10/11) pulse; the "next car" row (+0x1FE) grows in last. When the clock passes the
end, +0x204 is set (the screen's A then leaves) and the clock restarts for the idle pulse of type-11 rows.

One reveal fraction for the whole function: the game keeps every `clamp * k` (here, per row in both row
loops, the totals) in ONE frame slot [esp+0x18], so they are one variable (f26a: 227 -> 176)
(the first product reads the global again: the game loads it once into XMM4 and copies it to k's XMM7)

The game walks the rows by their position slot (+0x14 + i * 0x24) and steps back to the row for
`prev` (`add edx,-8` at +0x58A); an item pointer here anchors the walker on the row itself (f27a)

f6c: the degrees-to-radians multiply as its own statement (RULES f5): 405 -> 395,
and 395 -> 387 with the same form at the g_feRowFadeB site below

the row is looked up after the call, off the field again (the game re-reads +0x1FE here; f26a)

the alpha goes in through a whole-colour copy of the node re-read from the item (the game's movaps
round trip through the frame slot); declare-then-assign keeps the copy a movaps (f26a)

## 0x000E9900 CB3PostEventComponent::Slot0

`list->used = block->next ? block->next : 0;`
i4w: the null test sets the ECX / EDX order of the push

## 0x000E99A0 CB3PostEventComponent::Release

FUNCTION: 0x000e99a0
MATCH i5x: i4w's null test in FeFreeRootNode. Older notes (h18w 11 -> 4: the raised-icon test named as a bool and tested negated lays the arms out as the game; left: the root free's push tie only. w50e 11 (no change; rows: the root free's tail has EDX/ECX for the heap temporaries swapped, the same 4 rows as CB3SatNavComponent::Release 0xD9860 after its fixes; the (type == 0 && (j == 2 || j == 4)) arms lie the other way round: game `add ecx,2` block first, `add ecx,3` second; the byte-offset form (FreeSpriteAtOffset) does not apply here: no two frees of one layer follow each other in a loop body) older w21d (twin 0xB69E0 FreeRows has no free-list tail or +2/+3 select: nothing to port): the arm layout is not source-controlled in the forms tried: negated condition `type != 0 || (j != 2 && j != 4)` with +2 then (11), ternary (11), `l = l1 + 1; if (..) l = l1 + 2` (31), nested negated (32); the root-free ECX/EDX tail tie (esc563) is still there, so no MATCH possible without that; w2b 50 -> 11:`int l1 = layer + 1;` before the loop, used by the first free and as l1 + 1 / l1 + 2 for the inner layers (the game keeps (layer+1)<<4 unfolded because the sum is shared); left: the inner `if (type == 0 && (j == 2 || j == 4))` arms are laid out +3 first, the game +2 first (every condition form tried gives the same layout or worse: prein 31, chain 38, while(j != 5) 14), and the root free's edx/ecx names; was: body/frame/spill slots match; differs only in the first sprite free: game computes (layer+1)<<4 then +4 (lea ecx,[edi+1]; shl) where ours folds +0x14 into the displacement, and the order of the two loop-init spills/reloads (i, p); tried: pointer-walk p[-3..5] (the inner pointer walk with do/while gave 350 -> 98 differing lines), short layer, layer1 local, (short)(m_layer+1), per-item struct fields, decl order of i/p)
Widget slot 1: hands every item's sprite blocks (and the root node) back to their heaps.

`int l1 = layer + 1;`
w2b: shared by the first free and the +2/+3 layers (game keeps (layer+1)<<4 unfolded)

`bool raised = type == 0 && (j == 2 || j == 4);`
h18w: named and tested negated (11 -> 4)

## 0x000E9C50 Func_E9C50

FUNCTION: 0x000e9c50 ?Func_E9C50@@YGXPAVCB3PostEventComponent@@@Z (k1x 8 -> MATCH: the column counter is a member of a {row, column} pair; VC does not strength-reduce an index built from a struct member, so row / tag index / column stay three values and no volatile is needed. History: esc581 18 -> 8: the inner bound written `j - 1 < 1` (permuter --gen mix) gives the game's row tail (i, k, m_138 loaded, then inc/add/cmp, i stored before k); left: that compare's own `lea ecx,[edi-1]; cmp ecx,1` (game `cmp edi,2`); every canonical bound (`<= 1` 22, `!= 2` 21, `2 > j`, do-while, pre-increment 18, unsigned 21, short/char 94-98) and tail forms (`k += 2`, `++i < n`, comma, `ni` local 17-18) tried, second permuter 500 s: 8. Earlier: loop homes: the game keeps the row IV `i` and a separate tag-index IV (0xEC, += 2) in stack slots with w in EBP and recomputes the tag pointer as lea [w+(k+j)*2] per column; ours strength-reduces the tag pointer (lea edi,[w+0x1d8], add 2) and keeps i in EBP, w reloaded into ECX; bit8 in BL, the call set-up and slot select match; tried: separate k IV, int-cast address form, &array[k+j] form. esc311 33 -> 18: `bit` as unsigned char (the game's `and bl,1` / `test bl,bl`; int gave ESI) and a plain `i++; k = k + 2; } while (i < w->m_138)` tail; left: the tail order (game loads i, k, m_138, then inc/add, cmp, stores i then k; ours does k first: an artefact of the volatile k); tried: i volatile too (56/66), a `more` flag (20), nk before i++ (20); non-volatile k is 113)
f38e (8, source unchanged; 41 variants, build/agent_f38e/e9c50*.py): the game's k behaves as an ADDRESS-EXPOSED
local, not a volatile one. With a plain `int k` plus CONV_EXPOSE(k), `j < 2` and `i++; k += 2;` the frame, the
spilled i in the parameter slot, the per-column reload of k and the row tail's load / store order are all the
game's without the `j - 1 < 1` trick (19); left there: ours folds the first tag read (`lea ecx,[edi+eax];
mov ax,[ebp+ecx*2]; lea esi,[ebp+ecx*2]`) where the game makes the pointer first (`add eax,edi; lea esi,
[ebp+eax*2]; mov ax,[esi]`); (k + j) / k + j / &tags[k + j] / t local / tag += j / tag at function scope / a
RowTag inline: all 19; a `short v = *tag` local 54. Without exposure k is strength-reduced into one tag pointer
that runs across both loops (113: `int t = i * 2 + 0xEC`, tags[i][j] views, row pointer 81); k as the SECOND
member of a two-int struct or `int k[2]` gives the game's frame and tail but one load of k per row (35, inline
members / by-pointer helpers the same); as the first or only member it is a plain scalar again (113). The
volatile form stayed because it scored lower.
Re-lays out the value text of every RACE RESULTS row that has none yet (tag word without 0x400):
FeFindRowSprite fills the tag (back to 0x400 once the row has a text), then FeRowUpdateText draws it.

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
