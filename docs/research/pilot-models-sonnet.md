# Model pilot: sonnet agent

30 assigned functions. Result: 8 MATCH, 13 NONMATCHING (attempted), 9 not attempted. About 76
compile-and-compare attempts in total. Harness MATCH is per-function evidence only.

| va | size | result | attempts | note |
|---|---|---|---|---|
| 0x000F9170 | 0x5a | MATCH | 1 | `GetVehicleIcon(n=EAX, cls)`: vehicle-list icon texture by name; real callees built from their own sources |
| 0x000F9320 | 0xe8 | NONMATCHING | 8 | `CFeSpriteDef::SetupVehicleIcon`; game keeps `id` in EBX with five stack words (ret 0x14), here `id` stays on the stack whatever the declaration order |
| 0x000F9410 | 0x231 | NONMATCHING | 5 | `DrawFeIconSprite`; maths/calls match, zero constant hoisted to XMM4 and CVec2 temporaries scheduled differently (about 130 lines) |
| 0x0004FA10 | 0x289 | NONMATCHING | 9 | `CB3HUDCrashTimer::Refresh`; convention (this=EBX), loop and constants match; only stack-slot layout differs (47 lines). Update 0x4F9E0 and Init still MATCH |
| 0x0019D7F0 | 0x7d | MATCH | 3 | `BlockContains(bounds=EAX,pos=ECX)`: raw intrinsics with float locals whose address is taken |
| 0x0019D990 | 0xd5 | MATCH | 1 | `CStreamPool::Close` |
| 0x0019D870 | 0x118 | MATCH | 2 | `CStreamPool::Open(CgsID)`: needs `OpenFile` stand-in with this=ESI (copy the loadqueue stand-in body) |
| 0x0019CF20 | 0x1d6 | NONMATCHING | 9 | `CWorldStream::Follow`; about 17 lines differ (EAX re-compare of g_streamOwner folded; m_4C/m_48 load order; i/numA register swap). A `goto` layout was the closest |
| 0x0019D100 | 0x252 | NONMATCHING | 7 | `CWorldStream::Link`; game spills j and the cursor, keeps the far flag in BL |
| 0x001B3150 | 0x35 | NONMATCHING | 7 | `WStrCmp(a=EAX,b=EDX)`; VC rotates the loop and preloads, game tests at top and jumps back |
| 0x000FAC70 | 0xbc | NONMATCHING | 4 | `FeEndView`; game keeps the second stack arg on the stack (EAX load), here EDI whatever the copy form |
| 0x00179FD0 | 0x111 | NONMATCHING | 1 | `SetupBoostFx`; compiles, not compared in detail (depends on 0x179C90) |
| 0x00179C90 | 0x298 | NONMATCHING | 4 | `ComputeBoostFx`; game has flow=ECX, racer=EDI, view=EBX, fx=ESI, bar on the stack and flags tested before the ToMatrix calls |
| 0x00043EC0 | 0x26 | MATCH | 2 | `SetVertexShaderConstant4` stand-in: reg=ECX, data=EDX via a pinned `__fastcall` sink |
| 0x00043D40 | 0xb0 | MATCH | 2 | blend mode; `if (--mode == 0)` form |
| 0x00043850 | 0xc4 | MATCH | 1 | alpha blend + two stage states |
| 0x00043DF0 | 0xc7 | NONMATCHING | 3 | matrix * projection, transpose, draw mode 6; load/store order of the transpose and push order differ |
| 0x00043EF0 | 0xc7 | NONMATCHING | 1 | same as 0x43DF0, mode 2 |
| 0x00043BF0 | 0x142 | MATCH | 1 | texture bind (stage-state cache inlines) |
| 0x00096A90 | 0x6a | NONMATCHING | 2 | `COnlineScreen3ABF84::Slot0`; this/player ESI/EDI swapped, game frame has `and esp,-8` |
| 0x00023AB0 | 0x45 | NONMATCHING | 3 | slot 5 of the status table; register choice only. Non-virtual here (base declares `void V05()`) |
| 0x0018FFB0 | 0x160 | not-attempted | 0 | bit-stream reader with unknown record layout |
| 0x0017E150 | 0x16e | not-attempted | 0 | out of budget |
| 0x0017E2F0 | 0x192 | not-attempted | 0 | out of budget (`CRacerTags::Draw`) |
| 0x0004A660 | 0xdf | not-attempted | 0 | a tail fragment of a larger function (xmm0-7 live in, stack frame of the caller) |
| 0x0004D990 | 0xf2 | not-attempted | 0 | out of budget |
| 0x00049E40 | 0x181 | not-attempted | 0 | out of budget |
| 0x0004D130 | 0x1e0 | not-attempted | 0 | out of budget |
| 0x0004A470 | 0x1ef | not-attempted | 0 | out of budget |
| 0x00044170 | 0x2f2 | not-attempted | 0 | `DrawSparkList`, out of budget |

## Findings worth keeping

- `__fastcall` pinned sink: giving a stand-in a callee-saved/EDX register convention for the second
  scratch argument (SetVertexShaderConstant4 data in EDX).
- A callee-popped member stand-in that must take `this` in ESI: use the loadqueue `OpenFile` body
  (two opaque calls, `m_status` written last); a body with one call leaves `this` on the stack.
- Params used once as a whole aggregate stay on the stack in the game; I could not reproduce that
  for `FeEndView`'s bounds pointer.
- `if (--mode == 0)` reproduces `mov [g],eax; dec eax; jne`.
- A store through a pointer derived from `&m_field` (`links[0] = ...`) defeats CSE of neighbouring
  field loads like the game's reloads; a direct field store does not.
