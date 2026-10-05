p176_audio report
va | size | status | attempts | note
0x0014FC80 | 0x1d2 | NONMATCHING (kept under #if 0, marker renamed DISABLED-FUNCTION) | 8 | body written (copy of 0x14ECB0 shape, offsets 0x610.., id 0x5950A10FD86F3640, 120/40 range). Game stores x87 pitch to a slot before the out-of-line ctor and reloads params.m_sound after Jitter; ours forwards it in EDI, which pushes pos from EBX to the stack. Shared if/else tail (priority + Play once) fixed.
0x0014FE60 | 0x1d2 | NONMATCHING (same, #if 0) | shared | offsets 0x628.., flag 0x8C4=7, id 0x5950A10FD8964640
0x00151990 | 0x1d4 | NONMATCHING (compiled, in the build) | 8 | everything matches except the g_audio3EC408 load/push interleaved between the velocity stores in the game

Why #if 0 for the first two: defining them for real makes LTCG choose pos=stack / this=ECX for them (their body differs), which regresses the matching caller 0x14FC30 (it matches only against the stand-ins in harness/audio/audio_015.callees.cpp, which I kept). The disabled bodies are in src/audio/audio_015.cpp just before 0x151990. progress audio_015: 10/24 before and after (no regression). Enable them once the body gives pos=EBX (then delete the two stand-ins).

New rules
- Reading pos through `const CVec3f *pp = &racer->m_pos` (instead of racer->m_pos.x) moves the strength-reduced racer pointer from racer+0x44 to racer+0x48 (0x151990: matches the game). Try on 0x151B70 / 0x151D30 (same NONMATCHING cause).
- A harness scan treats `// FUNCTION:` markers inside #if 0 as targets: rename the marker for disabled bodies.
- HARNESS-LINK /d2:-inlT50 or lower out-of-lines the CSoundParams ctor for a natural `CSoundParams params;` local, but regresses 0x14CDF0 (and 0x14FC30); /d2: cannot be overridden by HARNESS_LINKFLAGS when the driver already has one (LNK1239).

Split corrections: none.
Merge items: new driver globals harness/audio/audio_015.drv.cpp g_audio3EC404 (=12), g_audio3EC408 (src declares them extern: `unsigned g_audio3EC404; float g_audio3EC408;` need definitions in the final link, 0x3EC404 dword 12, 0x3EC408 float 0.96 = 0x3ef5c28f). No header changes.

symbols.csv rows
0x003EC404,g_audio3EC404,data,,low,p176_audio,unsigned 12: modulus of the alarm picker in 0x151990
0x003EC408,g_audio3EC408,data,,low,p176_audio,float 0.96 volume of the car-alarm loop in 0x151990
0x00151990,CTrackAudio::Func_151990,function,thiscall,medium,p176_audio,this=ESI aligned frame; car alarm loop update
0x0014FC80,CTrackAudio::Func_14FC80,function,custom,medium,p176_audio,this=EAX pos=EBX t=XMM0 cue fade one-shot (flag 0x8C3)
0x0014FE60,CTrackAudio::Func_14FE60,function,custom,medium,p176_audio,this=EAX pos=EBX t=XMM0 cue fade one-shot (flag 0x8C4)

Pack gaps: none significant (the pack did not say the 0x14FC30 caller regresses if the callee stand-ins go away).
