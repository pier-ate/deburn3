# Matching notes: src/game/eventrecords.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#define g_raceOver IN_OBJECT(g_world, 0x144332, bool *)`
0x00752D32 (m56x: a place, as in app/racetask.h)

The race rules objects (F01 game modes inside g_game) of the multi-car and team races, by the
request's rule (m_rules[0] for the first, m_rules[1] for the second); placeholder names.
n16x: every set-up, rules object and owner of this file is a place in g_game, as in the game: one symbol, so one constant chain
(see 0x5F4A0). With one of them as a symbol of its own the three loops' loads change places in the whole-program link.

`#define g_singleRace IN_OBJECT(g_game, 0x2e068, CSingleRace *)`
0x004D5208 (n16x: was g_onlineOwner)

(q27x) The event ids of the race types outside a series, a forward and a reversed one each. The set-ups below only take the forward ones, and the
online games all the first of theirs.

## 0x0005EC40 PickEventCar

h14c: PickEventCar is on in every build now. Until then it was B3_MVP-only, because its real body changed the load
order of data->track in its caller 0x5F4A0 SetupMultiRace; the driver's stand-in for CgsIDFromString was the cause
(it called opaque code; the real one 0x1AEAA0 is a leaf that writes no memory). The older notes below predate that.
esc28 bisect: the trigger is CarIdAt() (the 64-bit `index == -1 || index >= NUM_CARS ? g_carIds[0] : g_carIds[index]`
select) inside a loop in PickEventCar: that alone flips SetupMultiRace's `data->track = request->m_track` copy from
the game's lo=EBP (store lo, then load hi=EDI) to lo=EDI/hi=EBP with both loads hoisted. The same select in a driver
function (even over g_carIds), plain g_carIds[i] loops, and one select without a loop do not flip it; a struct
copy of the halves and dropping the driver's direct Setup* calls do not fix it. 0x5F7B0 has the same lo/hi symptom.
esc481 (drafts build): SetupMultiRace 0x5F4A0 differs only by the order of the two loads of data->track
(0x4D45D8 lo -> ESI first in the game, hi -> EDX first here, +0x272); not fixed by moving PickEventCar to the end of
the file, and splitting the track into lo/hi locals in SetupMultiRace costs 65.
p534: frame arithmetic (all locals): result.lo/n share [esp+0x10], hi [esp+0x14], name 0x18, prefix 0x28, joined 0x38..0x58, list 0x58..0xF8, list2 0xF8..0x310 = 0x300; not re-run in the harness (p239/p463 already show the 0x5F4A0 regression).
esc487 (drafts build, annotation temporarily FUNCTION to score it): 285 -> 264 with `base = car` after the cls
arm (the game's `jne` to the car/cls block, the base copy on the fall-through); loop-local `i` neutral. Still
costs SetupMultiRace (2): the lo/hi load order there sits in the preheader of the inlined FindTrackIndexInList
loop (0x5F712 lo, 0x5F718 hi), which no PickEventCar-side change moved: CarIdAt as two dword reads (559, no
change), a two-dword FindTrackIndexInList copy for SetupMultiRace alone (24 in both builds).
FUNCTION: 0x0005ec40 ?PickEventCar@@ (h14c 264 -> MATCH: car and cls set in all three arms (no pick, no own car, own car), then
one test of cls; the unlock test and the slot count as inlines; the three texts in one struct. Older: w58a re-measure as an enabled FUNCTION with the driver stub removed: PickEventCar 264, SetupSingleRace 0x5F0A0 122 -> 119, SetupMultiRace 0x5F4A0 MATCH -> 2 (the lo/hi load order of data->track in the FindTrackIndexInList preheader, the game loads lo first); CarIdAt as an index clamp (`index = 0`) 524 and the same loss; whole-program link: 0x5F4A0 and 0x5F0A0 already differ in build/ltcgfull_w55 (PickEventCar is undefined there), so a `|| defined(B3_WHOLE_PROGRAM)` guard (invisible to the harness) is the lead to try with the next ltcgfull run; frame is 0x2F0 here, 0x300 in the game (the game keeps name/prefix/joined apart, loop index in EBP, candidate hi in EBX); register homes differ throughout; tried: joined[16]/[32], local declaration orders, car/cls locals, out-of-line Contains)
A random car for slot `slot`: the event's own car (a car and a class prefix make one id), else a
random unlocked car of the stage's class that fewer than three slots use, then any car of the
class, then any unlocked car, then any car outside categories 5 and 6.
n12x: returns the 64-bit id, not a struct of two words: that is what SetupSingleRace 0x5F0A0 needs to match.

## 0x0005F0A0 SetupSingleRace

FUNCTION: 0x0005f0a0 (n12x 59 -> MATCH, plain C++: PickEventCar returns the 64-bit id, not a struct of two words, and the colour search
compares whole ids, the car first; nothing is exposed. The two words of a struct result are two values in the block of the call: they put
the key of `i` above the opponent slot's, and `i` took the search loop's last register. The slot's car, which the game reads again in every
turn, IS moved out of the loop and then split back into it: docs/research/ltcg-matching.md "n12x". Written through an inlined
`CgsID &RequestCar(request, slot)` 110. The order of the two reloads behind the search (uses, colour) hangs on the constant chains, like the
loads of 0x5F4A0: see there (n16x). Older forms (59 to 172): docs/research/batches/n12x.md)
The single-event set-up (mode 0) for stage `stage` of the request: the event's own cars first
(a car without its own car takes the first record's), random colours for the opponents.

n12x: the colour that the fewest earlier slots with the same car use, from a random one on.

## 0x0005F4A0 SetupMultiRace

FUNCTION: 0x0005f4a0
n16x: which OBJECT a global belongs to decides the order of the two loads of data->track in front of the search (0x5F712 / 0x5F718; they
were exchanged in the whole-program link, 2). The two words are hoisted values of equal weight and stand in the order of their live-range
numbers. Those numbers come back from the constants that the function drops, taken from 64 chains: a number stands in the chain of its
low six bits, a place in a global in the chain of the GLOBAL's symbol number. In the game the set-up, its rules objects and its owner are
all places in g_game: one chain. Declared as globals of their own (g_crashSetup1P, g_multiRules0 / 1 and four more, until n16x) they
stood in other chains, and about 230 forms of the code itself could not help (h14c, k1, k2x, m56x). docs/research/ltcg-matching.md "o4x".
Still open there: the loads also follow the distance between g_game and this file's three strings. 0 in the harness and in n16x's link; 2 in o4x's,
where 14 symbols fewer stand between them (11 to 25, 28, 29, 47 or 48 more give the game's order): nothing in this file, settle it last.
The multi-car race set-up (mode 1): the local car, then the request's other cars as team B.

## 0x0005F7B0 SetupTeamRace

FUNCTION: 0x0005f7b0
n16x: written like its twin 0x5F4A0. The game keeps the track id in two registers from each arm to the search; VC does that by itself, because
CgsIDFromString (0x1AEAA0) writes no memory. While the harness had an opaque stand-in for it (until h14c) this form was 103 and the arms
copied the id word by word into a local (h8d); a local of either type is 32 now.
The two-player race set-up (mode 2, rules other than the team crash): two local cars as team A.

## 0x0005FB20 SetupTeamCrash

FUNCTION: 0x0005fb20
esc131: matches with the track list and the two-player set-up as members of g_game
(g_game.trackList, g_game.crashSetup2P), as in the game. As separate globals g_trackList.count
was loaded between the two halves of the data->event store (score 8; esc129 found the alias
cause, esc130 the member recipe). The one-player set-up is a place in g_game too since n16x (0x5F4A0).
The team crash set-up (mode 2, rule 4): the request's events become the lap counter's list,
the first one's track is loaded.

The rules object of the event's mode and what it needs of the set-up. An inlined helper in which case 0 leaves by
`return` and the other cases by `break`: the game keeps the tail that cases 0 and 1 share in case 0 (0x5FE06), with
`break` in both VC keeps case 1's copy.
n16x: cases 2 to 4 read the event of the GLOBAL request (0x463C30 by its address, was the separate g_tourEvent), not through the parameter.

## 0x0005FD30 SetupOnlineRace

FUNCTION: 0x0005fd30  (n16x: the plain search of the other set-ups again; l1s's copy of the track id word by word only turned the order of its
two loads round, which follows the constant chains: see 0x5F4A0. k1p 18 -> 2: the mode switch in an inlined helper that case 0 leaves by
`return`. Older: h19c: 18 after 31 forms with an empty trace helper in the arms. only the case 0/1 arms: the game keeps the shared tail in case 0 and case 1 jumps back to it, this build the reverse; tried: case order 0/1 1/0, goto label in case 0 from case 1 either order, default arm, case 0+1 with if/else/ternary/two ifs on the mode = 38, count/event/track copy locals, &arr[0], g_onlineSetup.Data direct, numOpponents-- = worse; suspect: source-different arms merged late per esc33; esc580: one/both arms written out, different-but-equal arm expressions (`-1 + n`, an `int n` block), goto into case 0's tail, an `if (0) { case 0: }` fall-through, case orders 1,0,4,3,2 (all 16; non-adjacent 0/1 orders 55-96: VC merges adjacent identical cases before layout), mode stored after the arm (74); best score 16)
f38h (16, 19 more forms, docs/research/batches/f38h.md): the game merges its 3 / 2 arms as ours (case 3 jumps
forward into case 2's copy); only the 0 / 1 pair keeps the earlier copy. The mode as a helper parameter (pointer
or bool), `default:` first, `switch (int)`, and one arm written out with a different IL type (unsigned
subtraction, unsigned lvalue or read, the track as __int64, the event through a local; either arm): all 16.
Both arms written out with different signedness 18; the mode stored last 71; one arm's stores reordered 60-64.
f42a (16, 5 forms, build/agent_f42a/gen_5fd30.py): a backward `goto` from case 1 into case 0's arm, a
`for (;;) { arm; break; case 1: mode = ..; }` loop-back, case 0 leaving through a `goto done` past the switch:
all 16 (VC lays the shared arm after the later case every time); case 1 as the LAST case (goto or its own
copy) 74-84.
The online set-up (mode 3): the local car first, the other players' cars from slot 7.

## 0x0005FF80 SetupTracker

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`CEventRequest g_eventRequest;`
0x00463AF0 (q33x: from app/feloadtask.cpp)

`CFrontEndRequest g_frontEndRequest;`
0x00463C78 (q33x: from frontend/screens/posteventpage.cpp)
