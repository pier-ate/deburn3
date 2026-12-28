# Matching notes: src/frontend/widgets/satnav.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`extern const float g_k397EE0   = 144.0f;`
0x00397EE0 (q37x: the copy all code reads)

`const float krEntryIconWidth = krEntryIconPixels;`
0x0057165C 26 (q28x: the width is the first, 0xD6D20 reads x here)

esc66 (esc44 wrapper): called straight from the aligned bodies of Slot0 0xD9730, Func_DAED0 and Func_DB4E0,
CB3FrontEnd::StreamReady 0x151D0's callee CMovieFrame::Create 0x1C9200 lost EBX in the final link
(tools/ebxhunt.py).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

## 0x000D6600 FeSetPairAlpha

`void FeSlotSlideTo(CPickSlot *slot, const CVec2 *p, float u);`
0xD6670 (p ECX, slot EDI, u XMM0; slot first: callers set ECX before EDI, R9 esc263)

## 0x000D6980 FeSlotSlideFrom

FUNCTION: 0x000d6980 ?FeSlotSlideFrom@@YGXPBUCVec2@@PAUCPickSlot@@M_N@Z (MATCH, also in the link; i8a 11 -> 0: the dead test at the last sum; older notes: h18w 20 -> 11: the picker's root read at each use; h16w 49 -> 20: the bar offset is halved in its own step after the colour, which also gives the XMM6 / XMM7 homes; left: x of `q` (the game loads pos.x, ours the product) and the last sum's x / y store order; h13w 138 -> 49: the caption block through a sprite and a width local with the offset as one CVec2, `25 - ..` in two steps, the far corner's height as a ternary argument, the 7.0 step after the colour; left: 1.0 / dir in XMM6 / XMM7 (ours exchanged) and dx / dy likewise; member-wise y-first forms of the last block score 34, not kept; older: h10w 145 -> 138: the bar's offset as a CVec2 added to the text's position; a climb found 132 by also swapping the a / b declarations and naming the 50.0, not kept. h1i 219 -> 145: written as its matched mirror FeSlotSlideTo 0xD6670: the direction as a ternary, the anchor written back into `q`, the size lerped `from + (to - from) * a`. Left: XMM numbers (game b=XMM5, 1.0=XMM6, dir=XMM7; ours 6, 7, 5) and the spr[2] block, where the game loads that sprite's width first and keeps it in XMM4 (a width local gives 167); tried on top: shared or CVec2 offsets, the inner size read into q / size / no local, b before a (145-215), permuter 400 s: 117 only by reusing `a` for the offsets, not kept. Before h1i: w57d 219 (no change): the game loads 5.0 inside each x arm (`movss xmm2,[5.0]; subss/addss xmm0,xmm2`, four loads: 0xD6A4F, 0xD6A63, 0xD6B01 and the dir>=0 arm) and the join's `q.y + 5.0` reuses that register, then loads the anchor into [esp+8]/[esp+0xC] before the flag test; ours hoists 5.0 into XMM2 before the q stores (gap local 219, literal 5.0f in each place 221, per-arm `anchor = CVec2(q.x -/+ 5.0f, q.y + 5.0f)` 276); esc236 264 -> 261: __stdcall, the game's callers do not pop the flag (callee-pop ret 4; a free function built caller-pop at E0250/E0080/DF960);structure, branch layout, convention (p=ECX, slot=EDI, u=XMM0, flag stack, ret 4) and the call to SetupText match; differs in XMM numbering (game: 1.0 in XMM6, unit alpha XMM5, direction XMM7; ours 1.0 XMM5, alpha XMM6, constant 5.0 hoisted) and in how the q = ref->pos + size * p temporaries are spilled; tried: per-field scaled vector, operator form, per-arm dir/x vs unified dir then x, caching g_fe_5717A8 in a local (worse))
Slides the picker's text sprites in (u 0..1 = how far): the text is placed beside the layout
point p (a fraction of the reference sprite), its two labels follow it, and the bar behind it
is centred on it; everything fades in with the unit alpha.

h18w: the picker's root read at each use (20 -> 11)

`d.x *= 0.5f;`
h16w: halved after the colour is built (49 -> 20)

i8a: a dead test (same pointer, no instruction left) puts the sum's x / y stores in the game's order (11 -> 0)

