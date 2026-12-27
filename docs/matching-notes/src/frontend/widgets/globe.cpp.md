# Matching notes: src/frontend/widgets/globe.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "core/rdataconst.h"`
g_k3A1248 (pi/180: the game reads the .rdata object, esc208)

Link-only escape (j1x): both are words of g_carSlots, whose address the game takes, so their loads stay behind the
strip's pointer stores (0xC5B20). /OPT:REF drops the array.

The level reached in a profile level table (+0x386 events, +0x3CF vehicles); index -1 counts as finished (3).
esc480: through an int-returning inline the game's `movsx eax,byte; cmp eax,3` (0xC5CDD) replaces our byte cmp.

## 0x000C5B20 CB3GlobeComponent::Func_C5B20

FUNCTION: 0x000c5b20 ?Func_C5B20@CB3GlobeComponent@@QAE_NH@Z
j1x MATCH (109 -> 0): the sprites are made invisible only when the last one was just built: 0xC656D leaves the
function when it exists (a behaviour fix; the diff masks branch targets). History: (i4w 315 -> 109: the vehicle's in-region block reached by gotos from the letter switch (65), the white colour built before the position (22), FeCountText takes the slot by reference and reads the sprite again after the text conversion (34), text[8], FeIconSprite with two CVec2 uvs and the palette before them, the block slots as member accesses. Left: blk[6] stores its second uv and the white colour before the first uv, x before y in the last two scales). Older: 309 (w51h: FeCountText's buffer char text[16], was [24]: the frame is the game's 0x48 now (the 24-byte buffer straddled two 16-byte slots, 0x58); left: the game's uv (the blk[1] switch copy) sits at [esp+0x10] sharing with profile/i/temps and its white CVec4 at [esp+0x40] sharing with the TrackIdRegion name, ours uv + white share [esp+0x20] and the temps/text sit at 0x28/0x44 (uv as four scalars 587, FeIconSprite with scalar uv 577); the game lays the vehicle in-region block out of line after the uv switch (ours inline; direct-return / `out = x != 'A'` / early-return forms of VehicleOutOfRegion 311-412, if-arms swapped 399); earlier 316 (w6c: was 567: FeCountText sets textScale through a CVec2 temp (the game stores both halves through stack slots), the count-text dst address is formed after sprintf (this + offset, not a pointer argument), the vehicle region test is `VehicleOutOfRegion` with the not-in arm first: 567 -> 316); left: frame 0x58 vs 0x48 (an 8-byte slot between the event key buffer and the vehicle name buffer that the game lacks), the vehicle in-region block sits inline (game: out of line after the uv switch), SSE registers in the icon anchors) older notes: convention: game this=EBX with sel on the stack, ours receives this on the stack too (ret 8, frame 0x54 vs 0x48), which shifts every register; flow, call order and field stores follow the disassembly; tried: driver caller with and without FE_ALIGNED_FRAME; sprite blocks and the region lookup are written through helpers, not compared past the prologue; esc165: the region through EventTrackRegion (assets/trackregion.h, one name buffer per step) instead of a separate key buffer, 1288 -> 1224, best score 1224; the this=EBX entry is still the main cause; esc480: this=EBX solved by calling it from a plain export (HarnessEntry2) instead of the FE_ALIGNED_FRAME HarnessEntry (R7d, conv SAME), counts written as if/else on the region test with the m88 increment in both arms, ProfileLevelAt (int-returning: `movsx eax; cmp eax,3`), VehicleInRegion with `if (..) in = true` arms, parent read once at the top, m_layer re-read per Alloc, the uv switch before Alloc, icon/label anchors as the game's CVec2 statics (pos - size * 0.5f): 1150 -> 591; left: frame 0x58 vs 0x48 (name buffers 8 higher), the vehicle-region case blocks laid out in line (game: out of line after the uv switch), slot/regalloc in the sprite blocks; best score 591)
Builds the globe screen's statistics strip for region `sel`: counts, per region, the events and vehicles of
the profile that are finished (state 3), then creates the nine strip sprites (globe plate, two icons with
"n/" and "m" counts, and the same for the totals).

Region letter of the vehicle ID: U (US), E (EU) or A (AS).
i4w: gotos to one shared block, which the game lays out after the uv switch (231 -> 166).

`#define BLK ((CFeSpriteDef **)m_blk)`
i4w: member accesses, not a kept block pointer (125 -> 109)

j1x: only a newly built strip starts invisible (0xC656D skips this too when the last sprite exists)

## 0x000C6690 CB3GlobeComponent::Show

(b4x) static bytes in the game: core/vec4init.h (through frontend/fe3d.h).

