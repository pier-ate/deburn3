# Matching notes: src/game/gameobj.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The embedded objects' constructors run on their raw storage (q28x: they were stores of table addresses, so this file did not hold the
tables). q30x: the cameras, the boot task, the front-end loader and the value registry are the classes themselves; q31x: the sixteen modes too
(their `return 1` / `return 4` slots are folded into the library functions 0x1E8760 / 0x1F30D0 in the game).

## 0x00015510 __declspec

A COMDAT in the game (extern inline): its callers treat it as clobber-all in the whole-program link, which 0x146FA0
needs there (h2h; 0x15510 matches either way).
FUNCTION: 0x00015510

## 0x000155B0 CModeCOnline::SlotActive

q31x: the base's other default slots. In the game the linker folded them into equal functions of other files
(0x20CD0, 0x249B0, 0x24BA0, 0x24B90, 0x23C10), so their own places are not known.

## 0x00015650 C_vt_003A93E8::V38

q31x: the same body once more; the linker folds the two.

## 0x00015750 __declspec

FUNCTION: 0x00015750
Out-of-line copy of the RW Xbox driver's render-state setter (rw/rwcore.h's inline).
f39e: `extern inline` (a COMDAT, esc514/esc516), as the copy of an inline is in the game: the body writes only
ECX, yet CLightVolume::SetTypeB 0x3A3C0 reloads EDX between its two calls (`mov edx,ebx` at 0x3A437 and 0x3A443).
As a plain function the whole-program link kept EDX across the first call (0x3A3C0 link score 49).

esc582: a polymorphic base whose constructor installs its own vtable, which every derived constructor
below overwrites. The base store is dead (the game has none), but it is still in the code while VC
folds addresses and schedules, and only it gives 0x15790's layout: the pad walk keeps its last
`add eax,0x120` unfolded and the epilogue's `pop edi` stays after the +0x2E068 store (19 -> MATCH).
The base's real vtable is unknown (the store never reaches the binary); 0 stands in for it.

## 0x00015790 ConstructRaceObj