- 64-bit zero test: `*(unsigned __int64 *)&g_raceState.f0c == 0` gives `mov eax,[lo]; or eax,[hi]`.
- `near`/`far` are macros under the Windows headers: do not use them as identifiers.

## Proposed config/symbols.csv rows

```
0x000F9170,GetVehicleIcon,func,"n=eax cls=stack",likely,src/frontend/render/iconsprite.cpp,"icon texture by vehicle name; matched"
0x000F9320,CFeSpriteDef::SetupVehicleIcon,func,"this=esi size=edi id=ebx 5 stack ret 0x14",guess,src/frontend/render/iconsprite.cpp,"NONMATCHING"
0x000F9410,DrawFeIconSprite,func,"spr/ctx on stack",guess,src/frontend/render/iconsprite.cpp,"icon draw callback; NONMATCHING"
0x0004FA10,CB3HUDCrashTimer::Refresh,func,"this=ebx",guess,src/hud/crashtimer.cpp,"NONMATCHING stack layout"
0x0019D7F0,BlockContains,func,"bounds=eax pos=ecx",likely,src/world/worldstream.cpp,"matched"
0x0019D990,CStreamPool::Close,func,"this=esi",likely,src/world/worldstream.cpp,"matched"
0x0019D870,CStreamPool::Open,func,"this=ebx track=stack ret 8",likely,src/world/worldstream.cpp,"matched"
0x0019CF20,CWorldStream::Follow,func,"this=eax",guess,src/world/worldstream.cpp,"NONMATCHING"
0x0019D100,CWorldStream::Link,func,"this=esi",guess,src/world/worldstream.cpp,"NONMATCHING"
0x0018CAF0,RacerSection,func,"racer=eax",guess,src/world/worldstream.cpp,"racer stream section or -1 (not decompiled)"
0x001B3150,WStrCmp,func,"a=eax b=edx",guess,src/cg1/string/wstring.cpp,"NONMATCHING loop rotation"
0x000FAC70,FeEndView,func,"cdecl bounds=stack+8",guess,src/frontend/render/panelsprite.cpp,"NONMATCHING"
0x00179C90,ComputeBoostFx,func,"flow=ecx racer=edi view=ebx fx=esi bar=stack ret 4",guess,src/score/boostfx.cpp,"NONMATCHING"
0x00179FD0,SetupBoostFx,func,"racer=eax view=ebx fx=stack",guess,src/score/boostfx.cpp,"NONMATCHING"
0x00043EC0,DrawShadowConst5,func,"a/b on stack",likely,src/render/shadow.cpp,"matched"
0x00043D40,SetBlendMode,func,"mode=eax",likely,src/render/shadow.cpp,"matched"
0x00043850,SetAlphaBlendStages,func,,likely,src/render/shadow.cpp,"matched"
0x00043DF0,DrawShadowMatrix6,func,"matrix=eax a/b stack",guess,src/render/shadow.cpp,"NONMATCHING"
0x00043EF0,DrawShadowMatrix2,func,"matrix=eax a/b stack",guess,src/render/shadow.cpp,"NONMATCHING"
0x00043BF0,BindShadowTexture,func,"texture=eax",likely,src/render/shadow.cpp,"matched"
0x00096A90,COnlineScreen3ABF84::Slot0,func,"this=esi",guess,src/frontend/online/C_vt_003AC084.cpp,"NONMATCHING; belongs with C_vt_003ABF84"
0x00023AB0,C_vt_003AAE48::GetOwnerValue,func,"this=ecx ret 8",guess,src/gamemodes/gamemode.cpp,"slot 5; NONMATCHING"
0x004D6524,g_feViewRecord,data,,guess,src/frontend/render/panelsprite.cpp,"CFeViewRecord*"
0x004D6520,g_feView,data,,guess,src/frontend/render/panelsprite.cpp,"CFeView* (+0x58 handle)"
0x004A1D30,g_blendMode,data,,guess,src/render/shadow.cpp,"int"
0x0064AE18,g_racerTimers,data,"stride 0x3c",guess,src/hud/crashtimer.cpp,"float timeLeft first"
```

## Header changes wanted but not made

- `include/game/memorymanager.h`: slot 5 should be `virtual int V05(int type, int index)` (ret 8);
  C_vt_003AAE48's GetOwnerValue then becomes the override.
- `include/gamemodes/gamemode.h` (CB3GameMode): slot 17 `V17` is `int GetTitle()` (returns a text pointer).
- `include/game/racers.h`: CRaceState `f0c`/`f10` are one `unsigned __int64` (0x73A190); the world
  streamer tests it as one value.
- `include/world/worldstream.h` (added only): SStreamBlock link table at +0x12A (`SStreamLink`,
  17 x 0xA9), CWorldStream `m_1C4/m_1C8` are `SStreamBlock *`, `ReadyA` added.
- `include/hud/hudwidget.h`: `HudDrawPoly` is really `(origin, count, uvs, corners, colour)`
  (0x1C7710, corners=EAX colour=ECX); I declared `Draw2DPoly` in feicons.h instead.
- New headers I created: `include/frontend/feview.h`, `include/score/boostfx.h`; additions to
  `feicons.h`, `worldstream.h`, `wstring.h` (`WStrCmp`), `core/maths.h` (`AbsInt`, inline asm),
  `countdownwidget.h`.
- `harness/frontend/online/C_vt_003AC084.drv.cpp`, `harness/hud/crashtimer.*`, `harness/world/worldstream.*`
  gained real-source includes of vehiclelist/valuedb/track/texdict/render/matrix2d as stand-ins.
