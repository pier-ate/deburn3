p435_mix report

va | size | status | attempts | note
0x001AD7A0 | 0x299 | NONMATCHING | 7 | EntityMgr_RenderStreamLit (stack, ret 4). Promoted from MVP draft Mvp_RenderStreamLit_1AD7A0 (draft removed; EntityMgr_Prepare MVP body now calls the real one). Everything up to the RenderWater call matches. Differs only in scheduling at the call: the game pushes the reflected list, then reloads g_streamIndex from its stack slot and computes the water list (EDI) after the fov store; ours computes the list before the push. fov needs a forceinline helper (`if (!cam) return 0; return cam->fov`) to keep the null test (inline ternary lets LTCG drop it because the camera was already dereferenced).
0x001AAF00 | 0x29B | NONMATCHING | 4 | EntityMgr_RenderRaceCars (mgr, player, view on stack, ret 0xC). Promoted from MVP draft Mvp_RenderRaceCars (draft removed; PrepareTrafficView 0x314F0 is now a real call, SphereInFrustum no longer inlined; fixed g_worldStreams index). Game frame 0x54 (list is 6 entries, not 8; camera position copied dword-wise into an aligned 16-byte slot, then movaps). Game keeps the manager's car count (+0x12B79C) in a spilled register across the CanContinue call, ours reloads it: CanContinue stand-in (clobber set of the real body unknown; real 0x167BF0 is NONMATCHING and needs this=ESI) is the likely cause. A store-free leaf stand-in moved this to EAX and shrank the frame, so the opaque-call form was kept.
0x000214B0 | 0x2AF | not-attempted | 0 | ShowDiscError (batch said 0x2d4; disassembly ends at 0x2175F, noreturn tail jmp, jump table over g_language-3, aligned frame sub 0x418). Out of tool budget.
0x0017CBB0 | 0x2B5 | not-attempted | 0 | CModelFx1 (this=EBX, player on stack, ret 4, aligned SSE frame 0x148). Out of tool budget. Existing driver note in harness/vehicle/vehicle_009.drv.cpp (stand-in for caller 0x18BF70).

Counts: matched 0 / attempted 2 / assigned 4. progress.py entitymgr: 22/32 (was 22 of 30 matching; no regression, the two new targets are NONMATCHING).

New matching rules / findings
- A harness diff printed by tools/tryfn.py for several targets lists each function's diff BEFORE its status line; the block above "0x... differs" belongs to that line.
- Inline `cam ? cam->f : 0` after a dereference of cam in the same block is folded to no null test; the game kept the test => the fov read is a separate (forceinline) helper that takes the pointer.
- RenderRaceCars: stand-ins that call g_fp() make callers reload memory-held values (the manager car count) after the call; the game's callee evidently let the count stay in a register.

Split corrections
- 0x214B0 ends at 0x2175F (0x2AF bytes), not 0x2d4 (0x21790 'dvd:' mount is separate, per subsystem_ranges.csv).

Merge items (header owners)
- include/debug/entitymgr.h: ADDED declarations only: EntityMgr_RenderRaceCars(CEntityMgr*, int, int) [__stdcall, 0x1AAF00] and EntityMgr_RenderStreamLit(CWorldStream*) [__stdcall, 0x1AD7A0].
- New harness file harness/debug/entitymgr.cars.cpp (stand-ins: CPlayerFlow::CanContinue, PrepareTrafficView real body + SphereInFrustum, CWorldStream::SampleLight, SetupModelBlur, ResetBlurDeviceState, DrawModel, qsort; globals g_currentView, g_worldStreams, g_blurSlotTable, g_playerFlows raw storage). progress.py links it automatically. harness/debug/entitymgr.drv.cpp now calls both targets and includes rw/rwcore.h.
- src/debug/entitymgr.cpp: MVP debug macros B3_MVP_DEBUG_NOCULL / B3_MVP_DEBUG_NOCHAINS were dropped from the promoted 0x1AD7A0 (debug-only); the MVP build was NOT rebuilt here (no emulator link run). The MVP callers (EntityMgr_Prepare MVP body) call the new names; check that the MVP link still resolves EntityMgr_RenderStreamLit / EntityMgr_RenderRaceCars (they are plain non-static __stdcall functions defined before the B3_ENTITYMGR_PREPARE_BODY block, outside B3_MVP).
- Note for the MVP: the game's g_worldStreams (0x7397C8) index used by SampleLight is stream+0x1C; the draft used g_entityMgr+0x12ADC8, equal address, now written as g_worldStreams[idx].

Proposed config/symbols.csv rows (0x001AAF00 already present as CB3World::RenderRaceCars)
0x001AD7A0,EntityMgr_RenderStreamLit,func,stdcall,medium,p435_mix,"culls 17 stream blocks, draws light chains, mesh groups and water between Render_Begin/End; stream on stack ret 4"
0x000214B0,ShowDiscError,func,stdcall,high,p435_mix,"noreturn disc error screen (multi-language); ends 0x2175F"

Context pack gaps
- Pack said list has 8 entries implicitly (draft); the frame (sub 0x54, list at esp+0x30) shows 6.
- Pack listed 0x314F0 as realign16 callee with stand-ins only in radialblur harness; the real body is reusable.
- For 0x1AD7A0 the pack's "g_blurSlot*" globals were really RwXb stage-state arrays (rw/rwcore.h), already defined by an existing entitymgr stand-in (my duplicate definition caused LNK2005).