esc683: the globe cue through an inline candidate. Slot0 is an aligned frame; its direct calls took FindSound
0x1C9E50's id out of EBX for the whole program (hubscan depth 3). esc568's rule.

w36b: the game has the turn state twice (states 3 and 4 are separate blocks of the jump table, with the same
transition-done code and the other yaw blend), i.e. one helper expanded with a constant direction flag
(the w33a rule: a `static __forceinline` helper with a bool parameter).

The game calls CVec4::operator= (0x116A0) out of line in states 3 and 4: inline_depth(0) inside the helper keeps
the operator a call while the helper itself inlines (esc254, moviegains.cpp CopyVec4).

`char text[6];`
m4x: under 8 bytes, as in the game's frame (a count of at most 173 and '/')

`angle *= g_k3A1248;`
m4x: a statement of its own keeps the game's order (720 first)

`float one = 1.0f;`
m17w: `* one` picks the factor a product is formed in; no instruction

`const float &newPitch = kGlobePitch[g->m_5c];`
m19w: its address first: the game reads m_5c before m_58

`inv = (inv * one) * kGlobeYaw[g->m_5c];`
m5x: the new region's share in place, before the test

## 0x000C6720 CB3GlobeComponent::Slot0

h9w 839 -> 748: state 2's `* -0.25f` and `* -0.75f` as statements of their own (else VC folds the sign into a
subtraction), the opaque whites' four stores one by one. Tried on top: the same split of `c * 0.5f + 0.5f`, the angle
steps in place, whites declared before the tints or per state. Left: the white / tint slots and the scratch registers.
i2w 748 -> 505: pitch / yaw are one pair for the whole function (game [esp+0x10] / [esp+0xc] in every state), the strip
fade of states 0 and 5/6 is stored by a copy in each (the game's shared tail is a jump into the second one), state 2
computes its level step by step in `v`, every white is stored field by field, TurnBlend names `inv`; harness: FloorF
(0x1AF40) is a COMDAT. Left: the shared tail itself (0xC79C6), the text / scale slots, the scratch-register order.
FUNCTION: 0x000c6720 (m19w 81 -> 0: TurnBlend's forward arm (reference to the new pitch first, two equal-arm forms) and state 0's two borders.
Each is needed: without the arms on newShare 9, without the first border 6, without the second 15. No volatile read. m5x 109 -> 87, m9w 87 -> 81. Older: m4x 395 -> 109 (m2p's parameter order included; 91 with pi / 180 multiplied before 720 in TurnBlend, not the game's order): the Lerp result stored without a name (the game's fifth vector, frame 0x54),
the position copied component by component in states 2, 3/4 and 5/6 (not in 0 and 7), the count texts in buffers under 8 bytes.
Left: TurnBlend's
forward arm (the old share multiplied in place in b's register), the m_60 store of states 0 and 7. Older: i6w 505 -> 395:the last LerpCall's result bound to a const reference before the position store, state 5/6's tint copied before the white fill, TurnBlend's old-region share in place, `x * 360` in a local; older: i2w 748 -> 505;older: w48j 895 -> 851 (865 from the first lever; then state 0's `m_60 * (2/3) * 180 + 180` reads 2/3 from .rdata 0x386EF4 as `g_k386EF4[0]` (harness rdata.nogl.cpp defines it; a literal 0.6666667f * 180.0f folds to 120.0f and the compiler then factors the sum as (x*K + 1) * 180) and splits `deg = m_60 * g_k386EF4[0] * 180.0f; rad = (deg + 180.0f) * g_k3A1248`: 872 for the line alone, 851 with the split; the same split at case 2's `(x * 180 + 180)` site measured 855, worse, not kept): `int parent = g_feFade.m_texDict.m_textureId;` is read at the top, before `if (!m_sprite)` (the game loads [0x557A34] into ECX ahead of `push edi; xor edi,edi; cmp eax,edi`); the late read had the position copy in the first states rotate its scratch registers (EDX/EAX/ECX instead of EAX/ECX/EDX): those rows now agree, what is left is the 8-byte-higher slot numbering ([esp+0x18]/[esp+0x14] where the game has [esp+0x10]/[esp+0xc]) and case 8's -100.0 (loaded first, stored after the dt multiply; only an AssignRef-style store lever moves it: not used); older w46b 1230 -> 895, insns 1227 -> 1230 (game 1240), skeleton 215 -> 106: (1) the SetupStyledTextB stand-in (harness slot0.cpp) takes `this` on the stack (CONV_STACK_THIS: conv SAME, 974 -> 877); (2) case 5/6's three alpha values are `float a = 1.0f; if (m_60 > 0.25f) a = 0; else if (m_60 > 0) a = ..` with m_60 re-read per compare (the game's loads are per block; a `float t = m_60` local with nested ternaries: 1058 -> 987), `deg = a * 180.0f` as its own statement (987 -> 974); (3) TurnDoneStrip: icon-1 uv1/uv0 have no default initialisers (the game stores none: 1230 -> 1186), `pivot` is declared in each arm after the white fill (1178 -> 1124), each SetImage arm has its own `white` and the final SetStripColours4 a fresh one (an address-escaped local is reloaded before every sprite colour store: 1124 -> 1068); (4) TurnBlend's `by = b * yaw[m_58]` shared by both yaw arms (1068 -> 1058); (5) AL 0xff idiom SOLVED: SGlobeData::b37 is a signed `char` while b34/b35/b36 are unsigned char: the game keeps 255 in AL for the three unsigned stores and the signed -1 for b37 stays an immediate (the compiler shares equal constants, and 255 != -1); score 877 -> 895 only because the scratch-register rotation now starts one register off, the instruction stream is 7 closer. Left: case 2's out-of-line else arm (game: after the case's colour code, jumping back into the v store), states 0 and 5/6's per-arm white / tint words 0 and 3 with the tail copying words 1, 2 (StripFade9 expanded in both arms with return: 1343, no cross-jump), registers. Older: w40b 1341 -> 1230(insns 1267 -> 1227, game 1240; skeleton 241 -> 215): states 0 and 5/6 end in ONE shared nine-colour store (`stripAlpha = ..; break;` out of the switch, then white/tint/SetStripColours9 once: the game's `jmp 0xc79c6` from state 0 into the tail state 5/6 falls into; 1341 -> 1251), and state 0's alpha is written straight into stripAlpha instead of a local `s` copied (the cos arithmetic then stays x87 as the game's: 1251 -> 1230). Tried, worse: white/tint as switch-level CVec4 locals filled per state (1300); case 2's `if (m_60 <= 0.6f) {B} else {A}` to put the game's far arm (+0x4b2, after the colour code) last (1266). Left: case 2's else arm is out of line in the game; the AL 0xff idiom; slots/registers. Older: w36b 2194 -> 1341, insns 987 -> 1267 (game 1240), skeleton diff 515 -> 241: states 3 and 4 are two separate blocks of the game's jump table (the draft's `case 3: case 4:` was one block with an `m_54 == 3` test): TurnDoneSnap / TurnDoneStrip / TurnDoneEnd / TurnBlend(back) TU-local forceinline helpers, with m_60 cleared right after the snap in state 3 and after the strip in state 4 (the game's two done blocks differ in that store, which is why the compiler does not cross-jump the whole block: with identical text it merged them, 1886); CVec4::operator= (0x116A0) out of line in both turn blocks through SetCamPos under #pragma inline_depth(0) (esc254, moviegains.cpp CopyVec4: 1968 -> 1886); left: the game keeps 0xff in AL for the b34/b35 stores of cases 8/0/1/3/4 (`a = b = 0xff` chains and separate stores both give immediates), cases 0 and 5/6 share the nine-colour store tail (jmp 0xc79c6) with the tint words 0 and 3 loaded before the jump and 1, 2 in the tail, ours expands it twice, scratch registers and slots; older: convention and frame match (this=ECX, ret 4, sub esp,0x54); state flow decoded from the whole disassembly but not yet scheduled like the game; tried: struct-copy of the position via a pointer to sprite+0x20, chained 0xff byte stores; f6c 2198 -> 2194: `angle *= g_k3A1248;` as its own statement at the turning blend (RULES f5); the same split at the other four Cos sites measured neutral one by one, not applied)
The Lerp (0x340E0) and CVec4::operator= (0x116A0) calls are out of line in states 3-6 but inlined (movaps) in states 0 and 7;
the stand-in set (harness/frontend/widgets/globe.slot0.cpp) expands the header inline Lerp.
The globe widget's update: spin / fly-in / strip fade state machine.
Slot 0 (update, dt on the stack): m_54 is the state. 8 = intro spin, 0 = fly in, 1 = strip appears, 2 = strip
fade-in, 3 / 4 = turn to region m_5c (the two directions), 5 / 6 = fly out, 7 = parked.

`float deg = x * 360.0f;`
i6w: 499 -> 489

`v *= -0.25f;`
h9w: its own statement, else VC folds the sign away (0xC6B29)

`POS = LerpCall(kGlobeCamA, kGlobeCamB, cc * cc);`
m4x: the temporary is the game's fourth vector slot

`float *timer = &m_60;`
m5x: through a pointer, or the store sinks below the position copy (109 -> 107)

`CFeSpriteDef *sprite = m_sprite;`
m9w: read before the store, the game's order (87 -> 81)
