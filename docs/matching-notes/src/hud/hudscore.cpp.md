# Matching notes: src/hud/hudscore.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "cg1/twodtext.h"`
esc176: DrawRectsRef / Vec2 (StrikeScoreDraw's ring draws)

`const float krSlotInSeconds = krSlotSwapSeconds + krRankDelay;`
0x0054FC30 3.87 (q28x: the compiler loads the second term first, 0x267C00)

esc613: parent, pos and size block-relative, then the advance (esc612 form), colour off the new n

## 0x00056DB0 CB3HUDScore::Prepare

FUNCTION: 0x00056db0 ?Prepare@CB3HUDScore@@QAE_NHHHH@Z (MATCH m9h 3 -> 0, 70 forms: the cleared pair set up before the root, and an
equal-arm store of m_130 on `(short)(int)r == pool`. History: m6c 3 unchanged, 50 forms 3-54: `pool ? zero : 0` gives a fresh xor (5), but in EAX with the pool in AX. h17d 3 unchanged, 14 more forms of the cleared pair. h15d 3 unchanged, 24 forms (memset local elsewhere, SetRef / ClearRef helpers, whole-struct copy, store orders): the zero register stays EAX, the game's is EDX. h13d 18 -> 3: the root through a slot, the pool
id read before the first pair, the second pair copied from a memset pair (the game's fresh `xor edx,edx`: only a
memset local escapes the EBX zero). Left: that zero is in EAX, the game's in EDX. Tried h13d: ~100 forms (memset
straight into the members 13-16 with a `lea`, value-initialised structs 13-17, every order of the tail stores >= 3).
Older: esc626 36 -> 20: the tail int stores m_c0/m_c4/m_138/m_13c through slots (they had sunk below `pop edi`); left: the m_poolId load before the c0 store, the game's fresh `xor edx,edx` for m_138/m_13c; tried: `*p13c = *p138 = 0` with plain c0 (worse), an id local read first (22); f7b: m_c0/m_c4 and m_138/m_13c are two (int, short) pairs with the same shape and the game writes the second pair from one fresh zero (`xor edx,edx; mov [138],edx; mov [13c],dx`); every form folds the zero into EBX: a short / bool / int zero local, `*p13c = (short)(*p138 = 0)`, `*p13c = (short)*p138` (20), `Set(v, pool)` / `Clear(v)` helpers on pointers (36) or on a struct view (22), four AssignRef stores (20, same as the slots), without the slots 36; esc613 162 -> 36: StrikeAddChild in the
esc612 form (`if (!block) block = 0;`, parent/pos/size block-relative with size through CVec2*, block++, colour)
148, `(mask & 1) == 1` (the game's dec/neg/sbb/inc) 132, m_progress = &m_racer->progress read back 71 (the
player/mask home swap below went with it), m_total/m_slot[0]/m_slot[1] in the game's store order 69, the reset's
size through CVec2* 48, GetLapCount() called into a local before the pointToPoint test 36. Left: m_root loaded
early (before the 0x110 store; root local 36), the tail m_138/m_13c from a fresh `xor edx,edx` with the ebx zero
stores sinking below `pop edi` (chained `m_138 = m_13c = 0` 35, int local 36); older: structure/stores match; ESI/EDI/EBX homes swapped: the game homes player=EBX (loaded first from [ebp+8]) and mask=EDI, ours player=EDI, mask=EBX, so ~137 lines differ by register; the 3rd-declared param always goes to the stack; tried: 4 declaration orders, p/m copy locals, racer local; the ps2 name is CB3HUDScore::Prepare(int player, EHUDAlign anchor, int flags, int mask))

`int laps = g_game.current->GetLapCount();`
esc613: the game calls it before the pointToPoint test

`CBarSlotRef none;`
h13d: the second pair is copied from a cleared one (a zero of its own)

