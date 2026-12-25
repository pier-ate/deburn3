b4x: start values, literals and second names the masks hide (finished)

RESULT
Full progress.py at the end: 4193 / 4254 (0 lost; gains of the other agents included). 62 open, all of them in openlist except EA 0x213280 (known).
Relink b4x2 (snapshot i22 + 59 changed TUs, stubs): 4174 -> 4192, 19 gained, 1 lost (0x38200, a symbol-count tie, below).
addrcheck on it: exit 1, ONE row left: LITERAL 0xFB94A. Everything else 0 (b3x2: 5 LITERAL, 9 SPLIT, 4 WRONG-CALLEE). initcheck: 0 VALUE, 0 CTOR.

TABLE (no function was assigned as open; these had objects or operands wrong behind a score of 0)
va | before -> after | status | note
0x33130 | 0 -> 0 | MATCH | both products read their globals in the other order (g_flareProjX * g_flareScreenW); datacheck ORDER row gone
0x2A720 | 0 -> 0 | MATCH | m37x's new match: the two pool words of GmBreakerScale were crossed (0x73B924 / 0x73B930)
0x1205E0 0x1206D0 | 0 -> 0 | MATCH | 3.0 / 2.0 are the objects 0x3EBF64 / 0x3EBF68
0x1544C0 0x154800 | 0 -> 0 | MATCH | 0.75 are the objects 0x3EC95C / 0x3EC960
0x3AAD0 0x1C6B30, more sites in render2d_006, fe3d, C_vt_003AB368 | unchanged | - | D3D shadow copy -> D3DDevice_SetVertexShaderConstant
0x156400 | 0 -> 0 | MATCH | Direct3D_SetPushBufferSize instead of two private globals
0x4B4D0 | 159 -> 159 | NONMATCHING | reads g_signStyle[0] now; through the members 210, as floats 159
atoi: 0x77BC0 0xAE320 0xB0D20 0xB1EA0 0xB23F0 0x1B8DE0-0x1BD0A0 | unchanged | - | they called atol (0x2439E9); the game calls 0x243A41 = atoi (`jmp atol`)
0xFB900 | 0 -> 0 (14 with the object) | MATCH, literal kept | 9 builds, below

1. STATIC DATA WITH A CONSTRUCTOR TYPE
include/core/vec4init.h (new): SVec4Init, a plain 16-aligned x/y/z/w; the usual name is a macro that casts it to CVec4 &. In the
owning TU itself, not in a data TU of its own. tools/datadefs.py needs no exception.
13 objects: g_unitX/Y/Z 0x408F10/20/30 (fe3d), g_netWorldMargin 0x40A200 (net/C_vt_003AC6E8), g_skidLift 0x3FBD10 (skids),
kPickShade 0x408160 (C_vt_003AB4D0), kGlobeCamA/B 0x4070D0/E0 (C_vt_003AB530), kTagOrange/Red/Grey/Blue/Dim 0x416830-0x416870 (vehicle_012).
g_unitX, g_unitY, g_unitZ and g_netWorldMargin were zeros (g_unitZ: no definition) in the link, the rest right but made by start-up code.
tools/initcheck.py (new, tests tools/test_initcheck.py): start value of every data object of a finished link; exit 1 on VALUE / CTOR / POINTER.
tools/xcuvals.py: new classes CTOR (0 left) and INFILE (191: ours constant, the game computes it at start-up).
OPEN for the final link: 1307 STANDIN rows (globals and tables with no definition in src), 63 STATIC-HERE.

2. PORTDATACHECK ROWS
g_iEaThreadRun: fixed by the coordinator (e205cfcaa, one hour after that report was written).
g_carDescIds, kPlayMovie4: right; the tool compares one dword of padding behind the table (67 and 10 entries).
s_boxPos x2: right (0x4057B0, 0x404C70); the tool took the address of the comment above. The addresses now stand on the lines.
kRowChoices0 0x3942A4, s_boostVerts 0x3FCF38: right, and their lines already carry the address.

