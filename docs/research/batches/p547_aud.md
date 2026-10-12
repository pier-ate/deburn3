p547_aud report

va | size | status | attempts | note
0x001434E0 | 0x2a14 | NONMATCHING | 5 | CAudioGame1A90::Init, complete faithful body in src/audio/audio_014.cpp; compiles; TU 28/53 (was 28/52, no regression). Diff ~3400 lines but every one is the same cause (see below).

Cause of the diff: the game keeps this in ESI and spills cfg/group/hash of each inlined registration to stack slots (EDI = registry, EBP = entry);
ours takes this on the stack (mov eax,[esp+4] at entry) and holds cfg in EBP, so every line shifts. The structure (loop, store order of the
slot/loop resets, 38 inlined registrations, 5 RegisterFloat calls, 3 curve-table calls, final -1 check) is the same as the game.
Tried: index loop, pointer-walk do-while, volatile loop counter (counter in memory like the game, this still on the stack), cfg read inside the helper
(no change). Not tried: permuter (RegisterTuningInline param shapes), giving group a global-read in the helper, escaping g_trafficGroup*.
Also not reproduced: the game hoists the &crashSmall[1..5] leas into stack slots [esp+0x38..0x48] early (they feed the 5 trailing RegisterFloat calls).

Faithfulness notes for MVP bug 10 (player-car audio): body writes the same fields/values as the disassembly: slot/loop reset, +0xC=0x2B9D6F8, +8=0xFD462907,
8 volume/pitch floats = 1.0, then ValueDB registrations. Entry types: DampTime (+0x58) and the four Horn on/off times (+0xC0..+0xCC) are VALUE_INT (type 1),
the rest VALUE_FLOAT. crashLarge = +0x90..+0xA4, crashSmall = +0x78..+0x8C (small group registered after large; only Small Min Speed is inlined, the other 5 are calls).
Pitch curve tables: g_pitchCurveSpeed = {50,2.5,-2.5,-50}, GainA = {0,0,0,0}, GainB = {0.95,1.0,1.1,1.05}; tables registered with group g_pitchCurveGroup (0x3EC28C "Sound/Doppler"),
cfg Traffic.cfg, count 4 (as in the disassembly; looks like a copy-paste quirk of the original). Values 50.0/2.5/... are written as literals (game loads 50.0 from 0x3B16B8 g_shotMaxDist; same value).

New matching rules: none confirmed. Observation: a function with 4 live callee-saved values (zero const in EBX + this + two inline temps) loses `this` to the stack
if a fifth (cfg) is kept in a register across the inlined calls; the game spilled cfg instead.

Split corrections: none.

Merge items for header owners: none (new globals are extern in src/audio/audio_014.cpp; SAudioTuningView / SAmbientLoopInit are private to the TU).
Harness: defined globals in harness/audio/audio_014.drv.cpp (g_trafficCfgPath etc.), added ValueDBMakeKey stand-in to harness/audio/audio_014.registry.cpp, added Init call to HarnessEntry in audio_014.drv.cpp.
If another harness compiles src/audio/audio_014.cpp as a callee it needs: g_trafficCfgPath, g_trafficGroup, g_trafficGroupLarge, g_trafficGroupSmall, g_pitchCurveGroup, g_trafficInit290, ValueDBMakeKey.

Proposed config/symbols.csv rows:
0x003EC274,g_trafficCfgPath,data,char*,likely,p547_aud,"../export/ValueDB/Sound/Traffic.cfg" ValueDB cfg path of CAudioGame1A90::Init
0x003EC278,g_trafficGroup,data,char*,likely,p547_aud,"Sound/Traffic"
0x003EC27C,g_trafficGroupLarge,data,char*,likely,p547_aud,"Sound/CrashingTraffic/Skids/Large"
0x003EC280,g_trafficGroupSmall,data,char*,likely,p547_aud,"Sound/CrashingTraffic/Skids/Small"
0x003EC28C,g_pitchCurveGroup,data,char*,likely,p547_aud,"Sound/Doppler" group used for the pitch curve tables
0x003EC290,g_trafficInit290,data,int,likely,p547_aud,-1 until CAudioGame1A90::Init sets 0
(0x003EC284 "..Boost.cfg" and 0x003EC288 "Sound/Boost" belong to the boost registration in vehicleaudio.cpp, not used here.)

Pack gaps: tools/xbedis.py stops after ~1300 instructions regardless of count (needed 4 chunked calls); ctxpack's "3347 more" gives no hint. tryfn prints a
function's diff BEFORE its "differs" header line (the diff for 0x1434E0 sits above the line for it; I first read the next function's diff). The pack named no
global for 0x3EC274..0x3EC290 (all "g_menuBankPath+N?"), and Ghidra's decomp mislabels the Large/Small crash variable pointers.
