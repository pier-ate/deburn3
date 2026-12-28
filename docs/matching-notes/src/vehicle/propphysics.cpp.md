# Matching notes: src/vehicle/propphysics.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003B1120: the game's source file of row 374 of config/xcu/header_profiles.csv. Part of playercarphysics.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

The box set-up of Init without an aligned object in the direct caller (esc44: keeps MakeBox's
this in EAX; Init's own CVec4/CMatrix locals would push it to the stack, R11).

The sine as the game computes it: P(x2) * (x2 * x) + x (0x124C3F, 0x124DF4). (m43y: `x` by reference in one of the helpers turns a tie of symbol
numbers in SuspensionStep the right way round, the operands of `dt * rate` at 0x124D73; all by value scores 2.)

m43y: the steering angle is read by value from a vector member, so the square multiplies one copy by itself (`mulss xmm0,xmm0` at 0x124C3B), as in
0x1792F0 and 0x117520. A plain float gives `mulss xmm0,xmm1`.

m43x: SpawnDebrisPiece 0x12FA40 (src/physics/partdamage.cpp) as the game expands it in SuspensionStep: the same statements. The constants of the
call fold the piece class test (`c`, 6..10) and the parts for `one` != 2.

case 1 and default are separate labels with the same body: the game keeps the `dec; je` test for 1 (0x1245DE; esc492)

`if (1.52587890625e-05f > D->m_17c)`
esc630: 1/65536 (0x384208 = 0x37800000, read at 0x124787); was 0.01f

i7v: the wheel record (its contact normal at +0x840) is indexed at every use, no walked pointer (372 -> 357)

`int w;`
m12v: one counter for all three wheel loops (one stack slot in the game)

esc490 behaviour fix: the impulse normal is the car's up row (ECX = [esp+0xa4] = m_matrix + 0x10
at 0x1243AD), not the wheel's contact normal.

0x1243DB: a crashed car's hard landing on a front wheel damages the parts (esc490: was left out).

`CVec4 &force = imp[w];`
m43x: named first, the game steps this pointer first (0x124C18)

h18v: indexed from the car at every use, no wheel pointer local (494 -> 465)

`if (w & 1) {`
m43y: each arm sets the whole vector (the right wheels mirrored); VC joins the equal beginnings

`CVec4 *r0 = &wm->row[0];`
i3v: through row pointers the stores keep the source order, as in the game

0x124F53 (esc490: was left out): a state-2 wheel is tilted 20 degrees about z.

## 0x0011A020 CCrashObj::Init

FUNCTION: 0x0011a020 ?Init@CCrashObj@@QAE_NPBUCMatrix@@PBMPAI@Z
esc125: each random velocity component is assigned scaled and then offset in its own statement
(`vel.x = r * scale; vel.x -= 0.5f;`): the one-expression form scheduled the x87 fsub/fmul 0.5 one
integer op too early (21 -> MATCH). Also esc44's MakeBox wrapper and the reloaded m_200 buffer init.

## 0x0011A330 CVehicle::Func_11A330

`((CVehicleBaseView *)this)->CVehicleBaseView::Func_109560(*(float *)&a);`
the base's slot 0 (esc681)

## 0x0011A490 CVehicle::Func_11A490

FUNCTION: 0x0011a490 ?Func_11A490@CVehicle@@
esc657: MATCH with the matrix pointer as the local of the section-lookup arm and `&m->row[3]` written at both
calls (a pointer local with two uses stays a temp in EAX and the CSE'd `lea edi,[eax+0x30]` is computed first;
a `p = &m_matrix->row[3]` local coalesced the load with p: `mov edi,[..]; add edi,0x30` after the m_217 load).
History (esc259: 184 -> 10: ddc's branch order (`head == -1` gather arm first, section lookup in the else), the new radius computed before `old` is read (the game loads +0x1CC twice), and the driver pins CVtCar::Func_109EA0 so its call keeps this=ECX; left: `p = &m_matrix->row[3]` is computed after the m_217 load (game: lea edi,[eax+0x30] first), tried p uninitialised/row + 3/stream local/inner q local: all 10; esc280: CMatrix *m local, char idx after p, stream pointer local after p, char sec result, byte-offset p: all 10; p initialised at the top (68); earlier: ESI/EDI roles swapped: the game keeps the saved list in ESI and the section-lookup position in EDI (lea edi,[eax+0x30]), ours the reverse, and it hoists the row-3 add into a callee-saved register instead of reloading m_204 per block; tried: int section, saved at top vs lazy, p declared early, p=0 init, inline &row[3] x2)
Keeps the contact triangles around the car: while the car stays inside the anchor radius they are kept,
otherwise the anchor moves to the car and the triangles are gathered again (into the scratch list at
0x5A3AA0, the saved list receives a copy when it fits).

`const CMatrix *m = m_matrix;`
esc657: the matrix pointer is the local, `&m->row[3]` written twice

`((CVehicleBaseView *)this)->CVehicleBaseView::Func_109EA0();`
the base's slot 4 (esc681)
