p548_aud report

va | size | status | attempts | note
0x0013B480 | 0x2735 | NONMATCHING | 7 | CEngineLayers::Clear: full faithful body (voice/sound/bank/rand reset, then once-only ValueDB registration of 65 skid-layer floats from Sound/Skids.cfg: first 27 inline, rest via RegisterFloat). Remaining diff: register homes in the inlined free-slot search (game: byte in CL/AL, entry array EDX; ours DL/EAX) and the voice zeroing (game direct [eax+0xc..]=ECX zero; ours lea edx,[eax+0x18]-style memset), plus loop-head padding (lea esp,[esp]) landing on different loops. vehicleaudio TU 15/25 (was 15/24; 0x137F50 unchanged).

New matching rules / findings
- 0x13B480 is not a "Clear": it is Skid-layer init. Reset of the layers, then if (!g_skidTuned /*0x4A1DC6*/) register 65 floats (g_slipLimitHi.. g_wheelSlipScale, g_layerPitchBase, 3 x 16 curve points of g_engineLayerCfg[k]+8) and set the flag. cfg = [0x3EC0E0] (../export/ValueDB/Sound/Skids.cfg), groups = [0x3EC0E4..0x3EC0FC] (7 pointers: Sound/Skids, Sample1, Sample1/Variant1, Sample2, ..., Sample3/Variant1), reloaded from memory for every registration.
- Inline free-slot search form differs between functions: Init 0x137F50 reloads m_entries in the search loop (helper RegisterFloatInline), Clear caches it (helper RegisterFloatInlineB in vehicleaudio.cpp: `CValueEntry *ents = r->m_entries;` before the while). Fixed the loop (lines now identical in the diff).
- memset(m_voices) + memset(m_sounds) reproduces the game's separate temp zero (ECX) before the EBX constant zero; for-loop voices make the zero ebx-hoisted (worse).

Split corrections: none.

Merge items (header owners)
- include/audio/vehicleaudiomgr.h: added `extern bool g_skidTuned;  // 0x004A1DC6` after g_surroundTuned.
- harness/audio/vehicleaudio.drv.cpp: removed the Clear stand-in (real body now in src), added definition of g_skidTuned and escape array for g_skidTuned/g_skidCfg/g_skidGroup.
- src/audio/vehicleaudio.cpp now defines g_skidCfg (0x3EC0E0) and g_skidGroup[7] (0x3EC0E4); the existing g_vehicleAudioRowMark comment (0x3EC0DC) is correct, but the pack's "g_vehicleAudioRowMark+0x4..+0x20" labels are these pointers.

Proposed config/symbols.csv rows
0x003EC0E0,g_skidCfg,data,-,medium,p548_aud,const char * ValueDB cfg path of the skid-layer tuning (Sound/Skids.cfg)
0x003EC0E4,g_skidGroup,data,-,medium,p548_aud,const char *[7] ValueDB groups of the skid tuning (Sound/Skids...Sample3/Variant1)
0x004A1DC6,g_skidTuned,data,-,medium,p548_aud,bool: skid-layer tuning registered with the ValueDB (set at end of CEngineLayers::Clear 0x13B480)

Context pack corrections
- Pack labelled 0x3EC0E0-0x3EC0FC "g_vehicleAudioRowMark+N?" and 0x4A1DC6 "g_boostVolumesRegistered+1?": they are string pointers and a separate bool.
- Pack's disassembly was truncated at 455 lines (xbedis caps at ~1365 lines per call); I re-dumped in three chunks.
- Pack's name list lacks "Sample 3 Spin Volume Output Point 0 (Y)" (0x3AD7CC).
