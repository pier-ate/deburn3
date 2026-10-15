p593_glue: the 30 unannotated B3_MVP-only blocks (list from build/mvpdrafts.py)

Kinds: A = MVP glue kept, B = draft of a real function (annotated or already annotated), C = dead, removed.

file:line | kind | reason | action
src/audio/audio_014.cpp:1774 | A | SND_MOD guard: divide by zero while CVehicleAudioSet::Init 0x137F50 is a trap | kept (comment explains)
src/audio/audio_019.cpp:34 | B | 0x152800 SDspFilterSlot::Create; annotation sits on the line above the #if | kept; mvpdrafts.py now counts it. Has B3_FINAL_DRAFTS arm (esc65), so it can't leave B3_MVP: it is already built in the final link
src/camera/C_vt_003AA0C4.cpp:166 | A | Vec4NegPlain is an alias of operator-, call the thiscall form | kept
src/camera/cameratuning.cpp:969 | B | 0x162a90 PlaceAt, tagged DISABLED-FUNCTION (a tag finallink.py reads; not changed to FUNCTION) | kept. Already in the final link (B3_FINAL_DRAFTS); harness-visible costs the matches (comment)
src/cg1/online/C_vt_003AC6F8.cpp:2057 | B | 0x1bca20 LobbyTranslateError, DISABLED-FUNCTION; harness MATCH but its real body breaks LobbyGameCallback 0x1BAF10 | kept; candidate to leave B3_MVP only if 0x1BAF10 can be fixed
src/debug/entitymgr.cpp:1706 | A | SEntityMgrInit: the TU's .CRT$XCU vtable init the XBE does elsewhere | kept (comment explains)
src/debug/entitymgr.cpp:2242 | A | Mvp_RenderStreamCube_1ADA40 forwarder to the real RenderStreamCube; used by render/water.cpp:1104/1177 and a harness stand-in | kept
src/debug/entitymgr.cpp:2254 | A | SetVSConstant4/1 forwarders to d3d8ltcg fastcall exports (traps otherwise) | kept
src/debug/entitymgr.cpp:2271 | B | 0x1ae340 EntityMgr_Prepare; annotation above the #if; also compiled in the harness with /DB3_PREPARE_CASE | kept; counted by mvpdrafts.py now. Not movable out of B3_MVP: the harness stand-in drops it unless B3_PREPARE_CASE
src/frontend/screens/C_vt_003ABF1C.cpp:456 | A | Slot1 = NullFunction 0x20CD0 in the vtable; the harness driver has its own stand-in | kept
src/frontend/screens/C_vt_003ABFB4.cpp:88 | B | 0x80BD0 CExtrasCredits::Show; annotation (NONMATCHING no stand-ins for its 14 callees) above the #if | kept; counted by mvpdrafts.py now. Has B3_FINAL_DRAFTS
src/frontend/widgets/C_vt_003AB4C0.cpp:272 | B | 0xCA090 SetHelp; annotation above the #if (NONMATCHING, harness re-homes `help` and SetHelpOne 0xC9F10 regresses) | kept; counted now
src/frontend/widgets/C_vt_003AB518.cpp:10 | A | includes for the 0xC3E90 draft (annotated block below) | kept (comment explains)
src/frontend/widgets/widgets_001.cpp:39 | A | DrawFeSolidQuad alias of Draw2DStrip (was a trap) | kept
src/frontend/widgets/widgets_007.cpp:1214 | A | vtable 0x3AB4A8 slots 0/1 (shared nop NopArg 0x249B0, Func_ED140 as Release); harness drivers keep stand-ins | kept
src/game/eventrecords.cpp:271 | B | 0x5ec40 PickEventCar, DISABLED-FUNCTION; enabling it in the harness regresses SetupMultiRace 0x5F4A0 | kept; counted now. Has B3_FINAL_DRAFTS
src/hud/hudsigns.cpp:197 | A | Mvp_SignStyle0 accessor + CSpriteLayer::CreateNode forwarder (alias of CFeNode::AddChildAt 0x1C15A0) | kept
src/net/netsession.cpp:649 | A | SNetSessionInit: session constructor 0xFC3D0 from the XBE's static initialiser, vtables from the blob | kept
src/physics/corona.cpp:122 | A | DrawShapePool alias of CShapeParticlePool::Draw, called directly | kept
src/render/eatrax.cpp:281 | A | CHudView::Render forwarder to CSpriteView::Render 0x1C67D0 (header clash) | kept
src/render/render_006.cpp:367 | A | releases the palette via D3DDevice_SetPalette instead of the by-address D3D_DestroyResource | kept
src/render/render_006.cpp:496 | A | SpawnFlare forwarder to SetupFlareA | kept
src/render/render_010.cpp:198 | C | Mvp_DrawStreamInstances_1ADD60 + helpers: nothing in src/include/harness referenced it (only docs/research/batches/p466_dbg.md) | REMOVED; mvplink 0 unresolved, traps unchanged
src/render/render_023.cpp:162 | C | only comments and re-declarations of FeViewPassA/B (real source in water.cpp, declared in frontend/feview.h) | REMOVED (replaced by a 2-line pointer comment)
src/render/sparks.cpp:251 | B | 0x453f0 DrawScrapes, DISABLED-FUNCTION; compiled in the final link via B3_FINAL_DRAFTS | kept; counted now
src/render/water.cpp:280 | A | XGSwizzleRect of the lobby texture in the MVP only (harness link crashes with those calls) | kept
src/traffic/traffic_001.cpp:144 | A | CGearbox::SelectGear returning the gear (alias of Select 0x121B50 with a different return) | kept
src/traffic/traffic_003.cpp:622 | C | Drive 0x1A7910 draft helpers (Mvp_Len3/Cross/Madd/Sub unused), an `#if 0` Setup 0x1A7210 draft (real Setup/Drive are above), a few includes and #undefs | REMOVED (whole block to EOF); mvplink 0 unresolved
src/vehicle/surfaces.cpp:766 | B | 0x111bd0 UnlinkSlot; annotation above the #if; has B3_FINAL_DRAFTS | kept; counted now
src/vehicle/vehiclemodel.cpp:1118 | A | include of physics/cardamage.h (not proven unneeded) | kept; added the one-line comment

