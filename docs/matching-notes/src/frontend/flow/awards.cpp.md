# Matching notes: src/frontend/flow/awards.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "frontend/raceresults.h"`
g_frontEndRequest (p3x: its bytes were 14 globals here)

## 0x000649E0 C_vt_003AC15C::OnMessage

FUNCTION: 0x000649e0 ?OnMessage@C_vt_003AC15C@@UAEXHHHH@Z
esc106: the ENTER arm's FlowRequestState copy is an if/else arm falling to the end (no `return`), like the
NOTIFY copy, so the two merge at the NOTIFY one (laid out first); with `return` ours kept the ENTER copy.
The race-award flow state (g_menuFlow+0x260). Entering it (from the awards, +0x948, or from any
other state) picks which step machine runs; a finished one applies the profile and moves on.

The unlock movies FlowStepA/FlowStepB start themselves (case 0); .rdata tables indexed by the list entry.
(q10x: they and the movies' lengths belong to the movie screen, screens/mainmenuupdate.cpp)

CMovieScreen::Play (0x782F0) for the two kinds the step machines show themselves: 8 = the unlock movies, 9 = the
profile's list. The kind is a constant at every call; the switch it leaves behind keeps `v` a value of its own
(h10c: the game's early `lea edi,[esi+0x23]` in FlowStepA / B / C).

(q10x) The movie screen's tables and lengths, defined in screens/mainmenuupdate.cpp.

The movie-screen activation FlowStepA inlines three times (cases 0, 1, 0x13; CMovieScreen::Play 0x782F0 has
the same body). setupMode < 0: no C_vt_003AB478::Setup call; help NULL: no help line.
esc251: FlowStepA now spells it out with FlowBBegin/FlowABeginB + FlowBFader + FlowBTitle (decompdecomp's body);
this one-call form is kept as the readable summary.

## 0x00064BD0 FlowStepA

FUNCTION: 0x00064bd0 ?FlowStepA@@YGXPAVC_vt_003AC15C@@@Z
h10c 15 -> 0 with FlowBMovie, as FlowStepB. Older history (esc579: 15, the FlowStepB idx/ESI split residue, see its note; esc251: 1364 -> 15 with decompdecomp's body (CONV_STACK(state), FlowBBegin/FlowABeginB + FlowBFader + FlowBTitle spelt out instead of FlowStartMovie, unlock->Show per case, the 0x10 loop with cur/n locals) and its stand-ins (.standins.cpp: FindGoalSlot/NextList0/1/5/C_vt_003AC064::Show; .stepb.cpp FindCarOfClass + SetHelpOne XmmBusy6); left: case 0x13's idx takes EBX where the game uses ESI. Origin: MVP draft round 65; stdcall(state), ret 4, `and esp,-16` frame, jump table 0x65550)
The award step machine (mode 0 of C_vt_003AC15C): each call shows the next post-race screen and returns; a
step whose list is empty falls through to the next. 0/1: unlock movies; 2..7, 9, 0xB, 0xD, 0xF, 0x11: the
car of a class the race unlocked (0x71000); 8, 0xE, 0x12: movie screen Play; 0xA: BURNOUT POINTS, 0xC:
TAKEDOWN BREAKDOWN; 0x10: the goal screens; 0x13: the profile's unlock movie; then m_2e (done).

FindCarOfClass has req in EBX: call it through a forceinline wrapper that holds no aligned object (esc44), so the
aligned step machines keep the game's register for req.

## 0x000655A0 FlowStepB

FUNCTION: 0x000655a0 ?FlowStepB@@YGXPAVC_vt_003AC15C@@@Z
h10c 15 -> 0: the last case is an inlined copy of CMovieScreen::Play (0x782F0) with a constant kind (FlowBMovie), and
the list entry is read back through the parameter. Older history (esc579: 15 kept (same residue in FlowStepA/C); the game gives idx ESI and splits it at Start's this=ESI with `lea edi,[esi+0x23]`; tried split/re-read of the m_28 store (41/15), ternary, arg declared first, `&& s`, movie local, `idx += 0x23`, by-reference fader param, arg before FlowBBegin (34), block copy (43); permuter 417 variants 15; ltcg-matching.md "esc579"; esc251: 278 -> 15 with decompdecomp's body (unlock->Show per case instead of a shared goto tail, FindCarOfClass called directly, text/movie locals, the 0x13 idx/arg pair) and its stand-ins (FindCarOfClass/SetHelpOne in .stepb.cpp, .standins.cpp); left: the last case's idx takes EBX where the game uses ESI (arg EBX), same as FlowStepA/C; tried m = 1 - idx (keeping idx as arg): 43; esc288: arg as the live-across variable with idx the copy (43), a separate movie variable (43). It is one choice: the game's idx in ESI must leave ESI before Start (this=ESI), hence its early `lea edi,[esi+0x23]`; ours keeps idx in EBX (s's register, dead after the m_28 store) and adds 0x23 late)
f4d: 15 kept, 26 more forms on FlowStepC's copy of the block (same residue in all three). The optimiser canonicalises
every source spelling of `movie = idx + 0x23` to one IL: the add is sunk past Start/Update to the store (ours:
`add ebx,0x23` after the calls), so idx is live across Start (this=ESI) and cannot have ESI. Identical code (15) from:
idx as the function's `i` (FlowStepC already has it), a function-scope `movie` (and `setup`) shared with case 0, the
fader block written out with a named `int movie` before it, a `const int &` fader parameter (temporary or named
local), an `int &` flip helper, `(unsigned)` sum, `if (arg < 2) i = 1 - arg`, and `i` killed after the sum (`i = arg`
/ `i = 0`, Setup(9, i)). Worse: arg copied before FlowBBegin 33, arg read from m_28 with idx the copy 50, flip on a
`movie` copy with idx passed to Setup 50, a returning flip helper / ternary 66, two-armed `movie =` 64. So the game's
early `lea edi,[esi+0x23]` is not reachable by renaming or re-scoping the three values; what keeps the sum out of
the store in the game's IL is unknown (case 0's `movie` is a table load, which cannot sink, and matches).
f38l (15, unchanged; FlowStepA / FlowStepC not rebuilt, same block): a block boundary between the sum and the store
was tested as a test of a fader field FlowBFaderSetup has just stored around Start(0) (m_active, m_0B, m_style,
m_68, also around Start + Update): the test is not folded, 81-143 (build/agent_f38l/s655a0_a.py).
The prologue now agrees (stdcall with the state on the stack via CONV_STACK, `and esp,-16` frame from a dead CVec4 in the call-free
fader block FlowBFaderSetup, jump table, switch of 12 cases). Still differs: the stand-in NextList6/3/2 (harness/frontend/flow/
takedowns.stepb.cpp) gets req=EDI/cur=ESI where the game has req=ESI/cur=EDI (use counts swapped in three variants), the case-0
movie block is scheduled differently (the game keeps the setup flag in BL and the -1.0 constant in XMM6; ours spills the flag to
the stack), and the globals are loaded in another order. Not yet compared past the case-0 block.
The award step machine of mode 1 (C_vt_003AC15C): each call shows the next post-race screen and
returns; a step whose list is empty falls through to the next. 0: unlock movies; 1..5, 7, 9: the car
of a class the race unlocked (0x71000); 6, 10: movie screen Play; 8: BURNOUT POINTS; 11: the profile's
unlock movie; then m_2e (done).

## 0x00065BF0 FlowStepC

FUNCTION: 0x00065bf0 ?FlowStepC@@YGXPAVC_vt_003AC15C@@@Z
h10c 15 -> 0 with FlowBMovie, as FlowStepB. Older history (esc579: 15, the FlowStepB idx/ESI split residue, see its note; esc251: 245 -> 15 with decompdecomp's body and stand-ins (see FlowStepB); older note: structure, jump table and every call agree; registers differ: the NextList6 result is kept in EDI where the game uses ESI, the case-0 setup flag lives on the stack instead of BL, and FindCarOfClass (stand-in) gets req=EDI/cls=ECX instead of req=EBX/cls=EDI; tried: NextList stand-in use counts (req ESI/cur EDI now right), FindCarOfClass forceinline wrapper, reading g_feMovieFadeA inside FlowBBegin (fixed the hoisted load), FindCarOfClass stand-in use counts)
The award step machine of mode 2 (C_vt_003AC15C): like FlowStepB with a shorter list of cars (classes 9, 8,
0xA, 0xE), the BURNOUT POINTS screen (mode 2) and the movie screen of NextList4, then the profile's last
unlock movie (list entry 0 counts the profile's movies).

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
