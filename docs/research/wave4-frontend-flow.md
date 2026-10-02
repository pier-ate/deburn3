# Wave 4: front end flow (`W4A_frontend_flow`), partial

Harness flags throughout: `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. Scratch: `build/agent_w4s_frontend-flow/`
(`d.py` = aligned per-function diff of harness output, `needs.py` / `tree.py` = alignment analysis of the
original). The agent ran out of session budget; most of the assigned TUs were not started.

## Results

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x0005FFD0 | 326 | NONMATCHING | ~12 | i in EBP not EBX; `again` flag gives setne/test |
| 0x00060120 | 629 | **MATCH** | ~6 | RNG written as separate statements (rule 1) |
| 0x000F3170 CSprite::SetAngles | 53 | **MATCH** | 1 | |
| 0x000F31B0 CSprite::SetScale | 41 | **MATCH** | 1 | |
| 0x000F2E70 CGlobeMesh::Build | 390 | NONMATCHING | 3 | game does not hoist lat clamp / lat*90-90; Rotation convention |
| 0x000F3000 GlobeDirection | 225 | NONMATCHING | 2 | out-of-line CMatrix::Rotation / TransformPoint conventions (only difference) |
| 0x000F30F0 InitGlobeSprite | 121 | NONMATCHING | 6 | draw-callback store vs owner-id load order |
| 0x00066AC0 C_vt_003AC1B8::ShowCar | 173 | NONMATCHING | 6 | allocation (owner in ECX:EDX, flag byte in stack slot) |
| 0x00066310 C_vt_003AC1F8 OnMessage | 379 | **MATCH** | 6 | frame via aligned stand-ins (rule 2) |
| 0x00069210 C_vt_003AC1F4 OnMessage | 157 | NONMATCHING | 4 | frame matches; register allocation (this EDI+spill, zero in EBX) |
| 0x000692B0 C_vt_003AC138 OnMessage | 129 | **MATCH** | 5 | |
| 0x00069340 / 0x000693F0 / 0x00069440 (C_vt_003AC138 helpers) | 143/70/32 | NONMATCHING | 2 each | `this` stack-homed with push ecx pad; pad missing |

Matched 5 of 16 attempted (about 165 assigned). Not started: all other TUs (render_003/004/005/006, rest of
fe3d, the other C_vt_* flow TUs, flow_003/004/007/014/018/019, loadscreen). Deferred (>= 0x600): 0x66490
(0x607), 0xF7C20, 0xF6DC0, 0xF5D50, 0xF31E0 (10187), 0x64BD0, 0x655A0 (0x650), 0x65BF0, 0x66C40, 0x67EB0, 0x6BC40
is 0x534 (not deferred), 0x64580 (0x3A0, not deferred).

## New matching rules

1. **Inline RNG step**: write `r.a = (r.a<<16) + (short)((unsigned)r.a>>16); r.a += r.b; r.b += r.a;` (separate statements,
   see `FeRandInt` in `include/frontend/eventcars.h`). `CRandom::Int()` as written loads the words in the wrong order;
   this form fixed 0x60120 and the RNG in 0x5FFD0. Probably also fixes `PickRandomUnlocked` (screens_031) (merge item).
2. **The `push ebp; mov ebp,esp; and esp,-8; push ecx` frame of flow OnMessage handlers** (26 handlers in 0x64500-0x6F800,
   previously "unexplained rule 5") comes from the callees: the original callee chain reaches a function with an
   8-aligned local and no own `and esp` (EBP frame without `and`, e.g. 0x977D0, 0xC9240). Check with
   `build/agent_w4s_frontend-flow/needs.py <callee VAs>` (prints NEEDS-ALIGNED). Reproduce in the harness with
   `W4A_NEEDS_ALIGNED()` (`harness/frontend/flow/w4a_align.h`) at the top of every stand-in whose original callee is
   NEEDS-ALIGNED: a named escaping `CVec2` plus a shared non-inline leaf that holds one too. Both levels are required
   (experiments in `build/agent_w4s_frontend-flow/exp/e1..e12.cpp`). Handlers calling only non-needing callees (0x83500, 0x80290, ...) have no frame.
3. **Stand-in `this` in ESI arrives directly** only if the stand-in never modifies it (no `(int)this + 4`; use field loads) and
   uses it twice after a call; a constant `this` (one call site) is propagated into the stand-in, so add a second call with a
   volatile pointer from the driver.
4. A bare `inline` copy of `CIdList::Contains` with `inline` in the stand-in is inlined; the game inlined the loop twice and
   called the real one once: write the loop out as a local inline (`InVehicleList`) and call `Contains` once.
5. `switch (x) { case 4: ... case 5: ... }` gives the game's `sub eax,4; je; dec eax; jne`; an if-chain gives `cmp`.
6. Header-inline `CMatrix::Rotation` / `TransformPoint` are called out of line in the game (0x11900 axis=EAX slot pushed, 0x13CA0);
   from a header they are compiled with other conventions, so every caller is NONMATCHING until stand-ins can pin them.

## Split / naming corrections

* 0x5EB90 `IsTeamEvent` is called with no arguments and preserves ECX/EDX (stand-in must touch only EAX).
* 0x3FA5C4 is the scratch-buffer `CLock` (`value` = buffer); 0x4A1D80 holds its buffer (the globe mesh: 3 tables of 33x65 CVec4:
  up 0x0, dir 0x8610, pos 0x10C20). 0x408F10/20/30 are the unit X/Y/Z CVec4.
* 0x66AC0 is `C_vt_003AC1B8::ShowCar(CgsID car, int colour)` (unused `this`, `ret 0xC`); 0x717B0 is a `C_vt_003AC044` method (this + 9 args, `ret 0x28`).
* g_eventRequest +0x30 is the current slot (0x463B20), +0x3C a shade per slot, +0xC0 colours; 0x5FFD0 / 0x60120 are `CEventCars::PickRandomCars/PickCar`.
* 0x463C08 holds a pointer used with +0x00 id / +0x08 type==2 here but `g_seriesInfo` (+0x30) in track/series.h: conflicting views.

## Merge items (header owners)

* `include/game/eventrequest.h`: fold `CEventCars` (include/frontend/eventcars.h) / `CEventView` (flowscreens.h) fields into `CEventRequest`.
* `include/core/random.h`: `CRandom::Int()` body as in rule 1.
* `include/frontend/screenmgr.h`: real members for the view structs added to `flowscreens.h` (CCarShowView, CChoiceView, CDetailView, CExtras*, CMovieScreen, CPopupView); `g_fe_463C64` = `g_tourPairs`.
* New headers: `include/frontend/eventcars.h`, `include/frontend/fe3d.h`. Edited (owned): `menuflow.h` (ShowCar, C_vt_003AC1F4 m_mode, C_vt_003AC138 m_phase + helpers), `flowscreens.h`.

## Proposed config/symbols.csv rows

```
0x0005FFD0,CEventCars::PickRandomCars,func,"this=esi ret 4",guess,src/frontend/frontend_001.cpp,NONMATCHING
0x00060120,CEventCars::PickCar,func,"this,cls stack ret 8",matched,src/frontend/frontend_001.cpp,
0x000F2E70,CGlobeMesh::Build,func,"this=eax",guess,src/frontend/render/fe3d.cpp,NONMATCHING
0x000F3000,GlobeDirection,func,"lon=xmm0 lat stack ret 4 slot=edi",guess,src/frontend/render/fe3d.cpp,NONMATCHING
0x000F30F0,InitGlobeSprite,func,"spr=eax",guess,src/frontend/render/fe3d.cpp,NONMATCHING
0x000F31E0,DrawGlobe,func,cdecl,likely,,"10 KB sprite draw callback"
0x00066AC0,C_vt_003AC1B8::ShowCar,func,"this unused ret 0xC",guess,src/frontend/flow/C_vt_003AC1B8.cpp,NONMATCHING
0x00066310,C_vt_003AC1F8::OnMessage,func,thiscall,matched,src/frontend/flow/C_vt_003AC1F8.cpp,
0x00069210,C_vt_003AC1F4::OnMessage,func,thiscall,guess,src/frontend/flow/C_vt_003AC1F4.cpp,NONMATCHING
0x000692B0,C_vt_003AC138::OnMessage,func,thiscall,matched,src/frontend/flow/C_vt_003AC138.cpp,
0x00069340,C_vt_003AC138::ResultMenu,func,"b=eax this stack ret 4",guess,src/frontend/flow/C_vt_003AC138.cpp,NONMATCHING
0x000693F0,C_vt_003AC138::ResultSub,func,"b=eax this=esi",guess,src/frontend/flow/C_vt_003AC138.cpp,NONMATCHING
0x00069440,C_vt_003AC138::ResultMovie,func,"b=eax this=ecx",guess,src/frontend/flow/C_vt_003AC138.cpp,NONMATCHING
0x000717B0,C_vt_003AC044::Show,func,"this+9 stack ret 0x28",likely,,
```