Counts: A 18, B 9, C 3 removed.
A = audio_014, C_vt_003AA0C4, entitymgr 1706/2242/2254, C_vt_003ABF1C, C_vt_003AB518, widgets_001, widgets_007, hudsigns, netsession, corona:122, eatrax, render_006 x2, water:280, traffic_001, vehiclemodel = 18.
B = audio_019, cameratuning, C_vt_003AC6F8, entitymgr 2271, C_vt_003ABFB4, C_vt_003AB4C0, eventrecords, sparks, surfaces = 9.  C = render_010, render_023, traffic_003 = 3.  (18 + 9 + 3 = 30.)

How B was handled: all 9 B drafts already carry an address, in a `// FUNCTION:` line directly above the #if (5) or a `// DISABLED-FUNCTION:` line (4: 0x162A90, 0x1BCA20, 0x5EC40, 0x453F0). Moving or retagging them would touch other tools (finallink.py's DISABLED_RE; progress annotation hints), so instead build/mvpdrafts.py now counts an annotation in the comment lines just above the #if, and DISABLED-FUNCTION. It then reports 26 annotated functions in 26 blocks (17 + 9) and 18 glue-only blocks. None of the 9 can leave B3_MVP alone: each has a harness reason in its comments, and all have B3_FINAL_DRAFTS arms (entitymgr 2271 also B3_PREPARE_CASE).
No duplicate of a real definition outside the block was found for any B draft.

MVP link (python tools/mvplink.py --out build/mvp_p593): before pass 2 rc=0 unresolved=0 traps=216 (src 137, blob 79); after rc=0 unresolved=0 traps=216. (The first baseline attempt failed with C1083/Permission denied because I started two runs at once; the rerun is the baseline.)

TU counts (python tools/progress.py --no-map): traffic_003 3/8 -> 3/8; render_023 1/3 -> 1/3; render/render_010 0/2 -> 0/2 (baseline from build/progress.json: both differs); vehiclemodel 21/34 after (comment-only edit; no before recorded); the other TUs were not edited.

Files changed:
src/render/render_010.cpp
src/render/render_023.cpp
src/traffic/traffic_003.cpp
src/vehicle/vehiclemodel.cpp
build/mvpdrafts.py (untracked helper, regex extension)

New matching rules: none.
Split corrections: none.
Merge items: none (no include/ change). Tool note: build/mvpdrafts.py edit above; if the coordinator keeps it, move it to tools/.
Proposed symbols.csv rows: none.
Context pack/tool gaps: mvpdrafts.py missed annotations placed above the #if and DISABLED-FUNCTION tags (fixed: 9 of the 30 "glue-only" blocks were annotated drafts); mvplink.py has no lock, two concurrent runs into one --out collide (PermissionError on default.exe).