FindTrackIndex (0x158640) and GetTrackRegion (0x1586A0) are expanded here: TrackVariantRegion
(assets/trackregion.h; esc167 replaced this TU's private copies).

esc410: the block pop is its own inline returning 0 when the free list is empty (the game's
`xor eax,eax; jmp` null arm before `add eax,8`), with the list head kept in a local (no re-read
after the block->next store).

w49am: the same free with the layer given as a byte offset into the layer table (see FreeSpriteAtOffset in
prompts.cpp): a caller that computes `layer * sizeof(CFeHeapLayer)` once shares the shift and the +4
(offsetof blocks) folds into each lea, as the game's loops do.

Whether any vehicle of the database has this event's id. m50x: the class count is a variable of the caller (NextEvent below).

`int c = 0;`
m50x: set before the count is read (the order of their two stores)

h14w: the guarded do-while reads the count twice, so the walked pointer is based at it (165 -> 158)

The next event of the picker's region and course that has a vehicle in the database.
m50x: `count` belongs to the search of the database and stands here, in front of n, because its first appearance numbers it: the two are
read back side by side behind the vehicle loop, the one numbered LATER first (tools/reloadorder.py), and the game reads n first.

## 0x000D6D20 Func_D6D20

FUNCTION: 0x000d6d20 (MATCH m50x 2 -> 0, 17 builds, plain C++: the search is NextEvent, and the class count is a variable that NextEvent sees in front of its event counter n, which turns the two reloads behind the vehicle loop; c is set before the count is read. The rest is history. m35x 2 unchanged, 4 builds: dead reads of n, numGroups or a constant in front of the function or of n's first store. m22w 2 unchanged, 13 builds: never-run copies of its inlined helpers in front, all 2. m18w 2 unchanged, 6 builds: a named count with a volatile re-read 8-179. m15w 2 unchanged, 8 builds: a dead assignment, own counter, c first, n by reference: same. m9w 2 unchanged, 9 forms of VehicleInDb's class loop: do / while / reference the same, a count local 8, swapped compares 6, a BLOCK_BORDER after the vehicle loop 231. k2x 8 -> 2: the label pointer read after its position vector; left: the order of two reloads (n, numClasses) after the
class loop; j1x 111 -> 8: the known-entry event arm sets `show`, then clears it for a zero text,
and stands in front of the vehicle arm. Left: two reloads one row early / late (profile, entryPtr). h18w 152 -> 111: the known-entry vehicle arm in front of the event arm; h14w 180 -> 158: VehicleInDb's inner loop as a guarded do-while (165), the entry index as an unsigned address difference; left: the colour's slot (game 0x60, ours 0x70), entryPtr reloaded after the arms, a register copy of the +0x8DC counter, the id / numClasses reload order; no change from the entry pointer's spelling, inlined status / icon helpers, the counter's forms and a 172-build climb; colour scopes 228-261; older: h12w 1182 -> 180: (1) the work is nested in `if (show) {...; return;}` with the
frees after it, `show` set in each successful arm: that alone puts the frees' first part after the event loop and the
rest at the end (1091 -> 454 -> 340); (2) the driver uses the real events.cpp (IsEventOnCourse / GetEventType:
numGroups is hoisted over the event loop, 258 -> 188); (3) one free helper per slot with entryPtr re-read; (4) the page
id compared as a CgsID, EventMemberId for the group ids. Left: the colour's stack slot (0x60, game 0x70), VehicleInDb's
walked vehicle pointer (+0x10, game +0x14), id / region load order, a kept copy of the 0x8DC counter, where e is
reloaded after the arms, the 0x3E / 0x38 lock test's first arm. Older: w49p 1182 (unchanged; conv lines all SAME): the layout is not decided by where `done:` sits in the source (the `if (n < kNumEvents) goto foundEvent; done: release; return; foundEvent:` order gives the identical 0x8C0-byte function and score 1182), nor by the found chunk inside the loop body with `break` and a `textId == 0` test after it (1186); the game's loop exit falls into done while the break jumps straight to the found chunk with no `n >= kNumEvents` re-test (ours re-tests after the break: jne +found; found: jge done); neighbour declaration orders of layerA/layerB/isVehicle: identical; older: w43c 1316 -> 1182 (insns 650 game / 645 ours, mnemonic-skeleton diff 324 -> 281): (a) the entry index is unsigned arithmetic, `((unsigned)entry - (unsigned)w.EntryRaw(0)) >> 4` (the game's one `sub esi,0x550044; shr esi,4`, ours was two subs and a sar); (b) the event-in-database search is a `static __forceinline VehicleInDb(id)` with `return true` (no `exists` flag; the loops then match the game's walked pointers) that reads g_vehicleDb->numGroups in its loop bound (1316 -> 1161); (c) the event loop breaks on a match and the found chunk follows it (`if (n >= kNumEvents) goto done`), 1184 -> 1175; (d) the badge colour is `CVec4 colour = g_feFade.m_white; colour.w = 0.0f;` (declare+assign gave a movaps copy, the init form gives the game's four dword moves + the w store: skeleton 291 -> 281, insns 639 -> 645, score 1161 -> 1182 = register shifts); the free blocks are the TU-local forceinline ReleaseEntry at one `done:`. LEFT (layout, the dominant 250 rows): the game puts `done` (the three frees) RIGHT AFTER the event loop's exit (the loop's `jl` falls into it; entry `cmp ebx,0x49; jge done` and the vehicle arm / the 0x8E7 arm jump back to it), then the found chunk (GetEventType, special-event search, texts), then the vehicle arm, then the status icon block, with the 0x8E7 arm after it; ours has done at the end. Tried: ReleaseEntry called at each of the three places instead of `goto done` (no tail merge: 916 insns, 2037), NextEvent as a forceinline helper with return true/false (layout worse, skeleton 659), numGroups hoisted into a local before the loop (loaded before the entry compare, 1184), `bool locked` / EntryLocked() helper for the 0x3E/0x38 icon (identical code: ours emits neg/sbb/and/add, the game sete/test/je), found flag instead of break. Also left: the game hoists `numGroups` (loaded once after the entry jge, kept at [esp+0x34]) but reloads g_vehicleDb->groups per event; the id pair is stored to [esp+0x50] after the select; esc165: EventTrackRegion instead of the hand-scheduled name rewrite 1468 -> 1328)
Builds the sprites of one list entry (the 0x10-byte record at `entryPtr`; its index is its offset
from the picker): finds the next event (or vehicle) to show, its status icon and label, sets the
icon, label and "locked" badge sprites; when nothing is left it frees the entry's sprites.

`if (!NextEvent(w, n))`
t6x, m50x: the search in a function of its own

`show` set first and cleared again (j1x): both exits of the test then leave the arm as in the game
(0xD7202); `if (textId != 0) show = true` sends the found case the wrong way round (152).

esc632: a literal 26.0f (game movss [0x397540] .rdata at 0xD72B5); only the badge below
reads the kEntryIconW/H statics (0xD7460 / 0xD7478). Same value, so no behaviour change.

`&g_iconRects[0].uv1, 0);`
esc309: game 0x5576B0 / 0x5576B8

`label = (CFeSpriteDef *)e[0];`
k2x: read after the position (8 -> 2)

## 0x000D76D0 CFeFlashSprite::CopyFrom

esc447: CFeFlashSprite::Init's body as a __forceinline copy: the game expands Init in Func_DA0B0 (both
sites) and calls it out of line elsewhere (0xDB014, 0xDBDA0, 0xDC0B9).

`CFeFlashParams *p = &s->p;`
h13w: the game's store order (0xDB397..0xDB3B4), 0xDAED0 47 -> 15

`p->m_2c = 1.0f;`
i4w: through p, else the first position store lands one instruction late (0xDAED0)

## 0x000D7730 CFeFlashSprite::SetPhase

FUNCTION: 0x000d7730 ?SetPhase@CFeFlashSprite@@QAEXMM@Z
Two triangle waves of the time t: m_24 goes 0 -> 1 -> -1 -> 0 over each unit (-1 before 0),
m_28 ramps 0 -> 1 over the first half.

esc602: IntToWStr through an inline candidate. FeDrawFlash is realign16 in both binaries; its direct call took
IntToWStr 0x1B2EF0's dst out of EAX for the whole program (esc600 keep-ddmin round 8). Same rule as worldtime's
RaceMsgDigits (esc598) and the esc600 wraps.

A signed number in `digits` digits (h13w: expanded in both arms of the caller, as in the game: 0xD7BA8, 0xD7BC4).

## 0x000D77A0 FeDrawFlash

FUNCTION: 0x000d77a0 ?FeDrawFlash@@YAXPAUCFeFlashSprite@@PAX@Z (i7w 82 -> MATCH: the rotation by value from FlashRotation, assigned to a declared `rot`; `text` is 4 characters in the number's block; the alpha scaled through a reference; older: i6w 109 -> 82: one function-scope `h` and `text`, the rotation's origin named, the text scale stored in place; left: slots only; older: h13w 154 -> 109:the number through FlashNumber, one call per digit count, and `number` a signed char (`cmp al,9`), the number in its own block, the rotation through the three-axis constructor; left: slots and the rotation's temporaries; older: h11w 272 -> 154: colour copied first, the half extent as `half * CVec2(k, k)`, `scale * m_0c` for the icon; left: 62 stack-slot rows (the game overlaps `text` with the half pair) and the rotation's stores through temporaries; older: w51h, 319 unchanged: the 68 stack-slot rows are one slot permutation: game slots temp 0x18 / h 0x20 / half 0x28 / centre 0x10, ours temp 0x18 / half 0x20 / h 0x28 (one function-scope `CVec2 h` shared by both blocks puts h BELOW the temps: 330, in either declaration order; the order of centre / colour / half statements: 324); the head temp for size * 0.5 is at 0x20 in the game, 0x30 in ours; rest of the diff is the XMM register of that chain; frame 0xB4 and `and esp,-16` equal, logic follows the disassembly; differs in: spr/ctx homes (game spr=EBX, ctx=EDI; ours swapped), constants 0.5/1.0 hoisted into XMM5/XMM4 by the game, the rotation matrix is built once in the game and copied for the call; tried: CVec2 ctor vs operator forms for half/centre, per-field vs CVec2 stores for the uv corners)
Draws a flash sprite: an optional outline pass (fading with m_08), the icon, and its number. The
quad is spr's rectangle scaled about its centre, turned by the angle, as a textured strip.

`CVec2 h;`
i6w: one scaled half extent for both passes

`float hy = h.y;`
h10w: read once into a local for the first corner (284 -> 272)

## 0x000D7E00 FeSetPulseRect

FUNCTION: 0x000d7e00 ?FeSetPulseRect@@YAXPAUCFeFlashSprite@@PBUCVec2@@1M@Z
A pulsing rectangle: scaled by 0.2 + 0.8 * t about its centre at `anchor`, coloured like the
camera target with alpha t. esc198 MATCH: the colour copy is the first statement (game ESI copy before the
size math), and DB4E0 calls it through FePulseRect so spr stays in EAX (R11).

## 0x000D7F00 CB3SatNavComponent::Init

A profile entry's state byte (3 = done); entry -1 counts as done (esc250, ddc's form).

## 0x000D80E0 CB3SatNavComponent::Func_D80E0

FUNCTION: 0x000d80e0 ?Func_D80E0@CB3SatNavComponent@@QAEHHH@Z
(esc250: decompdecomp's body (CONV_STACK(slot), events loop first, TrackIndexOf/TrackRegionAt, ProfileEntryState)
and stand-ins (the real FindEventVehicle/FindEvent integer-only bodies; IsOnCourse/IsEventOnCourse read all args).)
Fills the slot's list with the region's entries (events when the slot's course is one of the
region's first courses, vehicles otherwise) that run on the slot's course, counting how many of
them are unlocked, won (+0x7FC) and carry a reward (+0x86C). Returns the unlocked count.

## 0x000D8400 CB3SatNavComponent::RefreshStatus

FUNCTION: 0x000d8400 ?RefreshStatus@CB3SatNavComponent@@QAEXXZ
esc198 MATCH: its callers E0E80 (a CVec2 temporary in its own body) and D8530 (aligned body, direct call)
moved GetCourseStatus's EBX profile param to the stack; PickStoreActive / PickRefreshStatus fix both.

## 0x000D84D0 CB3SatNavComponent::IndexOfId

w49am: PickAlloc with the layer as a byte offset into the layer table (`layer * sizeof(CFeHeapLayer)` formed by
the caller once per iteration: the shift is shared, the +4 of offsetof(blocks) folds into each lea).

parent and pos through n, then the block pointer advanced past the header and n re-formed from it for size and
colour (hudmanager.cpp's HudAddChild form, esc291/esc612: the game's block-relative stores before `add eax,8`)

esc198: the aligned D8530 body must not call RefreshStatus directly, or LTCG moves GetCourseStatus's EBX
profile param to the stack below it (R11/esc57); the game keeps it in EBX (0xD849C).

## 0x000D8530 CB3SatNavComponent::Func_D8530

FUNCTION: 0x000d8530?Func_D8530@CB3SatNavComponent@@QAE_NHHH@Z (MATCH m50x 41 -> 0, 10 builds on m38x's, m42x's and m45x's forms: three equal arms (region 31, the list's id 19, the count's test 9), the layer offsets named at the top (1), and three zeros read back from the fields cleared just before, which give m_region's address the number the last [this + region] sum needs. All of it is needed: each arm taken out alone costs 10 to 17 rows. The rest is history. m35x 47 -> 41, 40 builds: the loops' byte offsets formed in front of the loop with a second name inside give [layers + offset]; 31, not applied, with `region ? region : region` in the GetEventCourse call (one scratch register too many in front of it: tools/scratchorder.py). m26w 40 -> 37, 21 builds: `m_pos = 0` before RegionCounts gives `mov eax,esi`, but that store then stands in front of the switch (game: behind the join); the item list's index through helpers or `+=` 40-43. m20w 40 unchanged, 12 builds: a register compare in equal arms for `cur` 36 with the same dead load, seven forms of the item list's index no change. m15w 40 unchanged, 37 builds: `cur = region ? m_id : m_id` after the id == -1 arms gives the game's `mov eax,esi` (36) but leaves a dead load of m_region, not kept; no address form moves the [layers + offset] orders. m1x 169 -> 40, 1190 insns both: the six tiles' fields through one pointer to +0x20 (155), l6 / l14 turned into byte offsets in place after the mode store (150), one `parent` variable for the tile loop's three reads (86), the region named before GetEventCourse (76), the bars indexed instead of stepped (41), the row position named (40); left: `mov eax,esi` before the region switch (and a `mov edi,edi` pad), `[layers + offset]` base / index order at the two mode stores and the two loops, `[this + region]` at the last store, region in ECX before the item list: m_id read last there (`base + m_id`) fixes ECX but loads m_id too late (44); in-place offsets before the mode stores fix the order there but move the slots (208), l4 / l7 in place 259 / 343; i7w 205 -> 169: the tile pointers written on `this`, the sprite at +0x188 with +0x34 last, the two counts from two helpers with evNext between them; i6w 330 -> 205,1190 insns both: the bars' layer offset as `l7 << 4` (249), the list's fields stored on `this` from a byte offset (205); left: slots 8 apart in the tile / sprite pairs, `mov eax,esi` before the region switch, the tile loop's pointer (game &tile[1]; walked: 212); older: i5w 688 -> 330:(1) driver: the real CRaceClock::Update, so SUiPanel::Init leaves XMM6 / XMM7 alone and 0.0f stays in XMM7 (688 -> 561); (2) the tiles' index as one `t = i * 3 + k` (561 -> 368); (3) the bars' sizes built in place, no named w / h (364 -> 352); (4) tint before scale before origin (-> 344); (5) `e = m_id; e += base` (-> 334). Left: slots (region / profile / the two bools 4 apart), register rotation in the rows' arms. Older: w50e 795 -> 783 (the bar loop is the tile loop's form: the walked pointer starts at +0x34 (`bar[-1]`, `bar[0]`, as the game's `lea ecx,[ebx+0x34]` / `mov [ecx-4],eax`) and `off = l7 * sizeof(CFeHeapLayer)` goes to PickAllocAtOffset; w49al: the tile loop's `off = l4 * 16` 816 -> 795; the rest is the cascade of the frame 0x78 vs 0x58 (every [esp+N] differs, ESI/EDI pushed at entry), the loop-head pads (game `jmp; lea esp,[esp]; jmp`, ours one `lea esp,[esp]`) and EAX/EDX homes of parent/layers) older w49p 904 -> 816 (the layer-sum locals are declared l5, l14, l6, l4, l7 then profile (the game's lea order +5,+0xE,+6,+4,+7; l7 before l4 / profile in the middle: 904 -> 832) and `m_active = true; m_0B = false;` are the first statements, before the declarations (832 -> 816: the game's two stores precede its g_profile load); left: frame 0x78 vs 0x58 (every [esp+N] differs), ESI/EDI pushed at entry where the game pushes them after the sums and first stores, the tile loop's `add edx,eax` where the game keeps `lea edx,[edx+eax+4]` (the +4 of &layers[layer].blocks is hoisted: the Release / Rebuild issue), IV &tile[2] vs the game's &tile[1]; tried w49p: a walked pointer `t[-1] t[0] t[1]` for the tile loop (867, worse), CVec4 tint/black at function scope (identical), the five-declaration neighbours of the new order (all >= 832)) older: w41b 971 -> 911 (skeleton diff 187 -> 119; insns 1190 game / 1191 ours): (a) the icon quad's +0x30/+0x34 floats were also written as `quad->tex = 0` first (a dead double store, removed: 971 -> 963); (b) every Place call takes its anchor / pivot / size as CVec2 TEMPORARIES in the argument list instead of named locals (`Place(CVec2(0, g), CVec2(0, 0), CVec2(g, g), ..)`): VC folds const * const pivot products (12.0f * 0 -> 0 like the game, the named locals kept `mulss` on constants): 963 -> 911 (bar loop alone 963 -> 956, the 0x188 / 0x180 / quad sprites 956 -> 911; the bar loop's 12.0f/6.0f products are still not folded in the loop, the game's pre-loop block keeps only h*0 / w*0); (c) PickAddChild now stores parent, pos, then `block++; n = block` and size/colour (hud/hudmanager's HudAddChild form, esc291/esc612) so the first store group has the game's order; tried, neutral/worse: tile loop as `CFeSpriteDef *(*tile)[3]` (identical code; the game's IV is &tile[1] with [esi-4]/[esi]/[esi+4], ours &tile[2]), pivot hoisted out of the bar loop (identical), `Raw<SUiItemList>(0x294).m_items = ..` instead of the `list` pointer local (the stores then match but a spill appears: 911 -> 1049, ours keeps the Draw2DImage constant in ESI across the tile loop where the game stores the immediate each time); left: ESI/EDI pushed after the first stores in the game, the tile loop's `i` as a stack slot (`cvtsi2ss xmm0,[esp+0x10]`), XMM0 vs XMM7 zero home, frame 0x78 vs 0x58. (older w38 1264 -> 971 (mnemonic skeleton diff 321 -> 187; insns 1190 game / 1195 ours): (1) a MISSING store group: the game stores the node's pos/size/colour (8 floats) twice, inside the inlined AddChild and again through the node after `this+0x228 = node`; written as explicit stores through the local `node` the compiler deletes the first group as dead, read back through `CGt2dFrame *active = Raw<CGt2dFrame *>(0x228)` both survive (1264 -> 1158; same in Func_DC3E0); (2) the 0x10/0x14 pair is one `Raw<CVec2>(0x10) = CVec2(0.41666666f, 0.40625f)` (the game bounces both floats through a stack CVec2 and int-copies them); (3) the uv rectangles `img->uv0 = *(CVec2 *)&g_fe56FDB0[0]; img->uv1 = *(CVec2 *)&g_fe56FDB0[2]` (the game's int copies; same for g_fe56FE08; the extern stays float[4], the harness defines it so) and the 0x188 sprite's `uv0 = CVec2(a, a)`, `uv1 = CVec2(b - a, c - a)` (1158 -> 1065); (4) `if (b != 2) { picker search } else { m_id = ... }`: the game's `cmp b,2; je` puts the small arm after the big one (1065 -> 1023); (5) the tile loop indexed `tile[i * 3 + k]` over `for (i < 2)` instead of a walked pointer (1023 -> 971; the game's [esi-4]/[esi]/[esi+4] bases); the same index form for the bar loop is WORSE (1038); left: the game pushes ESI/EDI after the first block's stores (ours at entry), the Place inline's pivot/size CVec2 temporaries and int copies (movss [esp+N]; mov ecx,[esp+N]), register pressure; older: w9c 1401 -> 1248: the tail is the game's (`if (kind == 0) { DA0B0 ..; switch (b) } else { DAED0 ..; switch (b) with three separate arms }`, no store missing: every this-field store of the game is present); left: the game pushes ESI/EDI after the first block's stores (ours at entry), PickAlloc inline expansions and the tile/bar loops' pointer homes (`[ecx-4]` bases) and register pressure, anyVeh/anyEvent byte slots; this=EBX, ret 0xC; tried: driver helper without aligned local (fixed this=EBX), PickAlloc/PickAddChild expansions)
Opens the picker for a page: resets the state, numbers the region's rows (events first from 0, vehicles
from the region's first vehicle), picks the starting row (the page's remembered one, else the first row
the profile allows), then builds the backdrop (black rect, six tiles, two panel images, crosshair bars),
the track-record list panel and starts the first state. Returns true.

`int off = 0, o6 = 0, o14 = 0;`
m42x, m45x: byte offsets into the layers, named in front of the globals: [layers + offset]

m50x: three zeros are read back from the fields just cleared (no code). Each one moves the number of m_region's address by one;
the store into m_regionIsVehicle below adds [this + region] in the game's order only when that number is a multiple of 4.

`int count = RegionEntryCount(m_region);`
i7w: two helpers, the event number set between them (183 -> 169)

`m_id = GetEventCourse(e, region ? region : region);`
m38x: equal arms (no code), only for the match: region is then no

m38x: the test in two equal arms, only for the match (joined late, no code): region lives past the counts' switch, which
then works on a copy as in the game (`mov eax,esi`, 17 rows)

`o6 = l6 * sizeof(CFeHeapLayer);`
m1x, m45x: byte offsets, used again by the allocations below

`int parent;`
m1x: one variable for the three reads (150 -> 86: the stack slots)

`int off4 = l4 * sizeof(CFeHeapLayer);`
m35x: formed in front of the loop, a name of its own inside: [layers + off] as in the game (47 -> 41 with off7)

`for (int i = 0; i < 2; i++) {`
two rows of three tiles at +0x164 (i7w: on `this`, no row pointer)

`CVec2 *uv = &img->uv0;`
m1x: +0x20 .. +0x34 all through one pointer (169 -> 155)

`uv[0] = g_iconRects[0].uv0;`
esc309: the game reads 0x5576B0..0x5576BC (rect 0),

i6w: the entry's byte offset, and the list's fields on `this` (the game's [ebx+0x294..0x2A0]): 249 -> 205
m38x: equal arms on e (no code), only for the match: one use more gives the entry EAX and the region ECX (14 rows)

`CFeSpriteDef **bar = &Raw<CFeSpriteDef *>(0x34) + n * 2;`
m1x: indexed, not stepped (76 -> 41)

`off = l7 << 4;`
sizeof(CFeHeapLayer); i6w: a shift, else VC shares it with the first PickAlloc's index (330 -> 249)

## 0x000D9730 CB3SatNavComponent::Slot0

FUNCTION: 0x000d9730 ?Slot0@CB3SatNavComponent@@
(esc169 MATCH: the loader wait is a done-flag loop `bool idle = false; while (!idle) { if (state == 0x17)
idle = true; else Poll(); }`, which c2 leaves unrotated with 0x17 in a register (`mov edi,0x17; cmp [g],edi;
je; call; jmp`); every `while (state != 0x17)`, explicit-peel, goto, for(;;) and esc164 do-while form scored
11-28. The colour reset goes through a `CGt2dFrame *node = m_228` local (`node->colour`), which keeps the node
in EBX and adds +0x10 with a lea.)
Per-frame update (virtual slot 0; the argument is the frame time, a float in an int slot). Idle
until m_8e4; then by screen phase: 5 -> E1F10, 3/4 -> E0440 and, once, switches the background movie
back to 0x1A (D:\tracks\_FEMain.xmv): closes the current one (Func_154A0), stops its soundtrack, sets
the movie index and polls StreamReady until the loader reports the new movie open (state 0x17); then
(also phase 2) the fade colour's alpha at the entry's node is reset.

`bool idle = false;`
esc169: a done-flag loop (see the note above)

## 0x000D9860 CB3SatNavComponent::Release

FUNCTION: 0x000d9860 ?Release@CB3SatNavComponent@@UAEXXZ (i4w 4 -> MATCH: the null test in FreeRootInline's unlink. Older: w50e 24 -> 4, 718 insns both, the whole function is the game's except 4 EDX/ECX rows: the root sprite free's tail (FreeRootInline: `mov ecx,[esi]; mov ecx,[ecx+0x10]` in the game = heap in ECX, freeList in ECX, the second heap load in EDX; ours EDX, ECX, ECX; the same swap in 0xE99A0's FeFreeRootNode) -- tried: no n0 local, freeList through a named local (no change); w50e: (1) `Raw<char>(0xA) = 0` is the first statement, before the layer sums (the game's `xor ebx,ebx` / `mov [ebp+0xa],bl` slots: 24 -> 16); (2) `off7` declared before the `q` pair pointer (the game's `shl edi,4` before `lea ecx,[ebp+0x34]`: 16 -> 10); (3) `le` declared before `ld` (the spill of the +0xD sum lands after `lea esi,[ecx+0xE]` as in the game: 10 -> 4); w49al/w49am: the slot-pair loop is the byte-offset form (FreeLayerBlockAtOffset, off7 = l7 * sizeof(CFeHeapLayer), see FreeSpriteAtOffset in prompts.cpp): VC shares the shift and folds the +4 into each lea, 134 -> 24; older w19d: the pair loop hoisted `(l7<<4)+4` (`add edi,4`) where the game keeps edi = l7<<4 and puts the +4 in each `lea [edi+edx+4]`. Tried (w19d): a free helper reading block->next before the list lookup, `(char *)layers + (layer << 4) + 4` byte arithmetic, `&layers[layer]` then `.blocks`, g_feTexDict.FreeInline (all 134-141); earlier esc169: 154 -> 148, the final wait loop as Slot0's done-flag loop now matches (EDI = 0x17, no pad); esc167: 208 -> 154 with the esc164 do-while; ours also pads the pair loop's head (`jmp; lea esp,[esp]`, the game does not); prologue sums, the free blocks, the root-sprite free and the loader tail match in shape; the game's two-iteration pair loop at +0x30/+0x34 keeps edi = layer<<4 and adds the 4 in each lea, ours hoists the +4 into edi (add edi,4 before the loop), which shifts every later register/offset; also the root free swaps ecx/edx in its tail; tried: sums in declared order (fixed), cached next pointer, n0 local before the list (kept), index form for the pair loop (worse, 562 vs 518 diff lines); hk2_16: pair loop as do-while or while-post (same 148), inlined m_layer+7 in the pair loop (151), dropping the l9/l5 locals (229); suspect: the game keeps the pair loop's counter in [esp+0x18] and reads layer<<4 from it, so the local set/order of the l7 chain differs; best score 148)
Virtual slot 1: frees every heap block of the picker (texture heap and sprite layers), then
stops the loader's movie (CB3FrontEnd::Func_154A0 and CFeStreamBuffer::Release expanded) and waits
for the loader to reach state 0x17.

esc678: __forceinline. As `static inline` the three call sites (two in 0xE1AF0, one in 0xDF6E0) were expanded
only while the harness had stand-ins for the 2D batch draws; with the real batch2d.cpp bodies, as in the
whole-program link, LTCG called an out-of-line copy the game does not have (0xE1AF0 249 there).

`if (rev > 0.0f) {`
k3x: both components in each arm; the extra uses give `pt` the lower slot

## 0x000DA0B0 CB3SatNavComponent::Func_DA0B0

FUNCTION: 0x000da0b0 ?Func_DA0B0@CB3SatNavComponent@@QAEXXZ (k3x 81 -> MATCH: stack slots follow the number of uses in the
source: the caption's `pt.y -= 15` written in both arms (pt below size, and the zero / 0.5 registers with it: 37), the icon
bytes and the position in plain member order (21), one release arm in an if / else-if chain (l8 / l9 / i slots: 0).
Older: i3w 112 -> 81. i1w 165 -> 112: three region helpers that each
read m_region (the count is stored between the first two), the arms' icon numbers before `white` and `size`, the
flash's pivot offset before its float stores; left: pt / size slots swapped, the zero in xmm0 (game xmm2);
h16w 523 -> 165, insns 535 = the
game's: the harness links the real SetPromptText (456, the link's score); 0x408128 is one CVec2, copied whole; the icon
codes are ints; the status is read again at every test; plain for loops, the last one indexed; `size` declared before
`pt`. Left: homes of 0.5 / zero / the product in the flash init (XMM1/2/0), slots of l8, l9, i. w60e 735 -> 630 (insns 519, game 535: the two arm helpers take one function-scope `CVec2 pt, size` by reference, as the game's one pair at [esp+0x18] / [esp+0x20] shared by both arms; with a helper-local pair each arm had its own (ours 0x18/0x28 and 0x38/0x40; the game's whites stay per arm, 0xB0 / 0xC0); left: frame 0xd4 vs 0xc4 (the game packs the caption pivot over the second arm's white at 0xC4 and has no extra temporary pair at 0xA0..0xAC: ours has the `pivot*size` / `anchor - ..` results of the inlined FlashSpriteInit in two more pairs; `CVec2 off = *pivot * *size` and a const-ref expression temporary for the caption pivot: no change); w47a 850 -> 735 (insns 539 game 535, frame 0xc4 = game at the time): the release code is a TU-local forceinline ReleaseEntrySlots in the else of `if (status)` in BOTH arms (no `goto release` / `next:`): VC cross-jumps the two copies to one block placed after arm 2 as in the game (je da7cd from both arms), and `if (status == 0) release else arm` lays the release inline (jne over it) = wrong layout, so the condition is `if (status) arm else release`; the status is read once into a local for the loop and handed to the arm helpers for their switch, the post-Init caption test re-reads `w->Status(i)` into a local (`int now`) (reading it through the accessor at the switch too merged the two SetPromptText calls again, 767; the caller's status local used for the late test: 749); left: this lives in EDI here and the game's EBX (the game clobbers EBX with the region index at +0x110 and reloads `mov ebx,[ebp+8]` at +0x35b / +0x755), id is EBX here and a stack slot (esp+0x2c) in the game, `i` stack slot [esp+0x28] vs [esp+0x10], the count store sits before the second switch in the game; tried: status/id declaration order (no change). Older: w33a 862 -> 850: the layout point through this TU's LayoutPointOff (`shl eax,2` byte-offset form, as 0xDA910/0xE1AF0), the two arms as TU-local forceinline helpers EntryFlashCourse / EntryFlashOther (same code as inline arms). The game has TWO SetPromptText calls (one per arm, own pt/pivot slots: arm 1 pivot [esp+0xc4], arm 2 [esp+0xcc]) and puts the release code (both Frees) after arm 2's caption; ours cross-jumps the two captions into one call and lays the Frees after arm 1 (9 calls vs 10). Tried (no change in the merge): separate pivot objects per arm at function scope, per-arm helpers with their own locals, pivot passed by reference. Older: frame (and esp,-16, sub 0xc4) and the call sequence follow the disassembly, but the register homes differ throughout: the game keeps this in EBX (reloaded from [ebp+8] after the A arm clobbers it), the slot pointer in ESI, region in ECX, and reloads g_fe408128/40812C at every use; ours homes this in ESI, count in EBX, hoists the constants into XMM registers and builds the layout index with [eax*4+table] instead of shl eax,2; tried: separate second-slot pointer vs slot+13 (no change), region local at the head (no change), escaping g_fe408128/g_fe40812C in the driver (no change))
Rebuilds the entries' flash sprites (+0x18C) and caption sprites (+0x1C0) for the current region:
each listed entry with a status gets a flash sprite at its layout point (the byte triple depends
on the status and on whether the entry is a course), statuses 2 and 3 also get the caption;
entries without a status free both. The unused slots up to 12 are freed.

k3x: one release for both kinds (two copies count l8 / l9 twice and move them to lower stack slots)

## 0x000DA910 CB3SatNavComponent::Func_DA910

FUNCTION: 0x000da910 ?Func_DA910@CB3SatNavComponent@@QAEXM@Z
f15a 13 -> MATCH: the layout point is this TU's LayoutPointOff (the byte-offset form `shl ecx,2; [ecx+0x39F860]`
that 0xE1AF0 and 0xDF6E0 already use), not the header's GetLayoutPoint (`[ecx*4+..]` twice).
History (formerly not matching; w27a 199 -> 13: (1) `float k = t * 0.5f; s = k + 0.5f;` like the m_last arm (one expression `t * 0.5f + 0.5f` is refactored to `(t + 1) * 0.5`): 186; (2) `CVec2 sz; sz = CVec2(..)`: the game builds the size in a temporary and COPIES it to the named local before the layout switch, then reads the copy from memory for `sz * 0.5f` (copy-initialisation is elided, which kept both halves in XMM1/XMM2 and renumbered every XMM register): 54; (3) `pt -= half; pos = pt;` (the game subtracts in pt's own slot): 13. Left: one instruction, GetLayoutPoint's table index: game `shl ecx,2; movsx ebx,[ecx+0x39F860]; movsx ecx,[ecx+0x39F862]`, ours `[ecx*4+..]` twice (header inline camera/screenlayout.h, not changed: 0xE1AF0 matches with it). Earlier note: frame, convention (this=ESI, t on the stack, ret 4), both count/limit switches, status switch with its jump table and the sprite stores have the game's shape; differs only in XMM allocation: the game hoists 0 (XMM5), 1.0 (XMM3) and t (XMM2) at entry and keeps 0.5/-0.5 in XMM1/XMM4 and col in XMM6, ours puts 0=XMM6, t=XMM5, 1.0=XMM4 and loads t from memory for the alpha test; tried: col copy as assignment vs copy-init, alpha as else-if vs 0-store then compare, p-pointer for the +0x24/+0x28 stores)
Updates the region's entry sprites for blend t: releases the flash block of the last selection,
then for each entry with a sprite picks its scale / colour index from its status (the selected
entry grows with t, the previous one shrinks) and places it on its layout point, size 40 / box.

The game's 16-aligned frames of 0xDD250 and 0xDAC70 from a call-free forceinline helper: the dead CVec4
written in the body made Func_DAC70 an __m128 holder on FindSound 0x1C9E50's path in the whole program
(esc591/esc593).

## 0x000DAC70 CB3SatNavComponent::Func_DAC70

FUNCTION: 0x000dac70 ?Func_DAC70@CB3SatNavComponent@@QAEXXZ
(esc400 139 -> MATCH: the expanded SetPhase works on `&spr->p` (the game's `add eax,0x20` then
[eax+4]/[eax+8]) and stores m_24 in each arm as SetPhase's own source does; the sprite is a local
`s` tested at the loop head and used for the else arm's m_24/m_28 stores.)
Drives the blink of the region's entry sprites: the selected one gets the flash copy and the triangle
waves of the clock, the others rest at 0 with a brighter value while their status is 2 or 3. Cues
a sound once when the clock is in 0.6-0.8.

`extern CVec2 g_fe4131C8[4];`
0x004131C8 per picker kind: (120, 180)-style panel offset (q33x: assets/vehiclelist.cpp's)

esc504: forwarding inline for the panel backdrop set-up (esc500 case 2): written in the aligned 0xDAED0/0xDB4E0,
the call re-homes FeCameraSetupScaled 0x1C58A0's pivot (game EBX) to the stack.

Places and shows the vehicle's preview panel, still at size zero: the layout box's position plus the entry's offset over
the widget's scale. m4x: `box` is the call's result itself (a const reference parameter), so the temporary lives through the
whole helper and gets a slot of its own, which the panel's tint shares; the list panel needs its own helper for that.

## 0x000DAED0 CB3SatNavComponent::Func_DAED0

FUNCTION: 0x000daed0?Func_DAED0@CB3SatNavComponent@@QAEXXZ (m4x 1 -> MATCH: SatNavShowPreview / SatNavInitList above.
History: score 70 with the real SUiPanel::Init in the driver (9 with the old stand-in was false); 1 once
Init in uilist.cpp takes the address of its `color` parameter (i4w merge item). Older: h15w 15 -> 9: GetTrackInfo takes (id, out); h13w 47 -> 15: FlashSpriteInit writes its fields through a pointer to the parameter block, in the order of the game's stores; h8w 51 -> 47: 0x571740 / 0x571750 declared as the CVec2s they are; f33a 84 -> 59, every slot but one is the game's: (1) the scaled panel's points (anchor2, quot, the two zero/half) in their own block up to SatNavSetupScaled, AND the tint declared outside the SUiPanel::Init block (scale/origin stay inside): either alone is worse (127 / 140), together 61; (2) ONE function-level `CVec2 pt` for the flash-sprite anchor and the event arm's unwritten position (the game reads the same slot [esp+0x30]; quot stays its own local: pt for quot as well 73): 59. Left 59: the second GetLayoutBoxPos result at [esp+0x48] (game 0x50, the tint's slot) with the copy's x store right after the load (the game: load x, load y, store y, x stored 12 rows later, before the sum), `push eax` one row late before GetTrackInfo, the expanded Init's m_35/m_28/m_24/m_36 stores after pos (before in the game: scheduling, the order of the stores in FlashSpriteInit does not move them and CFeFlashSprite::Init 0xD7610 only matches as 34,35,36,30,20,28,24). Tried on the 59 form, no gain: a reference / named box inside or outside the block with the copy after the quotient (105), early reference (70), `CVec2 anchor2 = ..` (191), x/y constructor copy (197), a forced-inline box helper (267), quot through operator/ (59), tint declared at the arm top (59), a `CTrackInfo *` local (64). Earlier: f32a 96 -> 84: the driver's SUiPanel::Init stand-in had this=EDI, list=ESI (the game: this=ESI, list=EDI; the conv line calls both SAME): fixed in the driver, the 10 ESI/EDI rows are gone (96 -> 86; 0xE1CA0 20 -> 12, 0xD8530 -7, 0xDB4E0 -5); both sums are CVec2::operator+= (`anchor += box`, `anchor2 += quot`: 86 -> 84, the AddInto helper is gone). Left: slots only in the vehicle arm (25 rows) + the second box copy's late x store, the inlined Init's byte-store position, `push eax` one row late. Slot map (true offsets): game 0x20 anchor2 | 0x30 anchor, quot AND the event arm's unwritten `base` | 0x38 every CVec2 constructor temporary + the first GetLayoutBoxPos result | 0x50 the second result + tint; ours 0x20 quot | 0x30 first temporary + anchor2 | 0x38 anchor + the other temporaries | 0x48 base | 0x50 both results. One function-scope `CVec2 pt` used as anchor, quot and base gives the game's slots for the whole first block and the event arm (pt 0x30, temporary 0x38) but anchor2 then shares 0x38 and the quotient temporary takes 0x20: 119, not kept; scope blocks, a named box, explicit x/y sums and const-reference results do not move the slots (docs/research/batches/f32a.md). f31a 241 -> 96, insns 341 of 341: (1) the blink-sprite arm is CFeFlashSprite::Init expanded (FlashSpriteInit with pivot (0.5,0.5) and size (0,0), b34 an int local: the game spills it as a dword), the row test reads `Raw<CVec2>(0x2D8 + i*8).x` directly (no CVec2 copy) and the two tail stores go through one `CFeFlashParams *` (`add eax,0x20`): 241 -> 200; (2) the point list is written through `this` with its address taken afterwards: 176; (3) tint/scale/origin and the SUiPanel::Init call in their own block (esc667 scope rule): the game's 0x54 frame, 104; (4) g_audioTime read into a local before the list stores: 96. Left: slot numbers of anchor / the CVec2 temporaries in the vehicle arm (22 rows), this/list in ESI/EDI swapped (10), the second box copy's store order and `quot.x + anchor2.x` operand order (ours loads anchor2.x first; q1-q7 forms in docs/research/batches/f31a.md all worse), the inlined Init's m_35/m_28/m_24/m_36 stores come after pos.x in ours (before in the game), `push eax` one row late. t9 266 -> 241: whole-CVec2 pos/size writes (now inside FlashSpriteInit); esc167: 568 -> 455: the movie choice was inverted (the game plays 0x80 for a locked entry: `if (!IsLocked(sel entry re-read)) m_08 else 0x80`, sete/test from IsLocked), the box position is fetched before the quotients (`CVec2 box = GetLayoutBoxPos(..)`), the two 0x571740/0x571750 pairs are stored as CVec2 copies; the wait loop (esc169: Slot0's done-flag loop, same score as the do-while; at this join head 0x17 stays an immediate in both) and its padded head match except the pad register (game `lea ebx,[ebx]`, ours `lea ecx,[ecx]`). Left: the game copies the box result and the quotient pair into temporaries with integer moves before adding (a by-value sum; CVec2 is align(8), so by-value parameters do not compile: C2719); frame 0x64 vs 0x54: the game overlaps the CVec2/CVec4 temporaries (pt/anchor/anchor2/tint) in fewer slots, so every later [esp+N] differs; prologue, l8/l5 order, call sequence, Init pushes (0x40,0x40,0xFF) and SetupScaled/SUiPanel::Init set-ups follow the game; tried: shared zero/half, operator+ chains instead of box locals, declaration scope of zero/half)
f35a (59, no change; ~55 variants): the second box result stays at [esp+0x48] (zero's / scale's / track's slot) whatever is
tried. Not levers: tint at function scope or in its own block, tint stores after scale/origin or w first, 1-4 extra references
to tint (diagnostic: its count does not rank it against the result), tint from a MakeColour-style inline (frame moves by 8),
a named or reference box with early / late copy (70 / 105: a bound temporary is read from its slot, the game reads through
the returned pointer), zero/half or anchor2 outside the points block (138), quot in an inner block (59), the copy and the
quotient in one comma expression or as two arguments of an inline (VC evaluates the quotient before the call: 125-139).
Reading of the game's order (x and y loaded through EAX at once, y stored at once, x stored only when EDX is needed again):
the copy sits AFTER the quotient in the game's IL and only the loads were pulled up to free EAX, as a by-value CVec2
parameter pair would give (`f(CVec2 box, CVec2 offs)`: both int copies, then box += offs); align(8) makes that C2719 here.
esc209: SetupScaled re-declared (out, anchor, colour, pivot, size, scale) and its stand-in given the real
body (this=ESI, size=ECX, scale=EDI, pivot=EBX): 493 -> 454.
esc504: the call through SatNavSetupScaled (esc500 case 2) gives SetupScaled the game's pivot=EBX (conv SAME):
456 -> 444, 0xDB4E0 1406 -> 1392.
Opens the picker's hand-over: for a vehicle entry a flash sprite and a scaled point list panel, for an
event entry the five track-record blink sprites at +0x1F0 (freed again when the record row is negative).

f33a: ONE function-level point: the vehicle arm's flash-sprite anchor and the event arm's sprite position
(never written on that path, in the game either: it reads the same stack slot, [esp+0x30])

`bool idle = false;`
esc169 done-flag loop (Slot0; the head is a join here, so 0x17 stays an immediate)

m4x: the layout box's position goes straight into the helper's reference parameter

esc198: DB4E0's aligned body calls FeSetPulseRect through this wrapper (no aligned object of its own), so the
three pointer params stay in EAX/ECX/EDX (R11; esc195 wrapper form).

## 0x000DB480 FeBlend

`extern CVec2 g_fe4131C0;`
0x004131C0 (144, 108) (q33x: assets/vehiclelist.cpp's)

The last two steps of the two zooms: the panel at the size `sc`. The unused reference takes the whole choice of the size
(one long expression that assigns sc), so the Lerp results live until the helper is done: in the game each has a stack
slot of its own (m5x: 223 -> 99).

`CVec2 b = at;`
m33x: with `place` below the plain copy gives the game's slots

(q33x) The picker panel's state, in the game's order; zeros written out, as the block at 0x4A1C70 has them.

## 0x000DB4E0 CB3SatNavComponent::Func_DB4E0

FUNCTION: 0x000db4e0 ?Func_DB4E0@CB3SatNavComponent@@QAEXXZ (m49x 91 -> MATCH, 20 builds: the entry's place comes from one inline getter (SPickList5::Position) at all five places, the two point comparisons from CVec2's member operator==; the copy of x at 0xDB641 is the getter's second, equal result. The rest is history. m33x 159 -> 91 with the real GetTrackValue (0x158770, camera/tracktables: writes through a pointer, so its call stays in place). The entry's place is a point of its own (`place`), the box in SatNavArrive copied plainly: every slot is the game's now (89 with the old fitted copy, slots wrong). Left: the first sum loads the box before the place (0xDB5E4), the copy of x (0xDB641), one loop pad. No gain: the x compare through helpers (91-118), the sum written out 111-252. Older, against a wrong stand-in: m20w 95 -> 89, 35 builds: SatNavArrive's own box copied by component; left: its sum lands in a temporary's slot, `b = at` in place gets the quotient's slot (97), a struct of both 91; the copy of x. m9w 95 unchanged, 10 more forms of the x compare (a multiply by one, equal arms, x reassigned, compare helpers) 95-122. m6x 99 -> 95: the panel's two zero points in the
other order. A box of its own in SatNavArrive puts two other slots right but exchanges it with the quotient: 97; ten forms
of `x == g_junctionMarkerPos.x` never copy x. m5x 223 -> 99: both zoom chains are one long
expression handed to a helper that covers the rest (SatNavOutRest / SatNavInRest), and the out arm has a size of its own:
frame 0x74 as in the game, 864 instructions of 867. Left: the box of SatNavArrive and two temporaries exchange slots,
`g_junctionMarkerPos.x == x` copies x in the game (0xDB641), and two
loop pads that follow the size. Older: m4x 237 -> 223: SatNavZoomIn above, the first box
position used without a name, one CVec4 per colour store. Left: 8 rows and the slots (frame 0x64, game 0x74): the Lerp results still
share one slot. Older: l1x 282 -> 237:EventFirstId written out with a
second id at all three places (-38), the list stores through the full path (-5), `tt` after the box sum (-2). Left: 12
unaligned rows and the slots: the game gives each by-value result a slot of its own (0x58, 0x30, 0x20, 0x60, 0x68, 0x70; true
offsets), ours one (0x58); 0xDAED0's last row is the same fault. No effect on that: block scopes, goto chain, `?:`, named /
reference results, an opaque / plain / memory-writing Lerp. j1x 314 -> 282:`tt >= 0.5f` in every arm of both zoom
chains (the game's jb leaves for the last else); ~290 forms of the box point, Lerp results, mode and wait loop: no gain; i8w 314: the 0x20 missing frame bytes are four Lerp / box result slots (0x24, 0x30, 0x64, 0x68, 0x70 in the game, all 0x58 in ours); the zoom chains as `?:`, as inlines with one return per arm, named results: 314-743; i7w 363 -> 314: the first layout box position is a named local; left: the game gives most by-value results a slot of their own (frame 0x74, ours 0x54); ~55 forms, among them unbraced arms, const references, wrappers and one `half` for the arm; i6w 527 -> 363:the three box reads call the plain GetLayoutBoxPosAt (480), `sc = a * b; sc = sc / c;` in two statements, the event arm's flag store in its own break-out block, the real GetTrackInfo in the driver; behaviour: the event list panel's tint.w is 1.0f (0xDC1B8..0xDC1D0), ours was 0; left: the game gives every by-value call result its own slot (frame 0x74, ours 0x54); older: i5w 783 -> 527(484 with g_fe4A1D50 escaped in the driver, not kept: it does not escape in the game and costs 0xDAED0): read again from the game: `anchor` / `size` are two function-level points, the vehicle's anchor is its point plus the layout box (BUG fixed: Init got the unit), the hold arm sits in its natural place, the stream wait is a flag loop, `sc` serves both arms, `box` and the colours are declared, then assigned. With a plain twin of GetLayoutBoxPos (as GetLayoutBoxEndAt; the game keeps XMM1 / XMM2 across the call, so it is no COMDAT) 392: a merge item for screenlayout.cpp. Older: h18w 800 -> 783: the zoom chain's hold arm last; h12w 843 -> 800 (link 811 -> 753): both zoom chains test
`tt >= 0.5f && tt < end` in their second arm (the game's extra jb at 0xDB790 / 0xDBB4D; the 409 misaligned rows of the
old diff came from that one missing branch), `sc` and `s8` are function-level locals, the box point is added in place.
Left: frame 0x54 / 0x74 (one slot per CVec2 temporary in the game), `mode` in ESI. Older: w49p 872 (unchanged): the game keeps the `anchor = box + pt` sum (7 + 5 instructions: pt bounced through two stack copies, the sum stored back, a dead local VC keeps only when its slot is referenced elsewhere) which ours deletes; tried w49p: all 15 positions of carCount / l8 / unit among the six leading locals (872-916, none better), `pt`/`anchor` as declare-then-assign (914 / 872); conv lines agree (GetTrackInfo / GetTrackValue show DIFF(stack?) only because the stand-ins read one of the two dwords of the 64-bit id); older: w12a 1392 -> 886: CVec2 operator forms (`unit = CVec2(a, b) / Raw<CVec2>(0x18)`: the scale at this+0x18 is a CVec2 read by reference, so the divisor is a memory operand; `sz = sc * K / Raw<CVec2>(0x18)`, `s8 = CVec2(a, b) * k`, event blink `sz = CVec2(..) * 0.6f / ext`), `half` built per call site, locals declared region/pos/id/unit/l8/carCount, `.colour.v = c.v` (the CVec4 operator= copy ran out of the inline budget), the g_fe57173C pairs stored as CVec2 copies, the cycle stores before the box call; behaviour fixes: locked entry -> movie 0x80 (was inverted) and the early return when g_fe4A1D50 is null. Left: frame 0x54 vs 0x74 (the game keeps `unit`'s operator temporary and the dead `anchor` sum, a2/pt2 CVec2 temporaries in more slots), the game keeps `mode` in ESI and reloads g_fe4A1D50 (escaping it in the driver drops the 0x158840 call: 1059), the dead `anchor = box + pt` is not kept; earlier: convention (this on stack, ret 4), `and esp,-16`, 35-call sequence follow the game; frame 0x74 equal; game pushes ebx/esi/edi at entry and loads its early locals (region, id, unit, car-slot count) up front while ours shrink-wraps and loads them lazily; tried: a GetLayoutBoxPosAt plain twin (R6e; no help, dropped: 0x158840 matches as the header inline's out-of-line copy) (opaque in the harness) for the out-of-line 0x158840, CVec4 scoped in a block)
Per-frame step of state 3. A vehicle page scales the point list panel in from the previous entry's
position (time since the pick against 0.5 / the phase ends), and once the loader is ready fades the
panel and shows the entry's pulse rect; an event page blinks the track-record sprites (five rows at
+0x1F0) and re-targets the list panel when the entry changes.

`CVec2 place;`
m33x: the entry's place is a point of its own, not `anchor` again

`place = pl->Position();`
m49x: the getter at all five places, no x / y locals

j1x: the lower bound in every arm (0xDB790 -> 0xDB853)

Init(anchor = EDI, pivot = ESI, size = ECX): the size is `sc` (0xDBD84), the anchor the entry's point plus the
layout box (slot 0x40, stored at 0xDB5B6; i5w: until then this passed the unit); the pulse rect's anchor is the
entry's point pt2 (EDX, 0xDBDE6), its size the unit. Earlier drafts had both crossed: the Crash Nav event
screen drew this marker 300-500 px wide over the top-left corner.

`CVec2 scale(0.0f, 0.0f);`
m6x: before `origin`, as in the event page (99 -> 95)

`static float s_maxScale = 0.5f;`
0x0041A4A8 the cap of the entry's size (q33x: it lies among the function statics)

l1x: EventFirstId written out with a second id (282 -> 244), as in Func_E0740

the game stores 1.0 in all four components (0xDC1B8 .. 0xDC1D0, XMM7); w was 0 here until i6w, which made
the event list's panel invisible

`AssignRef(box->invSize, CVec2(1.0f / size.x, 1.0f / size.y));`
k1t: through a pointer, 21 -> 8

## 0x000DC3E0 CB3SatNavComponent::Func_DC3E0

FUNCTION: 0x000dc3e0 ?Func_DC3E0@CB3SatNavComponent@@QAEXXZ (MATCH since k1t: 40 -> 21 with the real SetText in the driver, -> 0
with the last panel's +0x20 and +0x28 / +0x2C stores through pointers. History: i7w 149 -> 40: the vehicle arm's scan uses `found` itself (48), the +0x23C image's +0x34 after both uv corners; left: XMM3 / XMM4 swapped (kBarBase), the last panel's +0x20 / +0x28 stores; i6w 191 -> 149:the title text read into a local before PickSetText; left: XMM3 / XMM4 swapped (kBarBase), +0x34's place in the fourth sprite; older: i5w 1154 -> 191,1001 insns both: (1) the layout: the panel's
+0x2C is an INTEGER 0; one more use of the zero in EBX joins the two zero webs, the edge from the event arm gets its own `xor ebx,ebx`
block and the join moves up behind that arm (888 -> 414); (2) one `found` for both arms, `pick` for the vehicle arm's second scan, both
status tests through PickStatus / IsEntryLocked on the indexed member (1154 -> 888); (3) colours declared, then assigned (frame 0x48);
(4) all arguments of a sprite's set-up as temporaries of one inline (414 -> 316 -> 265); (5) AssignRef on five stores. Left: the vehicle
arm loads `found` before its -1 test (game: compares the slot), XMM3 / XMM4 exchanged in the last sprites. Older notes: h12w 1154 kept: the game places the join (Min(sel,
5), the hidden-entry loop's head) right after the event arm and the vehicle arm behind it, jumping back; none of 15
layouts (goto join, do/while(0), switch, a show-style `arrows` flag, tail in a helper or in both arms, scans as
inlines with one or two returns) gives that. A second `if (m_isVehicle)` around the vehicle arm scores 969 but the game
has no second test: not kept. Older: w49p 1181 -> 1154 (`int l0f = layer + 0xF;` declared first: the seven layer sums then come out in the game's order (+0x10, +0xA, +0x11, +0x12, +0x13, +0xF, +0x14: the whole prologue now matches but for slot offsets; the 42 one-item moves of that order are all >= 1154); left: frame 0x58 vs 0x48; the node's second store group (pos, size, colour through `active`) is stored size/colour first and the zero pos pair next to the `p` store, the game stores it in source order (`CVec2` / one-statement forms of the pos, size and p stores: identical or worse, 1192); layout as below) older: w41b 1192 -> 1181 (insns 1001 game / 998 ours, skeleton 370 -> 369): PickAddChild in the HudAddChild store order (parent, pos, `block++; n = block`, size, colour) gives the game's first store group exactly (1192 -> 1181); Place with CVec2 temporaries is neutral here (all-constant / kBarBase operands). THE DOMINANT DIFFERENCE IS LAYOUT (about 270 `moved` rows): the game's order is [non-vehicle scans][join: `sel = Min(sel,5)` + the free loop head][vehicle arm][arrows][free-loop bodies][sprites]; the vehicle arm jumps BACK into the join (`jle +0x2cc` after the arrows test, `jmp +0x2ce` after them) and the free loop's bodies sit after the arrows; ours is [scans][vehicle arm][join at +0x696]. Tried in a toy TU (build/agent_w41b/toy*.cpp, XDK cl /O2): an if/else with a loop-bearing shared tail in either arm order, an out-of-line call at the head of the second arm, the tail duplicated through a `__forceinline` helper in both arms (no tail merge): all give [arm][arm][join]; one `found` variable shared by both arms (`sel = found` copy at the end of each, as the game's `mov edx,[esp+8]; mov [esp+8],edx` suggests): skeleton 439 (worse); a goto-based [A][join][goto tail][B][goto join] layout (not kept, plain-source rule): 936 insns, score 1760. Open: what source puts the join between the two arms. (older: w38 1209 -> 1192 (w37a landed 1391 -> 1209)): the node's eight pos/size/colour stores are written through `CGt2dFrame *active = (CGt2dFrame *)Active()` so the AddChild copy of them is not deleted as dead (the game keeps both groups; see Func_D8530); tried w38 (worse, reverted): `if (m_isVehicle) { B } else { A }` for the scan arms (1460: the game's `test al,al; jne B` is the then-arm-first layout already); left: the game's join (`sel = Min(sel, 5)` + the free loop) sits right after the non-vehicle arm with the vehicle arm placed after it, ours puts the vehicle arm first and jumps to a later join (ours `jne +0x2d3` / `jmp +0x696`); the game's `IsEventLocked` second `cmp eax,-1` after the PickStatus branch is folded away in ours; esc174: Min_114E0 stand-in clobbers like the COMDAT original, 1458 -> 1393)
Oldest note (long before the match): the control flow, both Min calls, the null-block free-list pops, the entry/arrow/free loops and the
seven sprite set-ups follow the disassembly, and the convention (this=EDI, and esp,-16) agrees. Differs: frame
0x78 vs the game's 0x48 (ours keeps separate slots for the SetText pivot/pos and the Place temporaries, the game
overlaps them in [esp+0x38..0x4c]), so every [esp+N] after the prologue shifts; the inlined AddChild stores the
parent after `add eax,8` (game: [eax+0x50] before it); the scans keep profile in a register where the game
reloads it from its spill slot and compares a loaded movsx value; the sprites' constant loads are scheduled
differently. Tried: AddChild/Alloc free-list pops with and without the null early return (the early-return form
matches the game's `xor eax,eax; jmp`), Place with named locals, pointer-walk scans with an int status local.
Opens the picker's page: roots the node tree, builds the entries of the current row (selecting the entry to
show, scrolling to it when it is beyond the sixth), and allocates and fills the seven chrome sprites (strips,
panel images, title text, label box and the highlight bar).
TODO(merge): the sprite pointers at +0x230..+0x248, +0x78C (entries per row), +0x8DC/+0x8E5/+0x8E7 are raw.

`if (found == -1) {`
i7w: `found` itself, as in the event arm: no local for the second scan (149 -> 48)

i6w: the text in a local first (191 -> 149): the game stores the two points after its load

`const unsigned short *title = g_textBank->strings[g_pickTitleText[m_pos + LayoutBase(g_screenMgr.m_s0CE0.m_08)]];`
m18w: 0x55A078, the region the picker was opened for

## 0x000DD250 CB3SatNavComponent::Rebuild

esc410 (154 -> 74): AllocEntryBlock's pop is its own inline TakeEntryBlock returning 0 on an empty free
list (the game's `xor eax,eax; jmp` arm) with list->used in a local and the empty test first.
h1i (74 -> MATCH): both {sel, count} writes through SPickRange::Set. The store through the inline's pointer
keeps the second loop's `cmp [count],0; jbe` guard, and the 6 passed to the last Set shares EAX with `i = 6`.
FUNCTION: 0x000dd250 ?Rebuild@CB3SatNavComponent@@QAEXXZ
Rebuilds the entry sprites: frees every entry's blocks, builds all twelve entries fresh (so
their bars are set up), then frees the extra six again and restores the selection.

## 0x000DD850 CB3SatNavComponent::Func_DD850

FUNCTION: 0x000dd850 ?Func_DD850@CB3SatNavComponent@@QAEXM@Z
(esc198 72 -> 12: the colour loop reads the entry's +8 sprite, the game's `lea eax,[esi+0xac]`; esc236 12 -> 6:
the driver no longer escapes g_fe4A1D68 (write-only in the game), so its store sinks past the loop-guard compare;
6 -> MATCH: the MATCH_VOLATILE read of dt, see below.)
Moves the highlight to the newly selected entry (cue sound once), resets the entry flash colours
and, while the intro timer runs, ramps the selected entry's +0x2C value.

MATCH_VOLATILE: the game loads dt first (`movss xmm0,[ebp+8]; addss xmm0,[esi+0x70c]`), M5's field-first
case with a stack param; every plain form loads the timer first: `dt + timer`, `timer + dt`, `timer += dt`,
`v = dt; v += timer`, `dt += timer; timer = dt`, a dt copy local, the sum through a second lvalue form
(worse, 23), `if (timer < 0) return;` (esc198, esc236).

## 0x000DD9C0 CB3SatNavComponent::Func_DD9C0

FUNCTION: 0x000dd9c0 ?Func_DD9C0@CB3SatNavComponent@@QAEXXZ
esc398 129 -> MATCH, behaviour fix: the 0x248 block is freed from layer + 0x13 (the game reloads the l13 spill
into EBP for that Free's ECX), not layer + 0x10; the EBX/EBP swap below came from that one wrong argument.
(history: esc169: 133 -> 129, the wait loop as Slot0's done-flag loop gives the game's `mov edi,0x17; cmp [g],edi`; only a `lea ecx,[ecx]` head pad is left there, from the register differences in front (esc166); esc167: 141 -> 133 with the esc164 do-while; structure, prologue sums, spill slots and all free blocks match; the callee-saved homes differ: the game keeps the zero in EBX and layer+0x10 in EBP, ours the reverse, which shifts every later register; tried: named sums in the game's lea order, sums declared in reversed order (fixed the spill slots), g_feHeapLayers-based inline free, no layer local)
Tears the picker's sprites down (p452):clears the layer modes, frees the root sprite and the
heap blocks of the bar, flash and entry sprites, then (once) stops the movie and waits for the
loader to reach state 0x17.

`g_feFade.m_texDict.Free(l13, Raw<void *>(0x248));`
esc398: layer + 0x13 (the game's ECX = the l13 reload), was l10

`bool idle = false;`
esc169 done-flag loop (Slot0)

The free-list pop of CFeTexDict::Alloc (0x1C6850) expanded in place (Alloc itself is called out of line
for the first two layers of Func_DDCF0 and inlined for the other three).
esc557: render2d/batch2d's FeMoveBlock form (early `return 0` on an empty heap, `used` read once, b->next stored
in both arms): the game's `xor eax,eax; jmp` null path and its two link tails.

Makes a sprite the 3D view's closing quad: its draw callback ends the front-end view (FeEndView 0xFAC70).
g12: a helper of its own. Taking FeEndView's address in Func_DDCF0's own body, next to that body's CVec2 /
CVec4 objects, is an aligned call edge (R7c) from a forced-alignment caller: in the whole-program link it
put the EBX records of FeViewPassA 0x41480 / FeViewPassB 0x41EC0 on the stack (R7a) and cost FeEndView and
FeViewDrawPasses 0x42AD0 their matches. The game's passes take the record in EBX.
m10l / m10w: matching: this helper also fills the quad, through four inlines that must stay four different
functions, each with a CVec2 of its own. That gives FeEndView 0xFAC70 its register pushes at entry, as in the
game (20 -> 0 in the whole-program link).

`CVec2 *sz = &quad->size;`
esc628 (esc612's size pointer): 92 -> 84

esc557: 279 -> 92: AllocInline's pop rewritten as render2d/batch2d's FeMoveBlock (an inline with an early
`return 0`: the game's `xor eax,eax; jmp` null path, `cmp eax,edi` zero register and two link tails all
match now); AllocInline(layer, parent) vs (parent, layer): same 92. Left: frame slots (game parent at
[esp+0xc] and the list temp at [esp+0x18]; ours 0x10/0x20, one slot more below), and the SIB order of the
layer address ([edx+ecx+4], ours [ecx+edx+4]: the 0x1C6850 Alloc residue). esc628: 92 -> 84 with a size
pointer for the quad; the SIB order did not move with a `layers` local or a copy of the layer param.
w25c: 84 -> 60 by declaring the quad's `uv1` BEFORE `uv0` (the game's stack pair order: uv1 at [esp+0x20],
uv0 at [esp+0x28], copies uv0 -> quad+0x20 first). Left: 48 stack-slot rows: the game keeps the backdrop
helper's `anchor - pivot` sum in its own pair ([esp+0x18], size at 0x10 sharing the dead parent slot,
pivot 0x20, anchor 0x28) where ours folds the sum into anchor's pair (0x28) and puts size at 0x18; tried:
`spr->pos = anchor - pivot` / named `CVec2 pos` local / size declared first (all 84 or 60, no slot change).
CFeTexDict::Alloc 0x1C6850 with the layer as the first parameter (m9h, defined in src/hud/hudscore.cpp; /OPT:ICF folds the two bodies).

## 0x000DDCF0 CB3SatNavComponent::Func_DDCF0

FUNCTION: 0x000ddcf0 ?Func_DDCF0@CB3SatNavComponent@@QAEXXZ (MATCH m42x 2 -> 0, 1 build: the first loop calls CTexDictNodes::AllocNode(layer, parent):
arguments are set up right to left, so the parent is loaded and pushed before the layer sum takes EAX. History: m35x 2 unchanged, 6 builds: the layer sum or the parent under a name in the loop, a layer counter, a dead read of the parent. m13w 2 unchanged, 11 forms: equal arms on parent, layer, slot and result, in and before the loop, 2-205. m10w 2 unchanged, 8 forms (parent volatile, equal arms); the quad is filled by FeEndViewQuad. m9w 2 unchanged, 10 forms. i3w 48 -> 2: each pair of sprites is a loop of two that
VC unrolls: all slots and SIB orders follow. Left: `parent` goes through ECX in the Alloc loop, the game's through EAX (20
forms of the loop, the locals' order and a wrapper: all 2; CFeTexDict::Alloc's parameter order is settled, esc621).
i1w 60 -> 48: the quad's four points built before
its first store, so all four are live at once and the frame has the game's four pairs. The helper's code is SetImage
0x1C19A0 inlined with a zero pivot; written that way it is the same code. Left: the helper's sum shares off0's slot
(26 forms) and the layer address SIB order. h6w: 13 more forms of FeBackdropSprite (assigned pivot, blocks, size built last), 60 / 109, none better. w32e 60 unchanged, 48 of 56 rows are one slot permutation in the four inlined FeBackdropSprite blocks: the game has FOUR CVec2 pairs (size [esp+0x10] sharing the dead parent slot, `anchor - pivot` sum [esp+0x18], pivot [esp+0x20], off0 [esp+0x28]; pivot = off0 is the int copy movss [0x28] -> [0x20]) where ours has three: the sum shares off0's slot (0x28) and size sits at 0x18, i.e. the game's off0 is still live when the sum is stored; `CVec2 pivot = anchor` with no off0 local: identical code (60), so the lever is a later use of the zero pair, not its name; score 92; prologue, frame (0x24), both Alloc calls, the Alloc loop and the 5-store uv copies match; differs in: the inline free-list pops (game keeps a zero register in EDI and compares `cmp eax,edi`; ours uses test and a different list/heap register), the pivot-copy temporaries of the backdrop sprites; tried: parent as local with &g_feTextureId escaped, layer sums in game order, int-wise uv copy, pivot copied through a second CVec2, i++,slots++ loop)
Allocates the picker's five sprites (layers +0, +1, +2, +3 and +10), fills the four backdrop images for the
current region and the full-screen fade quad, and clears the clocks (this=EAX; and esp,-16 frame).

i3w: every pair is a loop of two, which VC unrolls (48 -> 2)

`(&Raw<CFeSpriteDef *>(0x204))[i] = ((CTexDictNodes &)g_feFade.m_texDict).AllocNode(i + layer, parent);`
m42x

esc683: the RESOLVE cue through an inline candidate. Func_DE220 is an aligned frame; its direct calls took
FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 2; stubbing named this function).
esc568's rule. The Play calls of this file go through sfxplayer.h's SfxPlayInline for the same reason.

## 0x000DE220 CB3SatNavComponent::Func_DE220

FUNCTION: 0x000de220 ?Func_DE220@CB3SatNavComponent@@QAEXM@Z (h3s MATCH 33 -> 0: only the harness was wrong, SetImage's stand-in pinned uv0 and the UV locals escaped. History: w10c 1537 -> 387 (w9c) -> 33: SetImage's pivot/size/pos/colour are per-call locals (SetBackdrop helpers, colour first, then size, pivot, pos), ZoomUV is `uv0 = c - c * s; uv1 = c * s + c` with c read from a separate `centre` local (frame slots the game's); w10c: the six-sprite colour groups of cases 10/11/default share one block-scope `CVec4 c` (slot 0x30), the first arm of each merged-tail pair (cases 1/5/7) ends `{ phase = N; return; }` so the late cross-jump keeps its copy and the later arm (2/6/8) jumps back, cases 3/4/7 name the zoom factor (`float zs = d + 1.0f`; case 4 also `zx` before the first zoom); left: case 0's first ZoomUV operator temporaries sit at 8/0xc where the game has 0x10/0x14, the m_region*8 index load is scheduled between the centre multiplies in the game (4 moved rows + 3 operands at +4e..+74); tried: function-scope pivot/size/pos, a named `half`, a CFeUVRect uv struct (frame 0x38), one function-scope `CVec4 c` for all SetSpriteColour (frame 0x58), texA/texB before centre (122), `int region = m_region` first (143), a `tex` local, `now` local, `!(t < K)`, swapped case order; permuter 420 s / 812 variants: 33 -> 33; w11a: case-0 `zs` local, `a` computed after the zoom, block-scope uv0/uv1 in case 0 (120) or in every case (225), texB first (371-379) / texA before centre (110) / texA,texB before centre (122), `region2`/`const int *tp`/2-D index for the tex index (67 / 67 / 33 same code), `centre` assigned instead of copy-initialised (33 same code), permuter 200 s / 280 variants: 33 -> 33; case 0's `a` is not the cause: with `a` dropped the r_cs1 temps still land at 8/0xc; f1b 33 -> 33 (docs/research/batches/f1b.md): ZoomUV reads `centre` directly (the `c` copy was redundant, same code); case 0's odd slots exist only because case 4's `fade` has a stack home at 0x8 (without it case 0 packs like case 1): its temporaries take free homes in the order uv1/centre 0x18, uv0 0x10, fade 0x8, new, and ours never lends uv0's home 0x10 to the first product; the top block differs by the order of the r -> centre copy (game load x, store x, region load, load y; ours load x, load y, store x); tried without gain: centre as a reference to the temporary (451), built from two float products (435, centre enregistered), through an inline helper, const, direct-init, the centre / tex statements after the blanking block (188 / 139), case 0's zoom written inline, the zoom factor by const reference; f5d 33 -> 33: ZoomUV as a macro (346: the factor expression is evaluated per use), a named `CVec2 half = centre * s` in ZoomUV (33, same code: the T1 copy IS a named local's), the first product assigned to uv1 (`uv1 = centre * s; uv0 = centre - uv1; uv1 = centre * s + centre`: 180, centre and uv0 swap homes))
Per-frame intro animation of the picker (this=ESI, t=XMM0; and esp,-16 frame): advances the clocks, blanks
the sprites, then by phase (+0x21C, 0..11 through a jump table, past it the outro) zooms the backdrop
images in and fades them, cueing the sounds, and moves to the next phase when the clock passes its time.

`list->used = block->next ? block->next : 0;`
i4w: the null test sets the ECX / EDX order of the push

## 0x000DF6E0 CB3SatNavComponent::Func_DF6E0

FUNCTION: 0x000df6e0 (i4w 16 -> MATCH: the null test in FreeBlock's unlink. Older: w2b: permuter 16 -> 1 with the 0x208 `= 0` store moved out of its if (unconditional: a null stays null, but it writes where the game does not), `int off20c = 0x20C;` for the 0x20C slot (a literal offset lets the 0x20C test rise above the 0x208 store) and `layer2 = layer10;` before the 0x218 free: the code is then the game's except that `je` lands on the store instead of past it; with the store inside its if (the game's form) the tail takes EBX (`lea eax,[ebx+edx]`, 16) again, and a DropPickBlock(void **slot, int layer) forceinline helper for the four slots is 172 (this arrives in EAX); esc394 121 -> 16: the fourth block is `layer2 + 1` (the game builds it from the spilled +2 sum: mov edx,[ebp-4]; shl; [edx+eax+0x10]), which also fixed the +2/+10 spill order; the layout point is LayoutPointOff (shl eax,2; [eax+abs]); left: LayoutBase's result takes EBX (coalesced with the zero register: case 0/default reuse it, lea eax,[ebx+edx]) where the game has its own EAX with `xor eax,eax`; esc396 tried (all keep the EBX coalescing): `int base = LayoutBase(..)` local (18), `int base = 0; switch {case 1/2}` init form, `int pos = m_pos` read first (16), `m_pos + LayoutBase()` operand order, int stores for the float zeros; earlier tried: spilled locals declared top/first-use, swapped declaration order, own forced-inline FreeBlock copy)
f38e (16, nothing moved; 7 variants, build/agent_f38e/df6e0a.py): the residue is LayoutBase's `base = 0` taking
the entry zero register (EBX) where the game makes a fresh `xor eax,eax`: the same zero-register reach as
FeFindRowSource 0xE4E10 (there ours keeps EBX busy where the game frees it). Slot pointer locals in every block
259, in the 0x208 block 55, in the 0x20C block 71, a `layer1` local 149, a `void **slots` view of the four
pointers 16, an int null store 16, mode cleared after the free 68.
Hands the picker's sprite blocks back to their heap layers (m_layer .. +3, +10) and parks it at
the current layout point.

esc682 (esc568 wrapper; stubloop on WStrFormat 0x1B2FF0's EBX named Func_DF960, which holds CVec2 locals):
its FormatInt 0x589E0 call goes through an inline candidate.

## 0x000DF960 CB3SatNavComponent::Func_DF960

FUNCTION: 0x000df960 ?Func_DF960@CB3SatNavComponent@@QAEXXZ (m9w 6 -> MATCH: the count text's address in equal arms on its format string (the string pushed first, then the address, as in the game). i4w 8 -> 6:the reverse flag through a named pointer. i1w 114 -> 8: m_layer read at every sum, l13 after
the root load; the kind test in the if itself, no pointer; the lock test unsigned (SatNavEventLocked), so the second -1
test stays; `zero` in a block that ends before the last slide and q one sum (q's temporaries take zero's slot, 36 -> 28);
the badge texture escaped in the driver (28 -> 8). Left: the SIB order of the two g_pickReverse byte loads and one
push / lea pair at the FormatInt call (25 forms of each: same). Older: h11w 301 -> 114: the kind test as `if (mode == 0x2F && ev) .. else if (mode != 0x2F && ev) .. else ..` (301 -> 182; the gotos hid it), both layout points through LayoutPointOff, i before p in the loop, the icon as a named pointer; left: the layer register in the prologue, the second `cmp esi,-1`, the 0x2F compare in memory; older: w51h, 306 unchanged: the prologue's layer register (game: layer stays in ECX, l10 is a last `lea eax,[ecx+0xa]`; ours `add eax,0xa` in place) is the same code with l10 as a named local or written `layer + 10` at the Alloc (306 both); w19d 330 -> 310: the final slide-in vector is `q = CVec2(q.x + w, q.y)` assigned back into q (the game builds the sum in a temporary and copies it into q's slot, as 0xE0250) instead of a new `CVec2 v`; left: the game's q shares the zero pivot's slot ebp-0x40 (ours -0x30: a block scope for `zero` moved the zero to -0x38 and scored 328, so the sharing is not plain scoping), the game's SetImage uv0 sits below uv1 (-0x38/-0x30; ours reversed: a function-scope uv0 shared by both arms 342), the kind/event registers, the game's second `cmp esi,-1` (an `IsLocked`-style forceinline helper in front of EventStatusOf: same 330); earlier: convention (this=EAX, caller-pop), prologue, title/caption section, jump table and every callee set-up match; differs in frame 0x3C vs 0x44 (the game keeps the zero pivot at ebp-0x40, ours ebp-0x38), kind/event registers (game: kind=EDX, event=EAX; ours swapped), the game keeps a second `cmp esi,-1` before the status read that ours folds, and the textBank string-load register names; tried: nested if for the unlocked test, EventStatusOf forceinline helper, ev/kind declaration order, GetLayoutPoint inline copies, slot-2 pointer view)
Builds both slide slots of the picker for the current layout row: the caption and the
event-kind / count text sprites of the first slot, the number sprites and icon of the second.

`char *reverse = &Raw<char>(0x4C);`
i4w: the pointer first (SIB order of the table load)

m9w: the equal arms change nothing at run time; they count one use of fmt more, and its push then stands
behind the address of the buffer, as in the game (6 -> 0; without them, or on the string itself, 6 / 28).

esc44: Func_DF960 is called through a wrapper holding no aligned object (the caller below
holds CVec2 locals, which would move the callee's `this` to the stack).

## 0x000E0080 CB3SatNavComponent::Func_E0080

FUNCTION: 0x000e0080 ?Func_E0080@CB3SatNavComponent@@QAEXM@Z (h15w MATCH 84 -> 0: GetLayoutPointAt has a third parameter it does not read, and the address the game stores before the calls is &m_isVehicle passed for it; the open questions below are answered by that. h1i 146 -> 84: the shifted points are `GetLayoutPointAt(..) + CVec2(width ratio, 0.0f)` temporaries passed by address. The reverse arm's `push ecx` + `add esp,8` is the stack alignment pad (ours has it too), not a second argument as read below; still open: the dead store of &m_isVehicle to [ebp-0x1c] before the first GetLayoutPointAt of each arm. Before h1i: the body shape follows (EBP frame, ClampF spill pattern, four calls of the plain GetLayoutPointAt 0x1587E0 (R6e, esc41)) but LTCG keeps the declared convention here (this EAX copied to ESI, dt on the stack, ret 4) where the game has this=ESI direct, dt=XMM0, caller-pop, so every register/offset after the entry differs; tried: dt + timer, ternary clamp, CVec2 instead of CVec4 caller frame, slot declaration order. esc198 178 -> 156: the convention is the game's now (this=ESI, dt=XMM0, caller-pop) with `float t = dt; t += Raw(0x708);`: with `dt + timer` or `timer += dt` LTCG makes dt the memory operand of the addss, so dt stays on the stack (R2); left: frame 0x18 vs 0x20, the game stores `&m_isVehicle` (lea [esi+0x8e6]) into the high half of the first GetLayoutPointAt result slot and pushes it again in the reverse arm (an unexplained extra argument or dead copy), shifting the later slots; tried: timer += dt, dt += timer, hi-bound local (all 178); esc403 reading (no edit): in the reverse arm the game pushes 0 (FeSlotSlideFrom's flag), then `lea ecx,[esi+0x8e6]; push ecx`, then the index, calls GetLayoutPointAt and pops BOTH with `add esp,8`, so &m_isVehicle is a second stack argument of that 0x1587E0 call (the callee reads only [esp+4]; esc384: an unread arg LTCG keeps = a by-value aggregate or a different declaration of the callee at this site), and in the first arm the same value lands in the result slot's high half instead of a push: lead = a GetLayoutPointAt overload/wrapper with an extra unread argument used only by this function; esc404 reading (no edit): in BOTH arms the first GetLayoutPointAt call is preceded by a store of &m_isVehicle into [ebp-0x1c] = the high half (y) of that call's own result slot [ebp-0x20] (a dead store the callee overwrites; the slot escapes to the callee), and the reverse arm additionally pushes it as a second cdecl argument popped with the index (add esp,8); the later GetLayoutPointAt calls in each arm have neither, so it belongs to the `&GetLayoutPointAt(..)` temporaries passed to FeSlotSlideTo/From, not to the callee: look for a temporary whose initialiser writes a pointer into its second dword before the call (e.g. a CVec2-sized struct temp built from `{x, &m_isVehicle}`-like code, or a by-reference default argument))
Advances the picker's reveal timer (+0x708, clamped to 0..1.2): below 0.4 it only runs the
early phase (E09F0); after that both slide slots follow the current layout point, the first
one towards it and the second one away from it, by u = (t - 0.4) * 1.25.

esc236 R11 forwarders (esc195 form): E0250 is W (its CVec2 locals) and E1F10 holds a CVec2 too; a direct call
from such a body moves the callee's EBX `this` to the stack (E0740: game this=EBX direct).

## 0x000E0250 CB3SatNavComponent::Func_E0250

FUNCTION: 0x000e0250 ?Func_E0250@CB3SatNavComponent@@QAEXM@Z (MATCH since m22w, 11 -> 0: a dead copy of ClampF * kPickScale and EventFirstId in front, see the body; history: m9w 11 unchanged, 14 forms: a multiply by one, equal arms on the clamp result, kPickScale or its address, volatile kPickScale, a BLOCK_BORDER all the same. h1i 30 -> 11: both blocks compute u in one expression and the second adds a named CVec2 shift to q. Left: the first block's `u * kPickScale` loads kPickScale first (the game u); 24 forms give 11 or 17. Before h1i: 30; w2b permuter: the second block's tail duplicated in an always-true `if (a) {T} else {T}` (a is &this->m_40) scores 11, NOT kept (not plausible source; the block layout it changes is the lead); left: the first block's `u * kPickScale` loads the constant first (game `movss xmm0,[u]` hoisted above the EventFirstId `test ecx,ecx`), kPickScale * u / ClampF()*k / split declarations all 11; esc236 101 -> 36: convention and frame are the game's now (this on the stack -> EBX, dt XMM0, ret 4, E0740 called with EBX direct): E0740 through the PickE0740 forwarder (R11 wrapper), E1F10's call through PickE0250, CONV_STACK_THIS, the slid value in a new local `e` (reassigning dt kept dt on the stack), `b` declared after the first block, `q = CVec2(q.x + w, q.y)` (the game's temporary copied back into q's slot), FeSlotSlideFrom __stdcall; left: two loads in the other operand order (`u * kPickScale`: game loads u first; `q.x + w`: game loads q.x into a new register); `*(MATCH_VOLATILE float *)&q.x + w` gives 17 but no MATCH (not kept); tried for u: `kPickScale * u`, `u *= k`, `ClampF() * k`, a reference, a volatile read (43); earlier esc198: CVec2 locals in helpers, driver helper drops)
f40b (30, no change; docs/research/batches/f40b.md): two basins only. 30: `w + q.x`, a `qx` local, the product in
a second local `c`/`u` (block 1 or both), a PickReveal(e) forceinline for both blocks, a named `s0` sprite
pointer, `CVec2 r(..); q = r`, kPickScale as an extern (escaped or not), start/timer declaration order. 36: w
written inline in the CVec2(..), a ShiftX(const CVec2 &, float / const float &) forceinline. Worse: `q.x = q.x + w`
54, the track point kept as a pointer 67, w computed before q 103.
Advances the picker's reveal timer; before g_fePickStart only the early phase (E09F0) runs,
afterwards the two slide slots are moved to the current event's track point (the second one
beside the first slot's sprite), by u = clamp(t - start, 0, 0.8) * 1.25.

m22w: never runs. VC numbers the operands of an inlined expression at its first expansion: with this one in front,
the first `u * kPickScale` below loads u first, as the second one does (11 -> 0). Both inlines are needed.

## 0x000E0740 CB3SatNavComponent::Func_E0740

FUNCTION: 0x000e0740 ?Func_E0740@CB3SatNavComponent@@QAEXXZ (MATCH since k2x, 2 -> 0: the profile pointer is set once before `sel` and read again after the call, which makes it the index register of `[sel + profile + disp]`; history: i8w 21 -> 2, in the whole-program link 51 -> 32: the selection read into a second local in front of FindEventVehicle; left here: the base / index order of the two profile loads. The index written out again at its uses after the call scores 0 in the harness but 116 in the link, where it is loaded again: not kept; earlier: h8w 27 -> 21: the driver has the real EventKindText. 71 forms of the status / locked chains: none removes the jump past the second compare; h1i 107 -> 27: the badge's uv / size points in their own block (frame 0x30), the reward id tested as one __int64, the lock test's entry compared unsigned (two compares as in the game), `zero` declared after the texture id, g_feTexture464514 escaped in the driver. Left: ours jumps from the status branch's -1 arm past the second compare with its own `xor cl,cl` (every later branch target is 2 off), the SIB order of the two profile reads, one `shl ecx,4`; tried: status and lock as inline helpers with int / unsigned / reference parameters, ternaries, `entry < 0`, `~entry == 0`. Before h1i: esc585 255 -> 173: the shared EventFirstId
written out in the body as `id = g_events[..]; first = id < kNumEventGroups ? g_eventGroups[id][0] : id;` (the
header helper stays: changing it lost 0xE27E0, esc584); the ternary straight into GetEventTrack(..) 295, the
two lines above the root load 192; esc377 272 -> 255: status and locked as
two separate `entry == -1` / isVehicle if-chains (the game tests `cmp esi,-1` twice), not one merged chain;
esc236 300 -> 281: this=EBX direct now (E0250 calls it through the PickE0740 forwarder; the driver's own CallE0740 site is gone, the game has one caller); left: homes/frame (ours 0x38 vs 0x30) and the prologue's lea/spill schedule; before: the game has this=EBX direct (never saved), root=ESI, slot=EDI; ours this=EAX copied to EDI, slot=EBX, three saves, frame 0x3c vs 0x30; control flow and callees follow the disassembly; tried: slot-twice stand-in for FeSlotSlideTo (slot lands in ESI not EDI), extra live local in that stand-in (this went to the stack), a direct ALIGN_PROVIDER caller helper)
Builds the picker's first slot for the current event (cue, track point, event-kind caption), and
for a locked-in career event with a reward vehicle the second slot's badge sprite.

`CgsID id = g_events[Raw<int>(0x300)];`
esc585: EventFirstId written out as a ternary (255 -> 173)

`CVec2 &s_pos = TrackPointSlot();`
b4x: GetTrackPoint's own static (0x7547F0), not a second one

i8w: a second read of the selection, in front of the call, used by the later tests: the second -1 test stays (21 -> 2).
Read after the call instead it scores 0 here, but the whole-program link then loads it again (116 there).
k2x: `profile` gets its first value before `sel` does and is read again after the call: the variable defined later
is the base register of `profile[0x386 + sel]`, the earlier one the index (2 -> 0).

`if ((unsigned)sel == 0xFFFFFFFF)`
h1i: compared unsigned here, signed above (107 -> 58 with the block below)

## 0x000E0CA0 CB3SatNavComponent::Func_E0CA0

FUNCTION: 0x000e0ca0 ?Func_E0CA0@CB3SatNavComponent@@QAEXXZ
MATCH since esc305 un-escaped the driver's never-address-taken globals. Older notes: (esc288 16 -> 8:the offset pair stored through a
`CVec2 *off` view like the scale pair (the +0x20 store now lands before the second cvt); left: only the dead [ebp-0x10] copy
of the second lookup's x, which the game stores right after +0x24 and ours after the g_fe4A1D64 store; tried (esc288): off view
declared at the top (8), `= CVec2(nx, ny)` (30), off->y computed in place (111), g_fe4A1D64 after 9B4/9B8 (15), nx store
before the second lookup (46), ny stored direct (14), named CVec2 lookup locals (16). esc253 68 -> 16 (ddc's nx/ny locals stored after both
lookups, CVec2 assignment to Active()); left: the +0x20 store before the second cvt and the dead [ebp-0x10] spill's place
(ddc 14, with D_ externs for the globals). Older: esc198 111 -> 68: the scale pair stored through a `CVec2 *` view (sc->x, sc->y) makes the game's reload of m_region/m_pos after the stores, and the box lookups read the members directly; left: XMM numbering (game s=XMM2 with the cvt in XMM0, ours s=XMM0) and the +0x20 store is scheduled before the third lookup; tried: offset pair through a second CVec2 view (131), sc[1] for the offset (134), ref-width local first (80), box local (111); earlier: region/pos copy locals, scale helper + named box locals)
Scales the picker so that the current layout box is 416 units wide, puts the offset at the
box origin and resets the scroll / flash state (hand-over from the loader).

esc198: the CVec2 temporary lives in a call-free inline helper. Written in E0E80's own body it made E0E80 W
(R11/esc57), which moved GetCourseStatus's EBX profile param to the stack below RefreshStatus (0xD8400 69).

## 0x000E1130 CB3SatNavComponent::MovePrev

FUNCTION: 0x000e1130 ?MovePrev@CB3SatNavComponent@@QAE_NXZ
`on` lives for the whole block and `c` is declared in each branch: with both at the top the
allocator gives c XMM0 and on XMM1, swapped against the game (esc11, XMM scope rule).

## 0x000E11F0 CB3SatNavComponent::MoveNext

UpdateBars (this=EBX) reached through a wrapper with no aligned object (esc44): called directly
from the 16-aligned Func_E12D0 it costs UpdateBars 0xDD740 its MATCH.

esc693: the same cut for GetLayoutBoxEndAt 0x1588A0 (layout=ECX, index=EDX, result=EAX in the game): called
directly from the aligned body the whole-program link left index on the stack.

The picker's box sprite (+0x214): spans boxPos..boxEnd in the given colour (w47a: the game expands this
twice, once per colour arm of Func_E12D0, each with its own epilogue).

`CVec2 *size = &box->size;`
through a pointer: the size is stored before the colour is built (esc612)

## 0x000E12D0 CB3SatNavComponent::Func_E12D0

FUNCTION: 0x000e12d0 ?Func_E12D0@CB3SatNavComponent@@QAEXM_N@Z (MATCH i3w 235 -> 0: `target`
set in each of the last three arms, the two corners through PlaceCorner, the slide-in's start corner built twice, the zero
colour as an unrolled loop, size and pos computed as values before both are stored, the order of the plain stores per arm.
Older notes: i1w 368 -> 235: `grow` set before the two
points in the first phase, `cur` before `barsT` in the second, the angle in its own local in both arms of the third,
the parent sprite read again for each store; w47a 878 -> 368 (insns 454 game 456; skeleton diff 105 -> 70): (a) every phase test is written `t <= K` (the game's `comiss K,t; jb` falls into the false arm: the true arm of `K < t` is placed after it): the phase tree is a flat chain slide-out (t <= 5715FC) / slide-in (<= 57176C) / bars (<= 5717C4) / grow (<= 571798) / last, 878 -> 658, which also removed the Play merge (two calls now); (b) the 0x1E cue's id is 0xE137F7FCF1000000 (the game pushes E137F7FC first: the dwords were reversed in the old constant, a behaviour bug); (c) `CVec2 target;` is uninitialised and the slide-out arm assigns `target = start` (the game copies start into the target slot there; initialised from the globals the target aliased start: 656 -> 602); (d) `cur = boxEnd; down = 0; off = 0` written in each of the last three arms (the game duplicates them per arm, shares target / alpha / barsT at the join), 602 -> 606 but 414 -> 421 insns; (e) the box sprite (+0x214) is a TU-local forceinline SetBoxSprite(box, boxPos, boxEnd, colour) called once per colour arm (`if (bars) .. g_fe408150 else .. none`): the game has the box set-up twice, each with its own epilogue: 606 -> 368, frame 0x74 = game. Left: the slide-in arm's from.x / from.y loads (the game loads from.x first, then boxEnd, then k, then from.y; declaring `from` before `k` made it 374), xmm numbering (the game uses xmm6 for the third operand), the first arm's zero register (xorps xmm2 early). Older: w33a 884 -> 878 (channel read into a local before SfxPlayInline); callset: the game calls CSfxPlayer::Play 0x141010 TWICE (7 calls vs 8 here) - ours cross-jumps the two cue arms into one `mov eax,[channel]; call Play` because it loads EAX after the pushes, the game loads `mov eax,[0x4115dc]` BEFORE the pushes and keeps the busy-byte store between the last push and the call (so the arms share only a lone call); direct g_sfx.Play(g_sfx.m_channelB, ..) is identical (884); 456 game insns vs 405. Older: frame 0x54 vs the game's 0x74 and every instruction after the prologue shifts; the phase tree, sin calls, sprite stores and callee order follow the game; causes: the game keeps the start corner in XMM4/XMM5 and builds each CVec2 operator result through a stack temporary (about 0x20 more frame), and GetLayoutBoxEndAt (0x1588A0, ECX/EDX) gets its index on the stack in the harness (the same unsolved issue as camera/screenlayout GetLayoutBoxEnd); tried: target copied from start vs constructed from the globals)
Lays the picker out for animation time t (flag: the direction of the final grow): slides the
corner at +0x28 away (t before the first phase), or the box corner / end towards the layout box in
phases, places the two edge pairs and the list sprites, fades them and sets the box sprite (+0x214).

`grow = 0.0f;`
before the two points (i1w: 368 -> 333)

i3w: the slide's start corner is built twice; as a named local its two loads come in another order

`target = boxPos;`
i3w: in each of the three arms, not once after them

`for (int i = 0; i < 4; i++)`
unrolled by VC (i3w)

## 0x000E1AF0 CB3SatNavComponent::Func_E1AF0

FUNCTION: 0x000e1af0 ?Func_E1AF0@CB3SatNavComponent@@QAEXM@Z
esc107: each arm copies the layout point into float x/y (the game's XMM0/XMM1 loads at the end of each arm),
then one CVec2(x, y) temporary feeds operator-.
Blends the box corner at +0x28 towards the layout point of the current entry by t and puts the
two edge sprites (+0x30, +0x34) on the blended x / y, then updates the rest (DA910).

## 0x000E1CA0 CB3SatNavComponent::Func_E1CA0

FUNCTION: 0x000e1ca0 ?Func_E1CA0@CB3SatNavComponent@@QAEXM@Z
(f33a 12 -> MATCH: the list count is stored in each arm through `this` (`m_count = pl->count`), not from a shared `n` local after the join: the game's two stores are tail-merged behind the m_isVehicle load, so the count lives in EDX across it; store order / bool local / count through `list` all stayed 12; f32a 20 -> 12: the driver's SUiPanel::Init stand-in roles; history: esc599: 360 and pi/180 multiplies split so the game's 360-first order comes out (datacheck; score 20 either way); esc544 50 -> 20: the game's first m_28c store (dead in C) is kept by writing the two statements through two access paths: `*blinkT = field + dt` through a pointer local, `field -= (int)*blinkT` through the raw field (the reverse order drops it again, 62); scale declared before origin in both Init arms (slots = game); left: count ESI/list EDI (ours swapped), n in EDX stored after the float stores (ours EAX, stored before); declaration order of list/count and m_count store order: no change; esc412 164 -> 50: `colour.x = colour.y = colour.z = 1.0f` (the game stores z, y, x), one Init call per arm with block-scoped origin/scale zero pairs (the game writes the four zeros in each arm and tail-merges the call: frame 0x34 now = game, 96), the vehicle arm through an SPickList5 pointer and `list` assigned in each arm (lea edi per arm), PickRegionBase + a byte offset `(base + id) * sizeof(SPickList2)` (shl eax,3; [eax+abs]), m_id read into a local before the m_290 test (the game loads it there), and the stores after the join through `this` (mov [ebx+0x2a0]) (50); left: the game keeps the first m_28c store (`+= dt` stored before the frac; ours drops it as dead: += / -= and a `p` local both tried), count in ESI and list in EDI (ours the reverse), n in EDX; tried esc412: colour/scale/origin in an inner scope (no frame change), an `if (m_290) {}` body instead of the early return (worse), colour built in per-arm block locals (worse); earlier: blink temp + colour copy, tint = colour (movaps), panel reloaded vs local, zero-pair declaration order; best score 50)
Blinks the panel's colour (state 2) and points the panel at the list of the current entry.

esc599: separate statements, or VC reassociates the 360 literal behind pi/180 (the game multiplies
by 0x3B1C1C 360 first, as SwapRows 0xE8420 does)

f33a: each arm stores the count itself, through `this` (the game tail-merges the two stores behind the
m_isVehicle load: mov [ebx+0x298],edx); a shared `n` local stored after the join took EAX and was stored
before the load

esc393: the game pushes the folded constant (push 0xBE4CCCCD at 0xE1EDF)

## 0x000E1F10 CB3SatNavComponent::Func_E1F10

FUNCTION: 0x000e1f10 ?Func_E1F10@CB3SatNavComponent@@QAEXM@Z
(esc250, from decompdecomp: the state-6 test against the pool zero g_k3B16E0 (kills the EDI zero), state 1 as
if/else with the 0.4 pool constant g_k3B16E8, and g_fe571668 no longer escaped in the driver (the game only writes it
from its dynamic initialiser), so state 5 loads it before its +0x704 store.)
Per-frame update of the picker, by state (+0x8E4): 5 slides the layout in, 6 slides it out,
1 blends the box corner to the layout point, 2 and 3 animate the sprites (3 also the reveal).
dt is the frame time (on the stack).

---- widgets_004.cpp until q2x (tools/filemerge.py) ----
Parks the picker on entry `index` of the course `course` at list position `pos`.

## 0x000E21D0 CB3SatNavComponent::PrevEntry

FUNCTION: 0x000e21d0 ?PrevEntry@CB3SatNavComponent@@QAE_NXZ
esc120: matched by FindTrackIndex in its return form (now TrackIndexOf in assets/trackregion.h, esc167), m_region read once inside a
`pos >= 0` guard (the game loads it after the js; a plain `for` hoists it above the guard, a
`return false` guard duplicates the exit), and the vehicle-region cases written `if (c == X) break;
continue;` as in NextEntry 0xE2480.
Walks the region's list of courses backwards from the current position; for each course it
looks for an event (then a vehicle) on that course that is unlocked, and parks the picker on it.

---- widgets_005.cpp until q2x (tools/filemerge.py) ----
Parks the picker on entry `index` of the course `course` at list position `pos`.

## 0x000E2480 CB3SatNavComponent::NextEntry

FUNCTION: 0x000e2480 ?NextEntry@CB3SatNavComponent@@QAE_NXZ
esc120: matched by FindTrackIndex in its return form (now TrackIndexOf in assets/trackregion.h, esc167) and the vehicle-region cases
written `if (c == X) break; continue;` (`if (c != X) continue; break;` lets VC cross-jump the A/E
compares into the U case's jne).
Walks the region's list of courses forwards from the current position; for each course it
looks for an event (then a vehicle) on that course that is unlocked, and parks the picker on it.

## 0x000E2780 CB3SatNavComponent::CurrentTrack

---- widgets_006.cpp until q2x (tools/filemerge.py) ----
FUNCTION: 0x000e2780
esc584: 19 -> MATCH with the group lookup as a ternary inside the call argument (the event id stays unchanged
on the non-group path instead of being reassigned: `id = groups[id][0]` merged a reassigned id, which put its
low half in ECX and hoisted m_index above the branch). `if (id >= 7) ev = id; else ev = group` gives 7.
The track of the current event (or vehicle) entry.
