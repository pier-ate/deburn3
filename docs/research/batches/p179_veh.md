p179_veh report
va | size | status | attempts | note
0x0018DE00 | 0x1cc | MATCH | 2 | DrawModel(CModelDrawView*) this=ESI. Reading the view+0x90 scale at each threshold (no local `scale`) stops the hoist above the lenSq store.
0x0018E0E0 | 0x1b7 | NONMATCHING | 6 | UpdateRacerGaps(CRacer*) __stdcall. Same instructions/control flow; XMM allocation differs (game: me-progress in XMM3, seg XMM1, join value XMM0; ours join value XMM1, seg XMM0) plus entry order (gap-pointer lea/numRacers load). tried: index vs pointer walk (pointer walk adopted), if/return vs single-result local, pos temp, by-ref result, theirs-before-mine.
0x0018FFB0 | 0x160 | NONMATCHING | 5 | CCarControls::Receive(CSnapshotBuffer*, bool full) this=EAX, ret 8. Frame (sub esp,8, basic buffer overlays the dead snap param slot, pkt reused for Pack output) matches. Differs: the game hoists m_cur (esi=[ebp+0x68]) for the remaining-bytes check and rewinds with lea eax,[ecx+edx-N] where ecx=base-base; ours hoists m_base and does cur-=N. tried: size-cur+base, size+(base-cur), cur local, split full/basic paths, unsigned compare.

New matching rules
- A float read (view->field) that sits after a store through an address-taken local (LengthSq's &lenSq) is hoisted above it when held in a named local; use the expression at each use site to keep it where the game has it (0x18DE00).
- A 3-byte packet local can share the dead stack-param slot (the game's Receive reads the 3-byte packet at the snap-param slot); seen automatically when pkt/basic are separate locals and snap is dead after the first use.

Split corrections
- 0x18E0E0 is 0x1b7 bytes (0x18E0E0-0x18E297); the start list has a false start at 0x18E230 (config/function_starts_vtable_agent.csv).

Merge items (additions only)
- include/vehicle/netsnapshot.h: CSnapshotBuffer gets `bool f84;` at +0x84 (sizeof 0x84 -> 0x88) and a comment on f7c/f80 (packets read/written).
- include/vehicle/carcontrols.h: forward decl `struct CSnapshotBuffer;` and member `bool Receive(CSnapshotBuffer *snap, bool full);` (0x18FFB0).
- src/vehicle/vehiclemodel.cpp defines non-static __stdcall UpdateRacerGaps(CRacer*) and DrawModel(CModelDrawView*) (view struct local to the file); callers 0x18D980 (UpdateRacerGaps) and 0x1AAF00/0x1AE6F0 family (DrawModel, this=ESI) need prototypes when decompiled. DrawModel needs externs g_modelBlurState (0x4D6C90, 0x4D6CA8 is its +0x18 byte), g_fx (0x5A9A00), and DrawModelAtLod (0x303D0, lod=EAX + 3 stack args, ret 0xC, aligned frame; not decompiled).
- New harness files: harness/vehicle/vehicle_013.memstream.cpp (CMemStream Read/Write copies), harness/vehicle/vehiclemodel.draw.cpp (globals + DrawModelAtLod/Func_17F730 stand-ins; defines g_graphicsManager, g_currentView, g_fx: if another harness file linked with the vehiclemodel driver also defines them it will duplicate).

symbols.csv rows
0x0018DE00,DrawModel,function,custom(this=ESI),medium,p179_veh,draws the model at an LOD chosen from view distance; calls 0x303D0 and CCoronaFx::Func_17F730
0x0018E0E0,UpdateRacerGaps,function,__stdcall,medium,p179_veh,per-racer gap to the others stored at +0x18A4 and rubber-band max at +0x11E8
0x0018FFB0,CCarControls::Receive,function,custom(this=EAX; ret 8),medium,p179_veh,reads one control packet from g_snapshot stream (rewrites it re-packed unless replay flag +0x84)
0x004D6C90,g_modelBlurState,data,,low,p179_veh,block passed to 0x303D0; byte at +0x18 (0x4D6CA8) is a blur flag set around the draw

Context pack notes
- The pack had no decl/name for 0x303D0 (radialblur; undecompiled) and no global names for 0x4D6C90/0x4D6CA8/0x5A9A00 (g_fx is externed in src/world/world_002.cpp, no header decl).
- 0x18FFB0's CSnapshotBuffer (+0x60 = an embedded CMemStream, +0x7C/+0x80 counters, +0x84 flag) was not in the pack's field table.
