# Wave 2: game, assets, profile, input and track TUs (W2F)

Results of wave 2's `W2F_game_assets` assignment plus the loadqueue convention-recipe fix. Flags as
always: `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. `python tools/progress.py` went from 181/246 to
**378/490** matched over the whole tree (other agents included), with no file losing a match.

## Per-TU results

| TU | Matched | What it is |
|---|---|---|
| `core/loadqueue` | 3/5 (was 1/5) | recipe port: Update and Cancel now match |
| `game/game_001` | 7/7 | `CInput` menu queries (rep 0-6), `ActivePadsConnected` |
| `input/menuinput` | 8/10 | more menu queries, `ButtonAPressed`, `AnyComboHeld`, `GetPads` (0x17BB0) |
| `game/game_006` | 6/6 | `ResetMenus`, `Update` (per frame), `IdleTime`, `MarkActive`, `StopRumble`, `StartPressed` |
| `game/memorymanager` | 5/6 | save-flow switch, menu-flow notify, `CLock::TryAcquire`, `CStatusTable::Update/SetMode/TryLock` |
| `profile/profiles` | 1/9 | only 0x21B40 `CInput::OutputRumble` written (matches). The save handlers 0x21BE0-0x22500 were not attempted |
| `input/padassignment` | 1/3 | `CInput::ReleasePlayers` (match), `ReleasePlayer`, `Poll` (input code, not profile) |
| `profile/records` | not started | records/best-times tables (19 functions, 4.4 KB) |
| `input/rumbletuning` | 1/2 | the 47 `Input/rumble.cfg` ValueDB variables, generated from the disassembly |
| `track/championshipchallenge` | 10/15 | the series task (vtable 0x3A962C), `SeriesFinish/Abort`, and the single-race task (0x3A987C) |
| `track/tournament` | 5/6 | the tournament task |
| `track/neartrafficdebug`, `track/roaddebug` | not started | one function each (1.2 KB, 3.1 KB) |
| `assets/hulldebug` | 0/1 | skeleton debug draw, first draft |
| `assets/meshdebug` | 0/1 | collision-normal debug draw, first draft |
| `assets/assets_006` | 3/3 | `CVehicleTables::Init`, `CIdList::Contains`, `GetVehiclePath` |
| `assets/vehiclelist` | 5/5 | `IndexOf`, `GetVehicleClass`, `GetNthOfClass`, `CountOfClass`, `GetTrackPath` |
| `assets/assets_007` | 3/3 | `IsEnabled`, `Find`, `GetRegion` |
| `assets/assets_010` | 3/4 | region/course lookups for the 100-entry table at 0x39D870 |
| `assets/events` | 8/13 | the 73-entry career event table |

New headers: `include/assets/idlist.h`, `events.h`, `hulldebug.h`, `include/game/memoryblock.h`,
`include/track/series.h`. Additive edits: `include/game/input.h`, `include/game/racers.h`
(`CRacer::Retire`), `include/game/memorymanager.h`, `include/core/loadqueue.h`.

## Matching rules learned

1. **Address-taken globals are reloaded after stores through unknown pointers; the others are not.**
   This was the last difference in `CLoadQueue::Update` (0x110E0): after the retire loop's member stores
   the game reloads `g_fileDevice` (0x4AED9C), and the harness kept it in ESI. 0x4AED9C lies inside the
   game object (`CB3Game+0x7BFC`), whose address escapes. With `CFileDevice **volatile p = &g_fileDevice;`
   in the stand-ins, Update matches. The same fix matched the tournament's `Slot6` and `LoadRace`
   (`g_tourEvent`/`g_tourTrack`/`g_tourPairs`). **Stand-in globals must be address-taken when the
   game's are** (anything inside `g_game`, anything a `&` reaches), or LTCG's alias analysis is too
   good.
2. **`char` loop counters stop small constant loops from unrolling.** `GetPads` (0x17BB0) fills four
   pointers with a `dec edx` loop; an `int` loop unrolled. Conversely `0x2D3A0` (unrolled six-slot reset)
   needs `int`. Pick the counter type from whether the original unrolled.
3. **A constant loop over a two-byte array becomes one word store.** `for (char p = 0; p < 2; p++)
   stop[p] = true;` gives `mov word ptr [x], 0x101` (0x18250, 0x21920); two statements don't merge.
4. **`bool` returns zero-extend when the compiler can't prove the caller only reads AL.** Two cases:
   - `IsInRegion` (0x157940) returns `char`: with `bool` every arm gets `xor eax,eax` before `sete`.
   - `CPad::IsComboHeld` (0x21210, app/padcombo) matches as `bool` written as one `return a && b && ...;`;
     that keeps the callee's `mov eax,1/xor eax,eax` and makes the caller (0x17B70) test AL. With the
     current `int` return, 0x17B70 can't match (merge item below).
5. **Parameter order shows in argument set-up order.** `GetPads(out, player)`: the caller sets `out`
   (EDI) last, then `player` (AL). With `(player, out)` the two set-ups swapped.
6. **`switch` with a fall-through default vs if-chains.** Region and type lookups (0x157630, 0x157C20,
   0x1581F0, 0x158340, 0x1579A0) need `switch`; if-chains give the reverse block order.
7. **The CRT `strcpy`/`strcat` intrinsics:** `strcpy` keeps the source pointer in a register.
   A hand-written copy loop on a stack parameter writes the pointer back to its slot each iteration
   (`CLoadQueue::Load`).
8. **Classes with `__int64` members and virtuals:** the vfptr is padded to 8, so the first member sits
   at +8. The tournament has an int at +4: it derives from a pure-virtual task base, so its members start
   right after the base's 4-byte vfptr.
9. **Tail duplication is a source-shape signal.** `while (m_head != m_tail)` vs `if (...) do {...}
   while (...)` changes which loads LTCG CSEs: the `while` form matched in `CLoadQueue::Update`, and the
   `do { if (head) break; ... } while (id == 0)` form matched `Cancel` (its `while` form used EDI as a
   temp, which made `id` arrive in EAX and be copied).
10. **The ValueDB int registration is inline code** (0x1AEDB0 plus six field stores and the
    Apply/IsFileEnabled/Notify sequence), with the cfg pointer loaded once and passed through. The min
    and max fields are stored as integer zero, so they may be a union in the game.

## loadqueue (recipe fix)

Ported from `research/phase4/conventions/cases/core/loadqueue_conv*.cpp`:
- `ShowDiscError` is declared `__declspec(noreturn)` in `include/core/loadqueue.h`.
- `harness/core/loadqueue.standins.cpp` uses the validated stand-ins (noreturn loop; `CFileDevice::Open`
  with `this` in ESI, two pinned stack arguments).
- `Load` keeps `this` in memory with dead asm (`if (0) { __asm mov eax, this }`), because `src/` can't
  include `harness/common/conv.h`. **Tool proposal:** a `CONV_STACK_THIS` in `include/core/` for `src/`.

Then:
- **Update matches**: a `while` retire loop and the address-taken `g_fileDevice` (rule 1).
- **Cancel matches**: tail-trim loop as a do-while with the head test as a `break` (rule 9).
- **Load** is down to register choice: m_head re-read in the inner compaction loop, and the value/index
  load order in the field stores. `strcpy` fixed the name copy.
- **The ctor** still gets `this` in EAX, not EDX. Pointer, reference, unsigned and NULL forms all failed.

The driver now passes the game object as a parameter (the game reaches the queue through
`CB3Game`'s `this`), and `g_fileDevice` is address-taken.

## Not matched

| VA | Function | What differs |
|---|---|---|
| 0x11030 | `CLoadQueue::CLoadQueue` | `this` EAX vs EDX |
| 0x11240 | `CLoadQueue::Load` | ECX/ESI choice in the compaction loop; field-store load order |
| 0x179D0 | `CInput::ButtonAPressed` | the two hoisted constants load in the other order |
| 0x17B70 | `CInput::AnyComboHeld` | `test eax,eax` vs `test al,al`: needs `bool IsComboHeld` (rule 4) |
| 0x18B30 | `SwitchSaveFlow` | the game compares the state id from registers, this build from memory |
| 0x1F7C0 | `RegisterRumbleTuning` | `xor eax,eax` / `mov edx,name` set-up order before 37 RegisterFloat calls |
| 0x219C0 | `CInput::ReleasePlayer` | `player` on the stack (ret 4) and a tail per exit; the game keeps it in BL |
| 0x21A50 | `CInput::Poll` | first draft (device vtable placeholder) |
| 0x2D400 | `CSeries::Slot1` | the reset loops: int unrolls, char counts in AL; the game has an int loop that doesn't unroll |
| 0x2D510/0x2D530/0x2D5B0 | series stage loading | the game computes `current+8` with an explicit `add`; this build folds the 8, which moves `this` |
| 0x2D6C0 | `CSeries::Score` | sort-loop allocation |
| 0x2D8F0 | `CTournament::Slot7` | sort-loop allocation (count spilled) |
| 0x156D50, 0x156F20 | debug draws | first drafts |
| 0x157B40 | `GetCourseStatus` | profile pointer vs region in EBX; inlined `IsInRegion` tail-merges |
| 0x157CE0, 0x158400 | event counting/status | first drafts |
| 0x158050/0x158080/0x158120 | event lookups | event arrives in EAX here, ECX in the game; otherwise the same code |

## Split corrections

- **0x156EB0 is not a function.** It is the tail of 0x156D50, whose code runs to 0x156F1C. `assets/hulldebug`
  is 0x156D50-0x156F20 and `assets/meshdebug` starts at 0x156F20 (one function).
- **0x21B40 (start of `profiles.cpp`) is `CInput::OutputRumble`**, and `input/padassignment` (0x21920-0x21B40) is
  input code too (`ReleasePlayers`, `ReleasePlayer`, `Poll`). The "profile" label fits neither. They share
  the inline `CInput::SendRumble`, so they are probably one input TU together with 0x21B40.
- **`game_001`/`input/menuinput` are one family** (menu queries on `GetPads`). Their CSV segments differ, so
  they're kept as two files.
- `track/championshipchallenge.cpp` holds three classes: the series task 0x3A962C, the free functions
  `SeriesFinish`/`SeriesAbort` and the single-race task 0x3A987C (0x2D780-0x2D7A0).
- `game/memorymanager.cpp` is the head of the `CStatusTable` module that `game_007`/`game_008` continue.

## Merge items

- **`include/game/input.h`**:
  - `AnyPressed(bool)` and `Func_179D0(bool)` (front end, `C_vt_003ABEFC`) are `MenuAccept(char player)`
    (0x17790) and `ButtonAPressed(char player, bool edge)` (0x179D0). The front-end source and harness
    still use the old names.
  - `kMenuNumRepeats` is 31 now (0x18110 resets 31; `CMenuInput` is 0x17C bytes and the old `pad154`
    is gone; `CPad` is still 0x188).
  - `CInput`'s first 0x98 bytes are named now: `ports[4]`, `active[4]`, `numActive`, `rumbleEnabled`.
  - `CPadDevice` is polymorphic in the game (vtable slots: Update +4, EnableRumble +8, Open +0xC,
    Close +0x10). `input/padassignment` uses a cast view, because the `game_005` harness defines plain
    `CPadDevice` globals.
  - `g_padDevices` is `g_game.input.devices`.
- **app/padcombo**: make `CPad::IsComboHeld` `bool`, written as one `return ... && ...;` expression. It still
  matches, and 0x17B70 then matches (checked in a scratch build).
- **`include/cg1/statemachine.h`**: `CStateMachine::SetState` (0x146E0) must be a header inline. Both
  task modules inline it (0x2D270, 0x2D300, 0x2D5B0, 0x2DB60), while gamemodes and locks call it out of
  line. `include/track/series.h` has a copy (`FlowSetState`) until then.
- **`include/game/memorymanager.h`**:
  - `Update` (0x18BD0) and `TryLock` (0x19110) are virtual in the game, so the base vtable needs them.
  - The records really start one word later. `CLock` (busy, owner, pad, value) = `CStatusRec` + 4.
- **`include/game/b3game.h`**:
  - `CB3Game::Set2f0` is inlined by 0x2D270, so it must be a header inline too.
  - `CStageBase + 8` is a race set-up block (`CRaceSetup` in `track/series.h`: track +0, race ids +8,
    event +0x68, race args +0x70, path +0xAC).
- **`include/assets/progressiondata.h`**: `g_vehicleIds` (0x39D870) entries are named like `1G0000USC3V1`
  (region at [6], course at [8]); assets_010 uses them as course entries. The name may be wrong.
- **ValueDB**: `include/cg1/valuedb.h` and `include/physics/valuedb.h` still need merging. The rumble TU
  uses the cg1 one.
- **`CRacer::Retire`** (0x18E050, this=EAX, ret 4) was added to `racers.h`.

## Proposed `config/symbols.csv` rows

```
0x00011030,CLoadQueue::CLoadQueue,func,this=edx,guess,core/loadqueue,
0x000110E0,CLoadQueue::Update,func,this=edi,matched,core/loadqueue,
0x00011240,CLoadQueue::Load,func,"all stack, ret 0x14",guess,core/loadqueue,
0x000113F0,CLoadQueue::Cancel,func,"this=esi id=edi ret=al",matched,core/loadqueue,
0x00017790,CInput::MenuAccept,func,"this=esi player=al ret=al",matched,game_001,"menu rep 4; sets m_b38"
0x000177D0,CInput::MenuSelect,func,"this=esi player=al",matched,game_001,
0x00017810,CInput::MenuBack,func,"this=edx player=al",matched,game_001,
0x00017850,CInput::MenuUp,func,"this=edx player=al",matched,game_001,
0x00017890,CInput::MenuDown,func,"this=edx player=al",matched,game_001,
0x000178D0,CInput::MenuLeft,func,"this=edx player=al",matched,game_001,
0x00017910,CInput::MenuRight,func,"this=edx player=al",matched,input/menuinput,
0x00017950,CInput::MenuPressed19,func,"this=edx player=al",matched,input/menuinput,
0x00017990,CInput::MenuPressed10,func,"this=edx player=al",matched,input/menuinput,
0x000179D0,CInput::ButtonAPressed,func,"this=esi player=al edge=bl",guess,input/menuinput,
0x00017A70,CInput::MenuPressed12,func,"this=edx player=al",matched,input/menuinput,
0x00017AB0,CInput::MenuPressed13,func,"this=edx player=al",matched,input/menuinput,
0x00017AF0,CInput::MenuPressed16,func,"this=edx player=al",matched,input/menuinput,"no callers"
0x00017B30,CInput::MenuPressed17,func,"this=edx player=al",matched,input/menuinput,"no callers"
0x00017B70,CInput::AnyComboHeld,func,this=edx,guess,input/menuinput,
0x00017BB0,CInput::GetPads,func,"this=edx out=edi player=al",matched,input/menuinput,
0x00018110,CInput::ResetMenus,func,"this=edx ret=al",matched,game_006,
0x00018170,CInput::Update,func,this=eax,matched,game_006,"per frame"
0x000181C0,CInput::IdleTime,func,"this=edx player=al ret=xmm0",matched,game_006,
0x00018210,CInput::MarkActive,func,"this=edx player=al",matched,game_006,
0x00018250,CInput::StopRumble,func,this=eax,matched,game_006,
0x00018280,CInput::StartPressed,func,"this=edx ret=al",matched,game_006,
0x00018B30,SwitchSaveFlow,func,,guess,locks,"MCSLAVSAVING / MCMASTSAVING"
0x00018B90,NotifyMenuFlow,func,"a=edx b=stack",matched,locks,"inlined CStateMachine::Notify on g_menuFlow"
0x00018BD0,CStatusTable::Update,func,thiscall,matched,locks,"virtual; tail-jumped from 0x23800"
0x000190F0,CStatusTable::SetMode,func,"this=eax mode=ecx ret=al",matched,locks,
0x00019110,CStatusTable::TryLock,func,thiscall,matched,locks,"virtual; tail-jumped from 0x23994"
0x0001F7C0,RegisterRumbleTuning,func,,guess,input/rumbletuning,"47 ValueDB variables"
0x000201A0,UnregisterRumbleTuning,func,,matched,input/rumbletuning,
0x00021920,CInput::ReleasePlayers,func,this=edi,matched,input/padassignment,
0x000219C0,CInput::ReleasePlayer,func,"this=edi player=bl",guess,input/padassignment,
0x00021A50,CInput::Poll,func,this=edi,guess,input/padassignment,"tail-jumps to CInput::Update"
0x00021B40,CInput::OutputRumble,func,this=edi,matched,profiles,
0x0002D270,SeriesFinish,func,,matched,track/championshipchallenge,"inlined SetState(MFS_LOADINGS)"
0x0002D300,SeriesAbort,func,,matched,track/championshipchallenge,
0x0002D380,CSeries::Slot0,func,thiscall,matched,track/championshipchallenge,"vtable 0x3A962C"
0x0002D3A0,CSeries::ResetStandings,func,this=eax,matched,track/championshipchallenge,
0x0002D400,CSeries::Slot1,func,thiscall,guess,track/championshipchallenge,
0x0002D490,CSeries::Slot2,func,thiscall,matched,track/championshipchallenge,
0x0002D4B0,CSeries::Restart,func,"this=edx undo=al",matched,track/championshipchallenge,
0x0002D510,CSeries::Slot5,func,thiscall,guess,track/championshipchallenge,
0x0002D530,CSeries::Slot6,func,thiscall,guess,track/championshipchallenge,
0x0002D560,CSeries::Slot7,func,thiscall,matched,track/championshipchallenge,
0x0002D5B0,CSeries::LoadStage,func,"this=edx stage=eax",guess,track/championshipchallenge,
0x0002D6C0,CSeries::Score,func,"this=stack ret 4",guess,track/championshipchallenge,
0x0002D780,CSingleRace::Slot0,func,thiscall,matched,track/championshipchallenge,"vtable 0x3A987C"
0x0002D790,CSingleRace::Slot5,func,thiscall,matched,track/championshipchallenge,
0x0002D7A0,CSingleRace::Slot6,func,thiscall,matched,track/championshipchallenge,
0x0002D7B0,CTournament::Slot0,func,thiscall,matched,track/tournament,"vtable 0x3AA0F8"
0x0002D880,CTournament::Slot1,func,thiscall,matched,track/tournament,
0x0002D8F0,CTournament::Slot7,func,thiscall,guess,track/tournament,
0x0002D9F0,CTournament::Slot5,func,thiscall,matched,track/tournament,
0x0002DAB0,CTournament::Slot6,func,thiscall,matched,track/tournament,
0x0002DB60,CTournament::LoadRace,func,"this=stack ret 4",matched,track/tournament,
0x00156D50,CSkeleton::DrawDebug,func,"this=esi model=eax ret 4",guess,assets/hulldebug,
0x00156F20,DrawMeshNormals,func,cdecl,guess,assets/meshdebug,
0x00157190,CVehicleTables::Init,func,this=eax,matched,assets_006,
0x001571C0,CIdList::Contains,func,"this=eax ret 8",matched,assets_006,
0x00157210,CIdList::GetVehiclePath,func,"out=eax ret 8",matched,assets_006,"pveh/CLAS/NAME"
0x001572C0,CIdList::IndexOf,func,"this=ecx ret 8",matched,vehiclelist,
0x00157300,GetVehicleClass,func,cdecl,matched,vehiclelist,"COMP..TSPC"
0x00157440,CIdList::GetNthOfClass,func,"all stack ret 0xc",matched,vehiclelist,
0x001574A0,CIdList::CountOfClass,func,"this=ebx ret 4",matched,vehiclelist,
0x001574F0,CIdList::GetTrackPath,func,"out=eax ret 8",matched,vehiclelist,"tracks/US/C1_V1/"
0x001575A0,CIdList::IsEnabled,func,"this=esi ret 8",matched,assets_007,
0x001575F0,CIdList::Find,func,"this=ecx ret 8",matched,assets_007,
0x00157630,CIdList::GetRegion,func,"ret 8",matched,assets_007,
0x00157940,IsInRegion,func,"entry=eax region=stack ret=al",matched,assets_010,"inline; char return"
0x001579A0,IsOnCourse,func,"region=eax entry=ecx",matched,assets_010,
0x00157A60,GetCourse,func,"region=eax entry=ecx",matched,assets_010,
0x00157B40,GetCourseStatus,func,"profile=ebx 2 stack",guess,assets_010,
0x00157C20,EventText,func,cup=eax,matched,assets/events,
0x00157CE0,CountCourseEvents,func,,guess,assets/events,
0x00157E60,FindEvent,func,cdecl,matched,assets/events,
0x00157ED0,FindEventVehicle,func,cdecl,matched,assets/events,
0x00157F90,FindEventClass,func,cdecl,matched,assets/events,
0x00158050,GetEventMember,func,"event=ecx n=edx",guess,assets/events,
0x00158080,IsEventOnCourse,func,"event=ecx 2 stack",guess,assets/events,
0x00158120,GetEventCourse,func,"event=ecx 1 stack",guess,assets/events,
0x001581F0,EventKindText,func,event=eax,matched,assets/events,
0x00158260,GetCupType,func,cdecl,matched,assets/events,
0x001582D0,GetEventTrack,func,cdecl,matched,assets/events,"0A0000USC3V1 -> US_C3_V1"
0x00158340,GetEventType,func,event=ecx,matched,assets/events,
0x00158400,GetRegionCourseStatus,func,cdecl,guess,assets/events,
0x004D2000,g_vehicleList,data,,likely,vehiclelist,"CIdList (pveh/vlist.bin)"
0x004D3000,g_trackList,data,,likely,vehiclelist,"CIdList (Tracks/tlist.bin)"
0x0039DF38,g_events,data,,likely,assets/events,"73 x CgsID or group index"
0x003ED0F8,g_eventGroups,data,,likely,assets/events,"7 pointers"
0x0039E778,g_eventGroupSizes,data,,likely,assets/events,
0x0039EBC0,g_trackVariants,data,,likely,assets/events,"36 x US_C1_V1..."
0x0039E798,g_courses,data,,likely,assets/events,"US 6, EU 8, AS 4"
0x0039DD38,g_courseIds,data,,likely,assets_010,
0x003C83E4,g_rumbleGroups,data,,likely,input/rumbletuning,
0x003C8410,g_rumbleCfg,data,,likely,input/rumbletuning,
0x003F9A30,g_saveFlowMaster,data,,likely,locks,"CStateMachine, vtable 0x3AAE00"
```

## Friction

- `src/` can't include `harness/common/conv.h` (ltcgfull uses only `include/`). Dead asm is written
  out by hand in `CLoadQueue::Load`.
- Stand-in sources that `#include` other TUs' `src/` files work well, but two of them can't share one
  file when they define the same helper class. Split them into one `harness/<tu>.<name>.cpp` per include.
- `g_menuFlow` (a `CMenuFlow` with a constructor and screens) can't be instantiated in a small harness.
  `/ALTERNATENAME` onto plain storage works (`harness/track/championshipchallenge.standins.cpp`).
- Shared headers with virtuals (`CStatusTable`, `CPadDevice`) can't grow virtuals without breaking
  other agents' harnesses, which must then define them. Pinning plain members to thiscall is the workaround.
- Scratch helpers are in `build/agent_w2f/`: `var.py` (variant runner), `tudis.py` (TU disassembly
  listings), and `rumble_gen.py` (generates `src/input/rumbletuning.cpp` from the disassembly).
