Batch p398_audi (src/audio/vehicleaudio.cpp)

va        | size  | status       | attempts | note
0x136610  | 0x61c | NONMATCHING  | 4 | CVehicleAudio::UpdateEngine. Frame (sub esp,0xc4), prologue, call sequence, jump table, curve maths match. Remaining diffs: kind in ESI / name pointer in memory (ours swapped), step globals XMM5/XMM4 vs ours XMM4/XMM5 (R8c tie), -0.15 as memory operand vs hoisted XMM4. Annotated; permuter candidate.
0x13de10  | 0x6c0 | NONMATCHING  | 2 | UpdateLayerGroup. Control flow, calls (IsPlaying, StartVoice, SetParams, RwSoundStop, _ftol2) match; GPR/XMM homes differ (game: layers=EBX, cfg=EBP, zero in XMM4; ours layers in memory, cfg=EBX, zero in XMM2). Annotated; permuter candidate.
(batch listed sizes 0x635 / 0x6e0; real extents 0x61c / 0x6c0)

TU progress.py vehicleaudio: 14/23 (vehicleaudioai 6/9, vehicleaudiomgr 2/3 unchanged-compiling). Matched 0 of 2 assigned.

New matching rules / findings
- 0x136610: the game's loop is pointer-based and compares the name-buffer pointer with literal addresses using SIGNED jumps (jg/jl): write (int)name compares. The two curve sets are separate code copies (if name <= name[1]), not an indexed table pointer; the +0.24 test is `name == name[0] || name == name[2]`; sound id is &ids[1] or &ids[kind] per arm.
- 0x13de10: `level` is overwritten with its absolute value inside the negative-level branch and keeps it for later layers (asm reloads [esp+0x10] after the branch). Layer index `u = (side + i) ? 0 : 3`. Curve lookups are one-segment piecewise-linear (loop j<1).
- 0x13de10: noKind is reloaded per iteration in the game: `volatile bool noKind` reproduces that (priority = (noKind==0)*2+5 computed in the loop).
- 0x13de10: (f5c*0.159) * (f50*6.28) must be two separate statements (kept reassociation otherwise).

Split corrections: none.

Header edits (all additions / padding replaced by fields, sizes asserted unchanged)
- include/audio/vehicleaudiomgr.h:
  * CEngineLayers: m_state[10] now inside an anonymous union with {float m_slip[4]; int m_row[6];}; m_pad4C[0x58-0x4C] -> m_pad4C[4], int m_randA (+0x50), int m_randB (+0x54).
  * CVehicleAudio: pad184[8] -> float m_smooth[2].
  * CVehicleAudioSet: m_pad0[0x210] -> CEngineSurfaceCurves m_curves[2] (0x40E130, 0x40E220), m_pad1E0[8], signed char m_row[0x28] (0x40E318). Total still 0x210.
  * New: CEngineSurfaceCurves, CEngineSoundDebug (0x479DA0), externs g_engineSoundDebug, g_engineStepForward/Right (0x3EC074/078), g_engineSoundIds[] (0x39BBF8), g_slipRateLo/Hi, g_humanLayerScale, g_wheelSlipScale[7], g_layerPitchBase[2], g_slipPositiveScale, g_slipLimitHi/Lo.
  * CHANGED SIGNATURE: UpdateLayerGroup(..., float carField (was int), ..., unsigned char side (was int), float *state (was int*), bool human (was int), volatile bool noKind). Only caller: CEngineLayers::Update in vehicleaudio.cpp (updated); driver stand-in removed.
- include/audio/soundmgr.h: CSoundMgr::m_pad63A8 split to add void *m_engineBank at +0x6B38 (0x411E48).
Merge items: the two above edits in shared headers (vehicleaudiomgr.h, soundmgr.h) need review by header owners. Data at 0x40E130-0x40E340 and 0x3EC1EC (g_wheelSlipScale) overlap objects defined elsewhere (g_vehicleAudioMgr members; 0x3EC208 is g_layerScaleA = index 7 of the table, so the array was declared with 7 entries): do not define them as separate globals in the final link; define g_engineStepForward/Right, g_slip*, g_humanLayerScale, g_layerPitchBase, g_engineSoundIds and g_engineSoundDebug in whichever TU owns the address (currently only the harness driver defines them).

Harness changes: harness/audio/vehicleaudio.drv.cpp (removed stand-ins for UpdateEngine and UpdateLayerGroup; added globals + escape arrays), new harness/audio/vehicleaudio.callees.cpp (g_trackAudio, CTrackAudio::Func_1512C0 stand-in, StartVoice stand-in), new harness/audio/vehicleaudio.ftol2.nogl.cpp (copy of the audioengine one). sprintf already comes from vehicleaudio.valuedb.cpp.

Proposed symbols.csv rows (addresses not checked against the file beyond the six greps that returned nothing)
0x00479DA0,g_engineSoundDebug,data,,medium,p398_audi,0x120 bytes: freq[4] name[4][0x40] volume[4] written by UpdateEngine 0x136610
0x003EC074,g_engineStepForward,data,,medium,p398_audi,5.5f multiplier of the racer forward vector (0x136610)
0x003EC078,g_engineStepRight,data,,medium,p398_audi,5.5f multiplier of the racer right vector (0x136610)
0x0039BBF8,g_engineSoundIds,data,,medium,p398_audi,CgsID per wheel kind (8 bytes each) looked up in the bank at g_soundMgr+0x6B38
0x003EC1E0,g_slipRateLo,data,,medium,p398_audi,-0.4 UpdateLayerGroup slip rate clamp
0x003EC1E4,g_slipRateHi,data,,medium,p398_audi,1.0
0x003EC1E8,g_humanLayerScale,data,,medium,p398_audi,0.5 volume scale for human cars
0x003EC1EC,g_wheelSlipScale,data,,medium,p398_audi,1.0 x7 indexed by wheel +0x78
0x003EC210,g_layerPitchBase,data,,medium,p398_audi,1000.0 / -1000.0 by side
0x003EC218,g_slipPositiveScale,data,,medium,p398_audi,0.025
0x003EC21C,g_slipLimitHi,data,,medium,p398_audi,20.0
0x003EC220,g_slipLimitLo,data,,medium,p398_audi,20.0
0x00411E48,g_soundMgr_engineBank,data,,low,p398_audi,CSoundMgr::m_engineBank (g_soundMgr+0x6B38)

ctxpack gaps (one line each)
- Pack said 0x136610 size 0x635 / 0x13de10 0x6e0 but listed 0x61c / 0x6c0 extents (the latter are right).
- Ghidra pseudo-C offsets for the wheel pointers in 0x136610 were +0x2c where the asm uses +0xb0/+0xb3 (decompiler misread a stack-relative pointer); asm had to be used.
- Pack did not say that the Update (0x13DCA0) stand-in for UpdateLayerGroup and the UpdateEngine stand-in lived in the driver and had to be removed.
- soundmgr.h and vehicleaudiomgr.h field names for +0x6B38, +0x50/54 and the float view of m_state were absent.
- tools/tryfn.py prints the diffs of every function of the TU, not only the requested targets (output ~1400 lines).
