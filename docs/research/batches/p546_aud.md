Batch p546_aud: CVehicleAudioSet::Init 0x137F50 (src/audio/vehicleaudio.cpp)

va | size | status | attempts | note
0x00137F50 | 0x3311 | NONMATCHING | 8 | full faithful body; 7 diff lines of 4200 left (see below). progress.py vehicleaudio: 15/24, unchanged (no regression).

Structure of the function (so the next person need not re-derive it)
- Two reset loops (2 player CVehicleAudio, 5 AI CVehicleAudioAI: ResetState + zero m_decel/m_idle fields + index at +0xC0, kind=1 for players, and a lazy "if (g_mark == -1) g_mark = 0" on 0x3EC07C / 0x3EC068).
- One 10-iteration loop filling the default curves of m_curves[0..1] (min speed 0, max speed 100, vol 0..1, pitch 0.5..1).
- 6 misc ValueDB registrations (Sound/Misc.cfg), then g_vehicleSoundCfgVolume *= 0.88 (.data float 0x3EC0C8) after the master gain is loaded, then 2 more.
- 120 surface-curve registrations (Sound/Surface.cfg): 2 curves x 10 surfaces x 6 params (lo/hi speed, vol, pitch). The surface order is 0,1,2,3,4,7,5,6,8,9 and the group string of surface s is g_soundSurfaceGroup[{0,1,9,2,3,4,5,6,7,8}[s]] (table at 0x3EC098, 10 pointers, address order None/Tarmac/Offline Tarmac/Gravel/Pavement/Snow/Offline Gravel/Metal/Wood/Concrete).
- The first 39 registrations (6 misc + curve-0 surfaces 0,1,2,3,4 and the first 3 params of surface 7) are CValueRegistry::RegisterFloat INLINED by the game's inliner budget, the rest are out-of-line calls to 0x1AEE20 (min=max=0, count=0, flags=0). Written as a static __forceinline RegisterFloatInline() (copy of Register+RegisterFloat with the open-coded FindFreeSlot while-loop) for the first 39 and g_valueDB->m_registry.RegisterFloat() for the rest; macros REG_C0/REG_C1 keep it readable.
- Ends with the 21 non-zero m_row[] byte stores and a third lazy mark (0x3EC0DC).

Remaining diffs (NONMATCHING, 7 lines)
- AI loop: game stores bank/idleVoices[0]/[1] zeros first, then the index at [ebp-0x98], then inc; ours stores the index first (writing the index store first in source made the IV base wrong: 0x69C vs 0x6A8).
- g_valueDB load (mov ebp,[0x4A1E94]) is scheduled after the `mulss xmm0,[g_vehicleSoundCfgVolume]` of the master-gain scale in the game, before it here.

New matching rules
- A function's lazy marks (`if (g == -1) g = 0`, .data ints the XBE only writes here) must NOT be in the driver's harness_escape array: escaped, the cmp stays after the stores; unescaped, the game's hoisted `cmp` before the store run matches (0x137F50: 47 -> 7 diff lines with the player loop's IV base).
- A loop with several constant-offset stores into a nested member (m_player[i].m_decel.m_bank/m_sound/m_voice) strength-reduces to a different IV base than the game's unless the stores go through a `CEngineDecel *d = &p->m_decel;` local (IV base +0x160 as in the game; direct `p->m_decel.x` gave +0x150).
- Inlined RegisterFloat: write the entry stores as type then var (`e->type = VALUE_FLOAT; e->var = var;`) and the free-slot search as the plain `while (entries[i].type != FREE) { if (++i >= cap) i = 0; }`; the do-while form changed the reload of m_entries.
- MSVC 7.1's preprocessor substitutes macro parameter names inside pp-numbers: a macro parameter named `f` broke `0.0f` ("bad suffix on number"). Use longer parameter names.
- tools/tryfn.py and harness.py print each function's diff body BEFORE its header line (the lines above "0x... : differs" belong to that function); --only does not filter.

Split corrections: none.

Merge items
- None for shared headers (no include/ changes). New .data globals are defined in src/audio/vehicleaudio.cpp (addresses in comments); the harness driver harness/audio/vehicleaudio.drv.cpp only escapes them. The old trap alias note in src/audio/audio_014.cpp:1585 (CVehicleAudioSet::Init was a trap in the MVP link) can now be dropped: Init is defined in src (not yet checked in an MVP link; the C_vt_003AD188 TU keeps its own stand-in).

Proposed config/symbols.csv rows
0x003EC068,g_vehicleAudioAIMark,data,,medium,p546_aud,int -1 lazily set to 0 by CVehicleAudioSet::Init (AI voices)
0x003EC07C,g_vehicleAudioPlayerMark,data,,medium,p546_aud,int -1 lazily set to 0 by CVehicleAudioSet::Init (player voices)
0x003EC08C,g_soundMiscCfg,data,,medium,p546_aud,const char * ../export/ValueDB/Sound/Misc.cfg
0x003EC090,g_soundMiscGroup,data,,medium,p546_aud,const char * Sound/Misc/Vehicle Volume Tailoff
0x003EC094,g_soundSurfaceCfg,data,,medium,p546_aud,const char * ../export/ValueDB/Sound/Surface.cfg
0x003EC098,g_soundSurfaceGroup,data,,medium,p546_aud,const char *[10] ValueDB groups of the surface rows (None/Tarmac/Offline Tarmac/Gravel/Pavement/Snow/Offline Gravel/Metal/Wood/Concrete)
0x003EC0C8,g_vehicleSoundMasterScale,data,,medium,p546_aud,float 0.88 applied to the master gain after its ValueDB load
0x003EC0DC,g_vehicleAudioRowMark,data,,medium,p546_aud,int -1 lazily set to 0 by CVehicleAudioSet::Init (surface rows)
0x00137F50,CVehicleAudioSet::Init,func,,medium,p546_aud,registers 39 inlined + 81 out-of-line vehicle sound tunings; NONMATCHING 7 lines

Context pack gaps
- The pack's "Callees" lists only the first 17 MakeKey sites; the second half of the function (72 out-of-line 0x1AEE20 calls, name/group/cfg/var per call) had to be parsed from the disassembly. xbedis.py caps at about 1300 lines per call, so a 13 KB function needs three or four calls.
- Globals 0x3EC08C..0x3EC0BC were listed with no type: they are const char * (group/cfg strings), and 0x3EC098 starts a 10-entry table.
