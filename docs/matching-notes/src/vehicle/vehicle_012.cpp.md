# Matching notes: src/vehicle/vehicle_012.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The game calls CVec4::Length (0x13C10) out of line here; a wrapper keeps it a call. `inline` makes it
a COMDAT like the real out-of-line copy, so the caller assumes the full clobber set (R8, esc174).

## 0x0018EA50 DrawResultTags

esc524: DrawTagSprite now takes pos in EDX as the game (conv SAME): 208 -> 203, no source change here; the
DrawTagSprite remarks at the end of the note below are history.
FUNCTION: 0x0018ea50 (h5v 120 -> MATCH: the rank test as two `rank--` statements, 120 -> 10; n read before camPos,
10 -> 4; the car through `idx`, not order[s] again, 4 -> 0. History: w49ae 203 -> 130: `CVec4 pos = car->m_matrix->row[3];` (copy-initialised) instead of `CVec4 pos; pos = ...`: the declared-then-assigned CVec4 copy is ONE movaps pair, the copy-initialised one is the game's four dword moves (add ecx,0x30; mov edx,[ecx]..); one shared `int i` for the order fill and the s loop changes nothing (VC splits the webs); left: the rank loop (game: rank in EBX, n and n - 3 re-read from the slot each iteration; ours: n - 3 hoisted into EBX, rank a `dec dword ptr [esp+0x1c]` slot, so n sits at [esp+0x20] where the game has 0x1c and every later slot shifts), and the p = row[3] dword copy interleave (game stores each word right after its load, ours loads two ahead); esc522 276 -> 208: the order[] fill and the distance loop are ONE loop in the source (the compiler splits the store out into the game's `rep stosd`, both under one n > 0 guard; two loops tested n twice; a shared `int i`, an outer `if (n > 0)` and a separate index were all 276-278). Left: the rank loop keeps n - 3 in EBX and the rank in a slot (game: rank in EBX, n re-read from [esp+0x1c]); tried a hoisted `last = n - 1` (223), nested if / unsigned rank / while (208). DrawTagSprite 0x18F060 still takes pos in EAX (game EDX): its draft (score 1879) reads g_graphicsManager+0x580 in place where the game copies it and the view matrix to locals first (rep movsd, 0x18F09B/0x18F0EC), so EAX is busy with the view; fixing that head is the lever left. esc295 284 -> 282: IsAhead 0x194200 called as the member r->progress.IsAheadOf(&other->progress) (this=EDX set last, as the game's ECX-first set-up; esc293 rule), driver stand-in unpinned + FSink; logic complete; the game keeps camPos in a stack slot (subps with a memory operand), n spilled to [esp+0x1c] with the rank counter in EBX, and a 0x10 larger frame; ours holds camPos in XMM3 and n in EBX; tried: _mm_sub_ps vs Vec4Sub, diff hoisted to function scope, n declared before camPos; esc174: ResultLengthOf as a COMDAT (`inline __declspec(noinline)`) 323 -> 284)
Draws the "place" tag above every other racer's car for local racer `view` (EAX), nearest last:
sorts the cars by distance from the camera, ranks each one (the session's own ranking when it
has one, else the racer's rank) and draws the tag with the text for that place.

## 0x0018EE10 DrawHudCarTags

FUNCTION: 0x0018ee10
esc160: the entry pushes need an aligned entry: HudBeginBatch 0x1C72F0 is NEED (ALIGN_NEED in its stand-in)
and the driver calls this from a provider, as the game's realigning 0x1AE340 does.

## 0x0018EF10 CHudCar::DrawTag

esc524: with DrawTagSprite's pos in EDX (conv SAME) the height store before the pos copy scores 6 (was 19-20):
the only difference left is the store of g_hudTagHeight, which the game puts after the car+0x204 load; a
matrix pointer local and a height local both scored 33.
esc565: MATCH (6 -> 0) with the source unchanged: harness/vehicle/vehicle_012.p170.cpp no longer escapes
&g_hudTagHeight, so the store cannot alias car->m_matrix and VC hoists that load above it as the game does.
FUNCTION: 0x0018ef10 ?DrawTag@CHudCar@@QAEXHPAXHM_N@Z
History (before esc565, NONMATCHING): entry schedule: game loads height, then car+0x204, stores g_hudTagHeight, then movaps row 3; plus pos passed in EAX not EDX to DrawTagSprite; tried: pos before/after the height store, matrix/height/ref locals, no h local, += vs y + pos.y, pos.v copy; suspect: DrawTagSprite 0x18F060's own entry convention takes EAX, game EDX: fix that callee first; esc125: the height store before the pos copy gives the game's first loads but sinks the movaps store below the pushes (28), with the matrix pointer or the height in a local 54/28, and unescaping g_hudTagHeight 36; esc156: the game's second site 0x17E46C added to the driver (tags 0x735550, scale from memory, not 0.5): unchanged; `CVec4 pos = row3` initialised after the height store 57; best score 20 or lower)

`void Draw2DStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *pts, int count);`
0x1C7C90 (game order, esc100)

(b4x) static bytes in the game: core/vec4init.h.

The game calls TransformPoint (0x13CA0) and CVec4::operator= (0x116A0) out of line here: inline_depth(0)
inside these helpers keeps them calls while the helpers themselves inline (esc254/esc517).

w8c: the game's static is guarded and its first use stores the pool literal 16.5f (0x3B1F44; the .rdata pool, so
not a named object): dynamic initialisation, which a function call (inlined afterwards) gives and a `static const
float` initialiser does not (that one is folded into the data, no guard, no store).

## 0x0018F060 DrawTagSprite

m52x (98 -> 0, 32 builds): aspect, halfBar and line are plain float locals. Each conflicts with every other 4-byte slot, so they make
a slot of their own in front of invWindow's, which window, rectPivot and rr join later: the game's [esp+0x40]. As members of
`window` / of a CVec2 the slot came behind invWindow's and vp, window and the pivots stood in another order. The name line's
text pointer: SetupStyledTextB takes (anchor, pivot, text, scale, style, ..), see frontend/feicons.h.
Needed as they stand (each plainer form tried: 54 to 316): tri at function scope, the bar's height written out twice, `inv` as the
bump bar's unit, `bar * 2.0f` again in the money line's call, `name = true` in both arms of case 5, `mine` set in two arms (it keeps
the CurrentEvent call in front of EitherMet), TransformPoint called directly (its result is read through EAX).
FUNCTION: 0x0018f060 (MATCH since m52x; history: esc524 1879 -> 1203, w9b 931, w12b 811, h11v 539, i1v 458, l1v 396, m46x 98)
Draws one tag at world position *pos: a name tag (moneyTag false: a triangle marker when far, otherwise
the text, a bump bar, a name line), or the money tag (text, money line, backdrop).
`tags` is the per-car tag state block (state per car at [a], mode at +0x18, style at +0x20),
`b` the racer the tag is for, `c` the local racer.

m46x: the order of these definitions gives the variables their numbers, and with them the operand order of the products below

`float halfW = 0.0f, halfBar = 0.0f;`
m52x: half the marker's width, half the bar's height; first named here, so `sx + halfW`, `sy + halfBar` read sx / sy first

`CVec2 textScale;`
m52x: a local of its own (was invWindow written again)

`vp.y -= cw * aspect * 0.33333334f;`
m46x: the bar's height written out here and again below, not

`name = true;`
m46x: in both arms, so the store stands in front of the jump (as the game) and `b` keeps ESI

`float line = bar * krTagLines;`
the height of a text line; the call's own `bar * 2.0f` keeps the product in SSE (m46x)

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
