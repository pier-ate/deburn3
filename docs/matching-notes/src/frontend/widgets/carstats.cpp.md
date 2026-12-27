# Matching notes: src/frontend/widgets/carstats.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Front-end widget CB3CarViewComponent, the car-stats showroom view (config/tu_split.csv tu 290,
0xBFAE0-0xC1630, .CRT$XCU segment 275: headers H1 H2 H3 H5 H4 H6). (W4D)

Not decompiled yet: 0xBFB50/0xBFBE0 (header inline matrix helpers), 0xBFCB0 (Open), 0xC0080,
0xC0230, 0xC07E0, 0xC0960, 0xC1350, 0xC14D0 (Update), 0xC1530 (Release).
(q37x) All code reads this file's copy of the header's 180/pi (0x00395D78): its name for the other files.

## 0x000BFB50 LookBasis

FUNCTION: 0x000bfb50 ?LookBasis@@YA?AUCMatrix@@ABUCVec4@@0@Z
The hidden return slot arrives in EBX only while every caller reaches this through the forwarding
LookBasisCall (core/basis.h): a direct call from a caller holding the CMatrix result temporary pushes it
(esc232).
Orthonormal basis looking along `dir`: row 2 = dir, row 0 = normalise(up x dir), row 1 =
dir x row 0. (Row 3 is left unset; the caller fills it.)

## 0x000BFBE0 CamLookAt

FUNCTION: 0x000bfbe0 ?CamLookAt@@YA?AUCMatrix@@PBU1@PBUCVec4@@1@Z
Camera matrix at `from` row 3 looking at *to with the given up vector. LookBasis is reached through the
forwarding LookBasisCall (core/basis.h, esc232), so this function is not under inline_depth(0); the game
thresholds keep Normalise (0x11640) out of line.

## 0x000BFC40 CB3CarViewComponent::Init

`#define g_viewCamera IN_OBJECT(g_graphicsManager, 0x90, CViewCamera *)`
0x004D6200 (b7x: as app/racetask.h)

## 0x000BFCB0 CB3CarViewComponent::Func_BFCB0

FUNCTION: 0x000bfcb0 (i4x 4 -> MATCH: one `colour` for both arms, with SetImage's colour parameter not pinned in the harness. History: f6b 18 -> 4: the orbit block as four plain member stores with the distance FIRST (m_84 = 9.0f; m_88 = turn; m_8c = 1; m_80 = 1): VC loads the 9.0f at the join into XMM1 and sinks its store below the others and the next call's `push eax`, exactly the game's rows (the same order inside the old CarViewSetOrbit helper: 15, the helper is gone). Left: 4 stack-slot rows, the frame 0x38 vs 0x28 (see esc636 below); with ONE shared `colour` for both arms the frame and slots are the game's and only Place's `movaps xmm0,[colour]` is late (after the pos/size stores, game before them): 8, not kept; `CVec4(colour.v)` as the Place argument 47. esc633 40 -> 18: push edi placement fixed by AssignRef on the +0xB8 store, Place's movaps by a separate flashColour; left: frame 0x38 vs 0x28 (the game packs both colours in one slot) and the 9.0f orbit load (AssignRef on CarViewSetOrbit's stores: no change); older: push edi/xor edi/test al scheduled before the +0xB4..+0xBC stores, Place's movaps colour load scheduled late, the 9.0f dist load not hoisted into XMM1 before the m_88..m_84 stores; sv84_07 fixed: SetImage stand-in out of inline_depth(0) (size=ECX/uv1=EDX as game), one function-scope CVec4 colour shared by both arms (slots = game); tried: block-scoped colours, fade via __forceinline helper, tex local, CgsID halves, ternary vs if for 180; suspect: statement order of the head stores / dist; esc332: dist/one locals declared after the if (no change: the 9.0f load is scheduled after the m_80 store either way; the game hoists it into XMM1 at the join); esc503 42 -> 40: the m_80..m_8C stores through the inline setter CarViewSetOrbit (esc499 argument form; the 9.0f is still loaded after the m_88 store); tried esc503: the turn as a ternary argument (49), turn/dist assigned in both arms of an if/else (50, the branch flips); best score 40)
esc636: two disjoint-scope colours give the 0x28 frame but put the fade colour at +0x10 and Place's temps at +0x08
(game: temps +0x10, both colours +0x20): 29; flash colour at function scope / extra {} blocks / copies of a shared
colour: 29-61; a SetImage stand-in without its dead __asm does not free the shared colour's load (22)
f15a (4 kept, 60 forms): the game's frame is the ONE-colour layout (colour +0x20, Place's temporaries +0x10, 8 spare;
the shared-`colour` build has exactly it, score 8), so the game most likely has one variable and reads it between
Place's position reads and its stores. With the shared colour a TU-local Place twin that copies the colour to a
local after the position is computed (`CVec2 p = anchor - sz * pivot; __m128 col = c.v; pos = p; ..`) scores 6: the
load lands one row early (before `mov edx,[p.y]`), and no order moved it (col as CVec4 / declared first, p assigned,
a second p copy, int / __int64 halves, an inner helper: all 6; col read before the position: 47; colour stored
first: 16; CVec2 / CVec4 / __m128 cannot be by-value parameters, C2719). Two variables never pack as the game:
block scopes, constructor temporaries (a CVec4-derived CFadedColour(c, alpha)), SetFadeImage / a flash helper /
both, else-if: VC packs the scoped fade colour with Place's temporaries (+0x10 / +0x08) and gives the flash colour
its own slot (15); a by-value WithAlpha() temporary is copied through ints (74); declaration order of the two
colours: no change (4).