FUNCTION: 0x00015790
esc582: 19 -> MATCH. The pad slots and the +0x2E070 object derive from SVtBase, whose constructor's
vtable store is dead: with it the last `add eax,0x120` of the pad walk stays unfolded (19 -> 8) and the
epilogue's `pop edi` lands after the +0x2E068 store (8 -> 0). esc337 (48 -> 19): the pads are a member
array of a class with an inline ctor (SPadVtBlock, constructed by an explicit `->SPadVtBlock::SPadVtBlock()`
call: the compiler's own member-array loop gives the game's peeled pointer walk; placement `new` adds a
null test, with or without a throw() spec (40-44)), and the +0x2CE68 object is an inline ctor (vt, m_278,
m_268, m_264: keeps the game's store order).
Constructor of the game object g_game (called from its .CRT$XCU initialiser, this=ESI): installs
the vtables of the embedded task/mode objects. Not a real constructor in this tree (CB3Game stays
trivially constructible so that harnesses can define g_game).

## 0x00015900 CPlayerFlowStorage::Construct

FUNCTION: 0x00015900 ?Construct@CPlayerFlowStorage@@
(esc253, from ddc's lead: the 0x930 x4 array as an explicit pointer walk with a trailing dead `q += 0x50`; the
walk keeps the game's ECX pointer and stops 3A9AEC being hoisted into EDX. Was 57.)
Sets the vtables of the two per-player flow objects (the CPlayerFlow constructor's inlined member
constructors; this=ECX). Raw stores: the member classes are not typed yet (MERGE ITEM).

The TU's .CRT$XCU segment 0 (0x257580): `mov esi, &g_game; call 0x15790`, then atexit(0x2CC1F0). In the game both are
g_game's own: its constructor, and the destructor the compiler makes from its members, of which only the loader task's
packet buffer (+0x2CE68 + 0x264) has one. CB3Game stays trivially constructible and destructible here (see above; 82
harness files define g_game), so both are spelled out. MVP: without the constructor the embedded task objects have no
vtables (CB3Game::Init calls their Reset).
q1x: the call of atexit is the first start-up function LTCG cannot run at link time. It stands in front of every other file's, so
the header constants of all files stay start-up code, as in the game (docs/research/header-constants.md rule 5).

`extern char         g_profileStorage[];`
0x0044CB20 (esc287: was misnamed g_saveJob.m_clustersFree = 0x44CB18)

## 0x00015A60 CB3Game::Init

FUNCTION: 0x00015a60
(matched esc293: InitSpriteView declared `__stdcall (nodeCount, totalSize, ...)`, unpinned. History:
esc287: 12 -> 6, only InitSpriteView's ECX/EDX set-up order left, and that
is esc268's pending twod.h merge item (`__stdcall InitSpriteView(nodeCount, totalSize, ...)`, unpinned, body
homing totalSize=ECX): MATCH in the scratch harness build/agent_esc287/go with it; fixed here: the 0x2AE38 id
is the CRandomGen (0x15510) state, stored through a CRandomGen pointer m_b first (the game's hi-first order,
pushes in place), the three this=EAX stand-ins unfolded, g_profile = 0x44CB20 (was 0x44CB18, a misnamed
extern: behaviour fix, also in LoadStep). Earlier, sv57_10: 21 -> 13 by g_frameCount = 0 inside each g_pal50Hz arm + CFrameTimer *timer local; left: CgsID 0x2AE38 halves stored lo-first (two int stores hi-first = 25, worse), lea queue EAX vs EDX, InitSpriteView ecx/edx setup order; best score 13. esc91: score 66 -> 21.Members for every field the game schedules freely (esc87 rule); the callee-saved pushes (push esi/edi) sit right after the last char*-aliased store above them, so 0x2E20A and the id stay RaceField stores (members let the pushes rise to the top). Left: id stored lo-then-hi (game hi-then-lo; split int stores move hi above push esi), g_frameCount store above `lea esi/push ebx`, CLoadQueue ctor this=EAX (game EDX; its own NONMATCHING in core/loadqueue.cpp, real body used as the stand-in), InitSpriteView's ECX/EDX set-up order; esc222: idHi/idLo member stores hi-first (18: push edi rises above both), idHi member + RaceField<int> lo (17: hi above push esi); a pinned __fastcall sink taking the ctor's `this` as 2nd arg in the CLoadQueue stand-in still gives this=EAX (no change))
Initialises the game object: clears its flags, remembers the main thread, constructs the singletons
(status table, options, load queue, graphics manager, app state, net session, entity manager, menu
flow, save job, value database) and resets the embedded mode objects and both player flows.

`g_frameStep = 0.0166666675f;`
1/60 (0x3C888889 at 0x3B1838; esc208: was 0.0166667f)

esc694: g_raceClock (gamemodes/onlinemodeglobals.h) IS the clock at the start of g_world, 0x60EA00 for both. Update 0x165F0
uses both, and two extern names are two objects in the whole-program link ("orig 0x60ea00 -> two of ours"),
so in this TU the clock is a view of g_world.

esc482: copies of CRaceClock::Init (0x1B5A80) and CInput::StopRumble (0x18250) that the game inlines into
LoadStep (0x163D5, 0x164BC) while calling the out-of-line copies elsewhere: header inlines in the original.

The start-if-stopped tail after it. The game still tests the just-cleared m_running (`mov al,bl; cmp al,bl`
at 0x16304): it stays when each inline gets its own address expression (h5h).

t2x: a member that stores its own `this`: VC keeps that address apart from a plain `&record` (the store at 0x161D5 is an immediate).

## 0x00015F10 CB3Game::LoadStep

FUNCTION: 0x00015f10
t2x 34 -> 0: g_profile is stored by an inline member (MakeCurrent). Older notes (m8h, 29 forms: the zero from memset 68-113 (not folded, but tested), types, arrays 34-153; m6c unchanged, 52 forms: empty loops, dead ifs, switches, BLOCK_BORDER all 34 (a border with one
predecessor does not make the compiler forget the zero in EBX: it needs a join where EBX is unknown on one edge). h7d 53 -> 34: Func_63590's stand-in needs an aligned stack like the real body (the frame of 8);
CONV_ALIGN_NEED here is not needed. Left: g_profile's store takes its value from EBX (the game: an immediate) and the four
bytes that shift every jump. m2c: the merge item (record 0x44CB20 and g_profile as one object) is WRONG: its score 0 came only
from the driver's record of 0x400 bytes, which the store at +0x49C overran; with a record of 0x49C bytes or more, or a real struct
{ record; current; }, 34 in every form. What the game has there is a basic-block border between the call and the store: a dead
`case` label in that place gives the immediate (1, only the switch's range then differs), an `if` on the call's result 14.
Loops, blocks, gotos, equal arms, helpers and `__asm {}` in that place are removed too early (34). h5h 114 -> 53: the tuning file's header reached twice (7 in EDI, queue in ESI), the clock's address
written at each inline (its m_running test stays), +0x2E1FC read before the +0x2E200 store. Left: frame 8 against our 4 (the first
slot is unused in the game), g_profile stored as an immediate (ours from EBX), three loop pads. No gain: order of the two bank
pointers, clearing them, a second alignment need. Older: w22a 125 -> 114: g_statusTable.mode added to the driver's escape array (the game reloads [0x3FA644] into EDX before every TryAcquire call 0x18BB0: its lock write may alias the global, ours CSE'd it across the second call; same lesson as esc653 / vehiclemodel.p289.cpp); left: queue pointer in ESI + `mov edi,esi` for the Update call and the constant 7 in EDI from the dispatch (state := 7 and `cmp [..+4],edi`), frame `sub esp,8`, the [0x2E200] store after the `test ecx,ecx`, the clock-start test `mov al,bl; cmp al,bl`; esc567 139 -> 133: the driver no longer escapes &g_frameCount (esc339's re-escape went stale; tools/escprune.py); esc482 420 -> 139: callee stand-ins with the game's conventions (harness/game/gameobj.callees.cpp), CRaceClock::Init and CInput::StopRumble inlined as the game does, LoadTextBank's real leaf body, g_textBank/g_audioTime escaped, members in the tail but RaceField in the switch (members there: 195), device read above the flag stores. Left: the constant 7 the game keeps in EDI from the dispatch (state 7 store + `cmp [ecx+4],edi` / `dec [eax+4]` at 0x1618C; ours `cmp ecx,7` and queue in EDI instead of ESI), frame `sub esp,8` vs our 4 (the game leaves the first local slot unused), the folded m_running test after the clock init (0x163F4), g_profile stored as an immediate (0x161D5), eatrax xorps register, tail store order)
One step of the start-up load sequence (state at +0x2E1E8, 1..0x18): each state starts the next
file read through the load queue and waits for it; the last one resets the clocks, the app flags,
the sprite views and the options/tuning singletons. Returns true once everything is loaded.

esc482: the members (loadStep, textBankBuf, ...) in this switch cost 175 -> 195: the RaceField (char *)
stores keep the game's schedule here; the tail below uses the members (201 -> 195).

h5h: the header is reached through the file twice, which keeps the constant 7 in a register

`reinterpret_cast<SCurrentProfile *>(g_profileStorage)->MakeCurrent();`
t2x

esc482: both arms store g_frameCountNext first (0x163B0 / 0x163C4).

esc482: CRaceClock::Init (0x1B5A80) inlined here, then the start-if-stopped tail (0x163E3..0x16430).
h5h: the clock's address written at both uses; through one pointer the m_running test folds away.

`StopRumbleInline(&input);`
esc482: 0x18250 inlined here (lea edi,[ebp+0x706c] at 0x164BC; word store 0x101 = stop[0..1])

## 0x000165F0 CB3Game::Update

FUNCTION: 0x000165f0
esc482 (481 -> MATCH): callee stand-ins with the game's conventions; arms in the game's layout order with
`case 5:` inside the mode-4 else arm (0x16A72); members for the flags; the step loop a `for` with the
fe2E1E0 exit inside; thiscall vcalls for mode slots 27/28; the timer reset through CFrameTimer's members;
harness: g_raceClock aliased to g_world (both 0x60EA00).
One frame of the race object: advances the id generator, applies the pause requests and then runs
the state of the front end / race (modes 1..0xC): load, start, update, render; finally flushes
the views and releases the per-frame camera.

esc482: arms in the game's layout order (1, 6, 10, 11, 8, 7/9, 12, 4; case 5 enters the frame step
inside the mode-4 arm at 0x16A72).

matching: Check2d0 writes all of EAX (0x172E3) but the caller tests AL (0x16AA3); `(char)` gives that
(a bool Check2d0 costs its own MATCH: xor al,al / mov al,1)

esc482 behaviour fix: +0x28930 / +0x28954 hold the players' CPad pointers (0x16B21:
mov eax,[ebp+0x28930]; the draft passed the field's address).

esc482 behaviour fix: only with no local player AND the flag set (0x16BA1: jne past the
call at 0x16BB3); the draft called it whenever feLocalPlayer != -1.

## 0x00016D00 CB3Game::ShutdownRace

FUNCTION: 0x00016d00
esc87: `quit` is a real bool member: a store through RaceField's char*-derived pointer aliases the
flow's vptr load (mov eax,[edi+0x28980]), which the game schedules above the byte store.
Leaves the race for the front end: aborts loads, stops the music and the audio engine, resets
the entity effects, the menu flow, the net session and the per-player flows, frees the audio
buffers and returns the object to state 3.

## 0x000170B0 CB3Game::FrameService

FUNCTION: 0x000170b0
esc91: frameSteps/frameDt are real members (a RaceField store aliased feLocalPlayer and kept its
cmp below the mulss); each flow is addressed from `this` (the game's lea esi,[edi+0x295d0], not
flows+1); harness stand-ins: Func_13EF40 uses this only before its call (this=EAX), Tick has the
real early-out on +0xC44.
Per-frame service of the race object: reports the frame to the net listener, services the audio
engine and, while no local player has paused, advances both player flows by the frame time.

## 0x00017450 CStageBase::Prepare

FUNCTION: 0x00017450 ?Prepare@CStageBase@@UAE_NXZ
(f2c 6 -> MATCH: the first loop's `add edx,8` / `add eax,0x27E0` order follows the base the car array is
read from: `this` + member offset, not the Data() sub-object pointer; esc187/esc323/esc660 tried ~40 loop
and helper forms on the data-pointer base, all 6 or worse.)
Start the race a task was set up for: copy the set-up's cars into the car slots, hand the track
and event to the world environment and entity manager, then start the mode and its owner.
(this is a CRaceSetup: the task classes derive from the set-up's layout.)
The base class's own slot 1 (esc681): the stage classes' Start overrides call it qualified.

f2c: the cars and colours are read as the set-up's own members (this + 0x10 + i*8). Through the
data pointer (`data->cars[i]` = (this + 8) + 8 + i*8) the first loop advanced its slot pointer
before its car pointer (6 -> MATCH).

## 0x00017740 CB3GameMode::V15

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
(q33x) What this file sets but other files hold: g_language, g_pal50Hz (app/discerror), g_eaTraxDisplay (render/eatrax), g_carSlots
(frontend/carslots), g_frameStep and its neighbours (cg1/timer/raceclock), g_netClock (net/netsession), g_valueDB (cg1/valuedb/valuedb).

`int g_idBlock[31];`
0x00420BE0 (b6x: 31, g_debugVertexMax follows; the game has it in a file of rows 0 to 5)

`CSaveGame g_saveGame;`
0x00420C88 (q33x: from game/savegame.cpp)

`CSaveJob g_saveJob;`
0x0044CAA8 (q33x: from core/objdata.cpp)

`CVec2 g_unread3F84C0(0.35f, 0.23333333f);`
0x003F84C0 (q38x: as in app/feloadtask.cpp; nothing reads it)