3. CONST ROWS
addrcheck only writes a CONST row after ALL bytes of the literal equal the game's object: 1391 rows (now 1454), 0 differ, 158 addresses.
The detail column now says whether the TU names the object. The 10 functions with two map symbols (0x157E60 0x162A90 0x6B7A0 0x6B830 0x6C8B0
0xF0CB0 0xEF600 0x5EBE0 0x2C080 0x485F0) are compared (the symbol whose mnemonics equal the game's): no unexplained row.

4. MERGE ITEMS OF b3x
- D3D globals: g_pD3DDevice, g_d3dDirtyFlags, g_d3dVSConstShadow, g_heapSize360A00/3609FC are gone from src (real API calls).
- g_hudFontStyle, g_bfSignStyle, s_signStyle: one object g_signStyle[3] 0x54F510, include/hud/signstyle.h (defined in hudsigns.cpp).
  Before, the countdown and the boost pop-up read two objects nobody filled in the whole-program link.
- 0x7547F0: include/camera/trackpointslot.h, one inline function's static for GetTrackPoint and 0xE0740.
- s_captionIds 0x3EB058 and g_kShakeDur 0x3F7368: NOT two names: `cmp reg, imm32` is the loop end of the array in front. addrcheck knows it.
- CEntTypeB: the bodies of CEntTypeB and SEntCarBase were equal and folded; now 0x3B11A0 and 0x3B1188 are two tables.
- CB3TableComponent::Release: tied to Func_ED140 by a linker alias (B3_WHOLE_PROGRAM only; the port has a forwarder). ApplyIncrease: the
  call names C_vt_003ABF04::Slot3 0x8A2F0.
- NetSessionLobbyCallbackA/B: tied to Func_FD710 / NotifyLobbyEvent by a linker alias in netsession.cpp. The real names in the callers
  cost 29 matches in the link (first relink b4x1), see final-link.md "b4x".
- audiogame.h: the two addresses added.
- LITERAL 0xFB94A (12.5 at 0x409880): not solved; float / const extern / static / pair, both operand orders 14, s.x in a local 144.

5. OPEN FUNCTIONS (68 at that time)
fieldcheck --abs/--args/--codeargs, callset, datacheck, constset, argroles, switchcheck: one wrong object, atol for atoi (0xB1EA0 and three more TUs).
The other rows are pairing noise of large diffs: 0x32020, 0xCE2B0, 0xF9CE0, 0xF31E0. The callset rows (0x19D400, 0x105BD0, 0x4A470, 0x5B670,
0x11D460) are bodies the game expands inline, not wrong callees.

6. LINKS (3 relinks, ~30 sublinks of 165-330 objects)
b4x1: 29 lost (the callbacks). b4x2: 19 gained, 1 lost. b4x_null (only the stub object): 0 gained; 2 lost, 0x6FDA0 and 0x7A1C0, whose slots
i22 named the wrong way round (fixed since). So the stubs cause neither 0x5F4A0 gained nor 0xBA6A0 lost in b3x's links: those come
from the replaced objects (b3x2 was linked on i21, 0xBA6A0 is not lost here).
0x38200 (harness MATCH, link 57): lost as soon as render_010.cpp has the real D3DDevice_SetVertexShaderConstant (sublinks: render_010 alone).
I read it as a symbol-count tie (tools/linkpad.py: a load of 0x4D537C before or after two byte stores), but did not prove it with a pad:
try the pad again at the next full run.

RULES (docs/research/final-link.md "b4x"; lines proposed for RULES.md)
- Static vector of a class with a constructor: SVec4Init + macro; run tools/initcheck.py on every finished link.
- `if (!(dirty & 0x10)) memcpy(shadow..)` in front of a ..NotInlineFast call = the public D3DDevice_* call, expanded from d3d8ltcg.
- After a new MATCH run `python tools/datacheck.py <tu>`: a sum or product of two globals can read them in the wrong order with score 0.
- A callback's real name can close a call cycle in the link; tie a second name with /alternatename where that costs matches.

MERGE ITEMS / FOR THE COORDINATOR
- port/: not built, not edited. src/assets/assets_001.cpp now calls Direct3D_SetPushBufferSize: I found no port definition, so the PC link will
  probably need a stub. port/xd3d/state.cpp:250 D3D_SetVSConstNotInlineFast has no caller in src. port/gamegaps/data_alias.cpp:15-18
  g_bfSignStyle can go (src uses g_signStyle). Mvp_SignStyle0 is gone from src.
- include/core/rdataconst.h lines 93-94 (g_k3EC95C, g_k3EC960) have no user. harness/render/render_010.shaderconst.cpp is empty, can be deleted.
- CB3TableComponent::Func_ED140 is Release (slot 1): rename tree-wide together with the port's forwarder, then drop the alias.
- symbols.csv: 0x54F510 renamed to g_signStyle (existing row). Proposed rows:
0x003EBF64,g_forceCapSpin,data,,likely,b4x,float 3.0 (0x12077D)
0x003EBF68,g_impulseCapSpin,data,,likely,b4x,float 2.0 (0x12064B)
- Lead: the "release index buffer" block (dev+0xF98) in radialblur / render_006 / Present2D is probably D3DDevice_SetIndices(NULL, 0) expanded.

CHECKS
tuscore --cmp per changed TU: 0 lost. addrcheck exit 1 (the LITERAL row). gate b4x: 0 errors. switchcheck: only the known 0x1BDE00. argroles: 0 rows.
annbind: 0. xcuvals: 0 DIFF, 0 CTOR; --operands 42 rows (18 OPVAL, 23 OPZERO, 1 OPULP), not read. test_addrcheck, test_initcheck, test_relink OK.
difftest: not run (no new MATCH of mine). PC build, xemu: not run.

BEHAVIOUR
Whole-program build: the four zero vectors, the countdown's and the pop-up's text style now hold the game's values. atoi/atol: same result.

FILES
include: core/vec4init.h, hud/signstyle.h, camera/trackpointslot.h (new); frontend/fe3d.h, hud/countdownwidget.h, debug/entitymgr_types.h,
  audio/audiogame.h, frontend/online/onlinefe.h
src: frontend/render/fe3d, net/{C_vt_003AC6E8,net_005,netsession}, render/{skids,radialblur,render_006,render_010,C_vt_003AB368},
  frontend/widgets/{C_vt_003AB4D0,C_vt_003AB530,widgets_007}, vehicle/{vehicle_012,playercarrumble}, audio/audio_020, assets/assets_001,
  cg1/render2d/render2d_006, cg1/online/C_vt_003AC6F8, frontend/online/{C_vt_003ABFA4,eatos,C_vt_003ABF84,C_vt_003AC0F0,C_vt_003ABF9C,C_vt_003AC094},
  frontend/screens/C_vt_003AC014, hud/{hud_002,hudsigns}, camera/camera_002, gamemodes/gamemodes_013
harness: frontend/render/fe3d.drv, net/net_005.drv, render/{render_006.drv,render_010.drv,render_010.shaderconst,render_010.lib.nogl,
  C_vt_003AB368.drv,C_vt_003AB368.strip}, cg1/render2d/render2d_006.drv, cg1/online/C_vt_003AC6F8.drv, assets/assets_001.drv, hud/hud_002.drv,
  frontend/online/{C_vt_003ABF84.drv,C_vt_003ABF9C.rank,C_vt_003AC094.libs.nogl}, frontend/screens/C_vt_003AC014.strncmp.nogl
tools: initcheck.py, test_initcheck.py (new), xcuvals.py, addrcheck.py, undefobj.py
config: addrcheck_ignore.txt, symbols.csv; docs/research/final-link.md