matching (esc633, the esc631 dead-tuple lever): the store goes through AssignRef, whose discarded reference
result is still a tuple when the block is scheduled; it keeps `push edi; xor edi,edi; test al,al` below the
+0xB4..+0xBC stores as in the game (40 -> 22; AssignRef on +0xB4, +0xBC or m_active: 30-41)

i4x: the same colour variable (SetImage only reads it: with the harness callee's pin gone it does not escape)

## 0x000C0080 RegisterVehicleValues

RegisterVehicleValues (esc643): the game computes each &widget->m_phys[slot][k] BEFORE its Register call (into EBP), reloading widget
from its stack slot each time: widget behaves as memory a call could change, so VC cannot forward-substitute
the address past the call (a /GL probe with `g_esc = &widget` gives the same shape). Without it every direct
form sinks the address below the call (90) and a shared row pointer gives `add ebp,4` (23). Tried before:
CONV_STACK(widget)/(slot), named float* locals, no r local, row per call/at top, mixed row/direct, a real
Register body, a non-forced/member/reference RegisterFloat helper (esc254, esc306, hk3_30, esc643: 23-95).
FUNCTION: 0x000c0080

`void __stdcall RegisterVehicleValues(CB3CarViewComponent *MATCH_VOLATILE widget, int slot)`
MATCH_VOLATILE: only matching form, esc643

## 0x000C0230 CB3CarViewComponent::Func_C0230

FUNCTION: 0x000c0230 ?Func_C0230@CB3CarViewComponent@@QAEXXZ (h5w MATCH 71 -> 0: the two axle points are CVec2 locals `front` / `rear` filled x, x, y, y (47: the game's frame, their x components stay in the vectors' slots), the angle is AtanDeg(v.y / v.x) while k = 1 / v.x is its own value (11), and +0x48 is zeroed before y is raised (0). History: w25c 96 -> 71: `float ka = k * a; y = ka * v.y + y;` (the one-line `k * a * v.y` made VC reuse the AtanDeg argument k * v.y and drop the game's second multiply by v.y: 96 -> 73), the matrix's z row stored through `car + 0x48` (the game's `[ebx+0x48]`) not `m->row[3].z` (73 -> 71); left: frame 0xE8 vs 0xF8 (everything from the tilt block on sits 0x10 lower: the game has one more 16-byte slot below `ext`), the game re-reads +0x560/+0x568 (ours reuses the compare's XMM0 load: movaps xmm3,xmm0), k stored to [esp+0x10] before the k * v.y product (ours after, in its own register); esc412 122 -> 96: the "param homes" esc398 read in the tilt block are a CVec2 temporary copied by dwords into a declared-then-assigned CVec2 (`CVec2 v; v = CVec2(a, c) - CVec2(b, d);` = the game's temp [esp+0x10] -> [esp+0x20] int copies, as 0x1C2BC0's scale2), k = 1.0f / v.x, AtanDeg(k * v.y) and `k * a * v.y` (the game re-reads v.y from [esp+0x24]) replace esc398's SSE ReciprocalOf/ScaleBy (dropped); the compare re-reads +0x568/+0x560 directly and c/d are loaded again inside the block (106); `v = CVec2(a - b, c - d)` 102; left: the game frame is 0x10 larger (0xF8: y at [esp+0x1c], a spilled at [esp+0x30], b at [esp+0x28]), k is stored to the dead temp slot [esp+0x10] before the k * v.y product (ours after), and the Rotation result copy; esc398 122 with the SSE-intrinsic helpers; the game's tilt block stores a-b to [esp+0x10] and c-d to [esp+0x14], int-copies them to [esp+0x20]/[esp+0x24] (the helper param homes), divss/mulss read those homes, k goes back to [esp+0x10]; ours now goes through lea + movaps loads instead; switch layout, callee conventions (SetCar this=ESI, UnregisterValues, Release, RegisterVehicleValues, Rotation, operator*/= out of line) and the first two thirds match; left: the tilt block (the game re-reads +0x560/+0x568 for the compare, spills a-b and c-d through stack slots and keeps a 0xF8 frame; ours 0xE8) and the Rotation result copy; tried: local vs direct reads, copy-init vs assign of the Rotation result, forceinline reciprocal/scale helpers)
The show-car state machine (this=EDI; called every frame from Slot0). m_a4 0: when the wanted
car (m_vehicle) differs from the shown one, load it into the other slot (m_slotA); 1: wait until
it has loaded, then swap it in as the centre car (m_slotB) and place it in the showroom.

## 0x000C07E0 CB3CarViewComponent::Func_C07E0

FUNCTION: 0x000c07e0
Matching notes. m16w 12 -> 0: only the XMM registers of row 0 (game XMM0) and of the row 1 / 2 copies (XMM1) were
exchanged. The product stands in equal arms, which counts row 0 twice and raises it; the splatted k is formed in front
of the arms (inside them its `lea` takes EAX in one arm and ECX in the other, and the arms are not joined: 21); only
the product is in the arms, not the subtraction (37). esc297: the +0x40 back-pointer is stored through the reloaded
`g_viewCamera.m_target` (keeps the vptr load behind it).
Turntable camera of the showroom (this=ESI, dt = float bits on the stack): spins the car
around the vertical axis, aims the view at the car and updates the shared view camera.

## 0x000C0960 CB3CarViewComponent::Func_C0960

FUNCTION: 0x000c0960
Camera of the showroom's intro (this=ESI, dt = float bits on the stack): m_e8 is the shot
(0..3 swing the camera in on the selected car, 4 is the turntable), m_ec its clock.
Matching notes (esc161, esc172): `CMatrix r = cam * r2; cam = r;` reads the product from its slot;
the b[] term is read into a local before the MinF asm; a/c are block locals per case (function-scope
a/c reverse the four Lerp result slots); case 4's y is scaled in place (`y = ..; y *= lo - hi;`). The
out-of-line Lerp (0x340E0, vec4.h's LerpCall since esc383; was a driver stand-in) is a COMDAT
(`inline __declspec(noinline)`), so this caller assumes it clobbers every XMM register (case 3 re-zeroes
for m_ec = 0).

## 0x000C12A0 CB3CarViewComponent::UpdateFlash

FUNCTION: 0x000c12a0
esc322 MATCH: the game loads m_flashTime and adds dt from its stack home; written `m_flashTime + dt`
we loaded dt first (score 6 through ~27 forms: pins, struct param, operand order, `+=`). Reading and
writing the field through a `float &` reference local (or a `float *` local) makes the field the
loaded operand.

`float &time = m_flashTime;`
esc322: the reference makes the field the loaded operand of the add

## 0x000C1530 CB3CarViewComponent::Release

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