`CHudSprite **root = &m_root;`
h13d: through a slot, so it is loaded after the zero stores (18 -> 10)

`CVec2 *rs = &r->size;`
esc613: the esc612 size pointer (pos zeros first, as the game)

`int *c0 = &m_c0;`
esc626: slots on c0/c4/138/13c keep them above `pop edi` (36 -> 20)

Matching (m9h): both arms are the same and no instruction is left. The compare keeps `r` (EAX) and `pool` (CX) alive
up to here, so the zero of the second pair gets EDX.

CRaceProgress::LapDistance (0x194380) expanded (i4p: the whole body, although its last line is dead at the caller).

## 0x00057040 StepBarWidget

esc447: only CScoreCombo::Post (x2) and Max are called out of line here (plus LapDistance, never inline):
inline_depth(0) around those three statements only; a function-wide depth(0) also left RingAt, BarText,
PField, RaceLength and LapProgress as calls the game does not make.
w48h (1029, no change): the zero's home is a ranking effect, not the flags' type. All ten flags as `int` also leave the zero in
ESI (1136, dword stores of ESI); a chain `a = b = .. = false` (1029) folds to the same immediates. w16a's toy T05/T07
(byte zero stores across calls) give `xor ebx,ebx` + `mov [..], bl`, so the game's zero web is byte-restricted at allocation
time (EBX, though ESI/EDI are free over +1D..+D1) and ours is not: the byte stores here sit in one call-free block and are
immediates before the allocator sees them. LapDistance / LapFraction still show UNRES-style DIFF(regs) (ours EDX / EAX, game
ECX: see t10 / esc356 below, both measured no score change).
w49x (1006, unchanged; re-tested on the faithful LapDistance/LapFraction stand-ins, both conv lines SAME now, 6/8 kept):
the zero is still in ESI (EBX in the game), the skeleton diff is 141 of 958 as before. Tried and reverted: (1) the first
racer loop through `CRacer *r` (`r->progress.numLaps`, `r->progress.LapDistance()`) = the game's `[eax+0x1394]` with
`lea ecx,[eax+0x10d0]` after the numLaps load, 949 -> 959 insns, but the zero then moves to EDI: 1017; (2) the same for the
two ring loops (`prog != &r->progress`): 1068; (3) RingAt's sum written `2DC + (2E0+1)*lap`: identical code (VC
canonicalises the operand order). The game re-reads 2E0 and `lap` for the first RingAt (`inc; imul [esi+0x14]`) while
keeping 2DC in ECX; ours CSEs the whole `end` into EBP. Zero web ranking: game = [0x73A188] ESI, [0x73A184] EDI, zero EBX,
g_language EBP; ours = zero ESI, then EDI / EBX / EBP.
FUNCTION: 0x00057040 ?StepBarWidget@@YGXPAVCB3HUDScore@@M@Z
k3c 272 -> MATCH: the first loop computes RaceLength in each arm of the point-to-point test, as the kind 2 loop does. The compiler
joins the two copies again, but their uses are counted twice, so the two race globals are coloured before the zero
(ESI, EDI; the zero EBX) and the unit factor is applied in place (272 -> 2); `entry` declared before `fresh` (2 -> 0).
History (what follows describes older drafts): i7p 304 -> 272, ~230 forms: from 0x571F0 to the end only jump
distances differ now, everything left is in the first 0x190 bytes. (1) The zero: the game has i and the constant 0 in one register, EBX,
so the flags are `mov [..],bl`; ours has them in ESI. A dword zero store inside the first loop (before or after its call) gives EBX and
all eleven bl stores, two extra ones behind the loop give ECX / cl, so the game's source has more dword zero stores in reach; byte or
float zeros, compares with 0, `(bool)i`, exposed flags, one `i` for all loops do not. (2) `movaps` copy of `left` before the unit factor.
i4p 429 -> 304: LapDistance's whole body expanded in the kind 2 loop,
one sound call per case 10-12, distance and units as inlines (~1,500 forms). h18d 564 -> 429: one loop variable for the whole function, the flags in the order the game clears
them, the distance built in one variable, distMsg set before the text is formatted, the second test of diff (~430 forms). Left: the zero in ESI (game EBX, ESI saved after it),
the kind 2 loop walks racers[] through the gap pointer in the game. h11d 1006 -> 564; an unused `int i = 0;` before the ring loops gives 524: not kept)
h11d: BarWindow tests the CBarEntry (+0x88), the combo is re-read from widget->m_progress at each Post, the messages are one
straight else-if chain with the lap message first, the per-racer tests each repeat `!finished`, g_frameTime escapes in the
harness. Left: the zero register (game EBX, ours ESI) and what follows from it. REVIEW: the two identical FormatIntUnit arms
stand for the game's dead `cmp eax,1` (singular and plural text ids are both 0x89F); bonusText is unset until bonusMsg.
w46a (1029, no change; skeleton diff 127 of 958, so what is left is registers and slots): the game keeps ONE zero in
EBX for dword AND byte stores (`xor ebx,ebx`; `mov [esp+0x38],bl` before the early return, ten flag byte stores `bl`),
ours keeps it in ESI and writes every byte flag as `mov byte ptr [..], 0` (an ESI zero has no byte form: the web was
not constrained to a byte register). Tried: `countdown = false` at its declaration (the game stores [esp+0x2b] at entry;
1066), the flags as `char` (1033), neither moved the zero to EBX. The game's first RingAt re-multiplies
`(e0+1)*lap` after `idx` while keeping 0x2DC in ECX: EBX holds the zero, so idx is rematerialised (a consequence of
the zero's home, not of the source).
First transcription from the disassembly + Ghidra pseudo-C, one harness run (957 differing lines, frame 0x114
vs the game's 0x11c; the game keeps `widget` on the stack, ours loads it into EBP). Guesses to check: the
value passed to FormatInt for the ordinal message (0x575d5), the type-4 branch order, the
text indexes (strings[] = byte offset / 4). Not tried: flag-variable merging, goto-based layouts.
Per-frame state step of the bar widget (the message line under the race HUD): picks the message of the
frame (gap to the next rival, split, ordinal lap, boost low, bonus, distance, countdown) and shows it.

`if (!r->progress.finished && krGapBehindLimit < *gap)`
(q38x) 0x00389854 by name: final-link.md "q37x"

`case 10:`
i4p: one copy per case gives the game's jump table without a byte index table

CFeTexDict::Alloc 0x1C6850 a second time, with the layer as the first parameter (m9h). ShowBarEntry loads and pushes the
parent before it sets up the layer, most other callers the other way round, and one declaration can't give both. The two
bodies compile to the same code, so the linker's /OPT:ICF folds them into the one function at 0x1C6850.

w49n: built field by field at run time (the game writes the floats from its pool, then g_graphicsManager.m_font and the shorts)

## 0x00057FA0 ShowBarEntry

FUNCTION: 0x00057FA0 ?ShowBarEntry@@YGXPBGPAUCBarEntry@@PAVCB3HUDScore@@HM_N@Z (MATCH m9h 150 -> 0: AllocNode(layer, parent), a second body of
CFeTexDict::Alloc with the other parameter order (above); /OPT:ICF folds the two. History: i5p 159 -> 150: temporaries for the prompts' pos / pivot, the second length tests its first
character before the loop, the colours constructed. h14d 152 -> 159 = the whole-program link's score: the driver now links the real SetPromptText (hudscore.prompt.cpp; the stand-in never read pos / pivot / colour). ~2,400 forms: 125 at best with the game's `ret 0x10`; the 72-75 forms are false, they push `text` (ret 0x14) or give frame 0x38 for the game's 0x48. h7d 161 -> 152: the run-out test is `slide < 0`
with the free first. No gain: temporaries for pos / pivot, a sprite local, box constructor forms (~230 variants), the real
SetPromptText (159) or SetupTextBox body. h5h: no gain. The 161 is flattered: SetPromptText's
stand-in in hudscore.show.cpp never uses pos / pivot / colour, so LTCG drops them and the case 9-12 pushes with them;
using them scores 173. SetText / SetPromptText orders: 158 at best. Older: w49n 245 -> 168: SBarBoxParams has a (__forceinline) constructor so the box is built at run time under the guard bit like the game (was an aggregate with the floats in static data), the SetupTextBox stand-in clobbers XMM0-5 only (xmm7 zero survives, as the game), the buf length loop walks a pointer (`while (*c) { c++; n++; }`, the game's second strlen; the first stays indexed), pos/pivot are written inside each case-24 arm, case 1 copies LerpCall's result through a temp (`colour = LerpCall(..)`, frame 0x48); left: the s_box ctor's schedule (guard or/store, font load order), case 1's colour copies come after the pushes in ours, the else arm's pos/pivot stores sit after all pushes in ours, EAX/EDX vs ECX/EDX homes; older note, esc550: the function-wide inline_depth(0) removed (LerpCall is noinline already, no wrapper needed) and `colour2 = g_hudManager.colourHi`: identical code, 274; structure, calls, switch targets and the stack/EAX arguments agree; differs in register homes (game: entry=EBX direct and never saved, text copied EAX->ESI, sprite cached in ESI per case, xmm7 kept as zero; ours: text=EBX, entry=ESI, zero in xmm0) and frame 0x48 vs 0x38; tried: member vs __stdcall free function, parameter order (e,text)/(text,e), per-case sprite locals, 0.0f <= slide vs slide >= 0; esc437 339 -> 293: inline_depth(0) had kept the SBarBoxParams ctor and CVec4::operator= as calls: aggregate-initialised static s_box, one sprite pointer for the 8 stores, `colour2.v = ...v`; esc439 293 -> 274: the SetText DIFF(regs+ret) was the __forceinline CHudSprite::SetText view kept out of line by inline_depth(0) (a this=ECX ret 0x24 wrapper), now ((CFeSprite *)..)->SetText; tried: case 1 `colour.v = LerpCall(..).v` (the game copies the result from [eax] into its own slot: frame 0x48 = the game's, but 278), also with colour2 declared first (278); left: conv DIFF(regs) e=ESI vs EBX; f13c (read only, 245 today, conv lines all SAME): leads from the diff: (a) the game is 15 instructions longer: in the text-box case it WRITES the box parameters at 0x754C48..0x754C60 at run time (`movss [0x754c48],xmm0; [0x754c4c]; 0.x -> [0x754c50]; [0x754c54]; mov [0x754c60],ecx`), so s_box is not an aggregate-initialised static there but a global filled by assignments; (b) it keeps a zero in XMM7 from 0x58029 across FormatTitleText 0x5A920 / SetPromptText 0x5AA60 / SetupTextBox 0x1C2790 and re-zeroes it only after SetText 0xF68E0, so those stand-ins must leave XMM6/XMM7 alone (tools/xmmclobber.py: SetupTextBox stand-in MORE = clobbers ALL, the game's writes XMM0-5 only); (c) case 1 copies LerpCall's result from [eax] into its own slot before colour2)
Sets up or refreshes one text bar: formats the string into the entry, allocates its text sprite
from the owner's player view, lays the text out by `type` and then (once the sprite exists)
places the gauge, restarting the slide time when `fresh` and otherwise running it down; when it
has run out the sprite is freed.

`CHudSprite *sp = (CHudSprite *)e->sprite;`
esc437: loaded once, 8 stores through it (game)

`CVec4 colour(LerpCall(g_hudManager.colourLo, g_hudManager.colourHi, 0.25f).v);`
w49n: temp + copy, as the game (frame 0x48)

esc439: CFeSprite::SetText directly; under inline_depth(0) the __forceinline CHudSprite::SetText
view stays an out-of-line wrapper (this=ECX, ret 0x24: the conv DIFF esc437 saw)

`spr->SetPromptText(g_graphicsManager.m_font, &CVec2(0.0f, 0.0f), &CVec2(0.5f, 0.0f), &g_hudManager.barColour, 4, 2, 0, 32.0f, g_barTitleBuf, 0, krBarFitWidth);`
esc208: push 0x42000000 (was 128.0f)

`spr->SetPromptText(g_graphicsManager.m_font, &CVec2(0.0f, 0.0f), &CVec2(0.5f, 0.0f), &g_hudManager.barColour, 1, 2, 0, 32.0f, g_barTitleBuf, 0, krBarFitWidth);`
esc208: push 0x42000000 (was 128.0f)

w49n: the box parameters are a function-local static with a constructor, built on first use
(the guard bit at 0x754C60); the game writes pos/pivot after it, per arm

## 0x000585B0 CB3HUDScore::Refresh

FUNCTION: 0x000585b0 ?Refresh@CB3HUDScore@@QAEXM@Z
f16b 38 -> MATCH: the counter's first block uses three named locals. `int shown = m_108;` read BEFORE the m_10c
statement (the game loads m_total into EDX and m_108 into ECX before the subtract: 38 -> 19), `int target =
m_10c;` read after the m_108 store and before Min (the game reloads it after the store: 4) and `int step =
(m_10c - shown) / 20;` as its own statement (the quotient's sign fix lands in EAX, not ECX: MATCH).
Notes from the rounds before (f12b 108 -> 38: the bar's u (inv * 38)
and v (inv * 19) are named products that are then scaled by the size ratio, u first (the game keeps 27/190 in
XMM2 and multiplies last; `inv * 19.0f * aspect` let VC fold inv * aspect first); the bar's anchor is a named
CVec2 declared before inv; the text buffer is named as m_padE8 at both uses, no `text` local (the game copies
EDI to EAX for FormatInt's cursor). Left: only the first block (m_total into EDX before the subtract, m_10c
reloaded after the m_108 store for Min). esc521 185 -> 157: each SetText's pivot/pos
and each colour CVec4 in its own { } block (frame 0x4c -> the game's 0x2c, esc507), size declared before inv
and the bar's u/v scaled by size.y / size.x, g_textBank escaped in the driver (esc506: the game loads it after
the pushes; also 0x57040 1582 -> 1568); left: m_total loaded into EDX before the subtract, m_10c reloaded after
the m_108 store for Min, the first SetText's push/store order, the u/v ratio held in XMM2 (ours folds it into
the products), FormatInt's `add eax,2`; tried: `m_108 += Max(..)` (same), an `aspect` local (same).
esc429 252 -> 185: hudscore.standins.cpp's SetText now has the game's convention (this + 7 on the stack, text=EAX, pivot=ECX, ret 0x20; was this=EBX, ret 0x1c: conv DIFF -> SAME), no other change; the frame grew to 0x4c (both SetText calls' pivot/pos get own slots, the game's share [esp+0x28..0x44]); function-scope pivot/pos assigned per call scored 285 (reverted). Older note: frame 0x2c and the bar's pivot/off/size slots now match the game (esc51: the bar is placed with the inline CHudSprite::Place, whose by-reference arguments keep their own slots; was 0x1c); left: m_total is loaded into EDX before the subtract, the Max/Min calls take different registers, and the bar's inverse-width maths is scheduled differently; tried: view per call vs hoisted, shared pivot/pos locals, total local)

`CVec2 size(krRankBarSizeX, krSafeMarginHeight);`
(q37x) 0x003897A8 by name: final-link.md "q37x"

## 0x00058A40 FormatIntUnit

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
