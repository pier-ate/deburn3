p338_audi report

va         | size  | status         | attempts | note
0x00146FA0 | 0x757 | NONMATCHING    | 6        | CAmbientSlot::UpdateSlot in src/audio/audio_014.cpp. Whole control flow, callees, field map and conventions decoded; structure matches (Dot inlined, Length/IsNearZero/NormaliseFast out of line, vector slots 0x30..0x70). Remaining: ClampF temporaries order (game stores hi, lo, x to slots; ours keeps x in XMM1), car-velocity copy hoisted by ours, dead bool byte at [esp+0x17].
0x0014A710 | 0xcb3 | NONMATCHING    | 2        | CAudioGame1150::Func_14A710 in src/audio/audio_015.cpp, generated from the disassembly (188 stores/RegisterFloat calls, order faithful). Differs: the game hoists eight pooled constants (0.4 0.6 0.8 100 0.015 1.3 0.02 0.5) into XMM4/5/1/7/0/6/2/3 and reuses registers; ours reloads XMM0 per store. Named const locals gave identical output.
0x0014B600 | 0xed8 | not-attempted  | 0        | batch tool budget used by the first two (pack says real extent 0xeae, ends 0x14c4ae). Needs: jump table at 0x14c4b0 (byte index table 0x14c4c0, 24 cases), CSoundBankList::Load/FindSound, MakeSoundPath, strings.

Progress check: audio_014 24/48 and audio_015 14/44, same matched counts as the pack (no regression).

New matching rules
- Under #pragma inline_depth(0) (needed to force Length/IsNearZero out of line) a header Dot is NOT inlined even through a static __forceinline wrapper that calls CVec4::Dot; write the intrinsics in a macro in the body (DOT4 in audio_014.cpp) to get the inlined mulps/shufps form. ClampF stays out of line too (a __forceinline wrapper does not help): only spelled-out HAND-ASM inside the body inlines.
- Two vector temporaries in a branch (`p.v = car->velocity.v` in the else arm) are hoisted by the compiler into the dominator if the same value is already loaded; reusing an existing local (p) at least reproduces the game's slot layout (0x30 vel, 0x40 ownerDir, 0x50 rel, 0x60 c30, 0x70 p/diff) when declared in that order.
- A scalar reused as two different values in the game (dot product `along` then `gain`) shares one stack slot: use one variable.
- `if (kind==5||kind==2||kind==3||kind==4||kind==1)` as an if-chain, not a switch (a switch gives test/jle/cmp 5/jg range check).
- Game's `% range` on Next() results is unsigned (div); cast both operands to unsigned or ours emits cdq/idiv.
- Function whose "tail" UpdateVoice appears in three places is one call after an if/else ladder in source.

Split corrections: none.

Merge items (headers, additions only)
- include/audio/audio014.h: added `void CAmbientSlot::Func_1486D0(CSound *sound, float volume, float rate, CVoice *voice);` // 0x001486D0 this=ECX, sound=ESI, 3 stack args, ret 0xC (not decompiled; stand-in in harness/audio/audio_014.p338.cpp).
- harness: removed the old CAmbientSlot::UpdateSlot stand-in from harness/audio/audio_014.p290.cpp (now defined in src); removed CAudioGame1150::Func_14A710 stand-in from harness/audio/audio_015.callees.cpp (now defined in src). Any other harness that links src/audio/audio_014.cpp or audio_015.cpp and defines them would now duplicate (grep found none besides these).
- New harness files: harness/audio/audio_014.p338.cpp (g_ambHornTable, Func_1486D0, CRandomGen::Next, CRandom::Float stand-ins), harness/audio/audio_015.valuedb.cpp (RegisterFloat stand-in). harness/audio/audio_015.drv.cpp got definitions for g_valueDB, g_cfg3EC32C, eight g_trkGroup3EC3xx pointers, g_audio3EC418/41C.
- src/audio/audio_015.cpp: new externs g_trkGroup3EC3A4..3EC3C0 (const char *), g_cfg3EC32C, g_audio3EC418/41C. src/audio/audio_014.cpp: new extern g_ambHornTable (0x39C780).
- Possible duplicate: ltcgfull needs definitions of g_trkGroup3EC3xx, g_cfg3EC32C, g_audio3EC418/41C, g_ambHornTable (rdata table at 0x39C780, 16 bytes per type) and g_ambMin/MaxDistance (already defined in audio_014 drv).

Proposed symbols.csv rows
0x0014A710,CAudioGame1150::Func_14A710,function,thiscall(eax),medium,p338_audi,track audio tuning defaults + 8 RegisterFloat Max/Min Impulse/Volume values
0x00146FA0,CAmbientSlot::UpdateSlot,function,thiscall(edi)+stack4 ret 4,medium,p338_audi,per-frame ambient traffic slot update (horn, squeak, rails)
0x001486D0,CAmbientSlot::Func_1486D0,function,this=ecx sound=esi stack3 ret 0xC,low,p338_audi,re-applies volume/rate to squeak/rails voice
0x003EC32C,g_cfg3EC32C,data,ptr,medium,p338_audi,"cfg path for the track audio value group (0x3AF158 string)"
0x003EC418,g_audio3EC418,data,float,low,p338_audi,copy of 0x3EC41C stored in Func_14A710
0x0039C780,g_ambHornTable,data,u8[16*n],medium,p338_audi,per-type horn/squeak pattern table
0x003EC3A4,g_trkGroup3EC3A4,data,ptr,low,p338_audi,value group name pointers 0x3EC3A4..0x3EC3C0 step 4 (and 0x3EC3C8 in 0x14B600)

Context pack issues
- Func_14B600 extent: pack header says 0xed8 but notes the disassembly ends 0x14c4ae (0xeae); jump table at 0x14c4b0 + index bytes 0x14c4c0 follow.
- Pack did not list 0x3EC418/0x3EC41C usage in Func_14A710 (a global float copy mid-sequence) or that the tail callee 0x1486D0 needs ESI=sound (field m_d0/m_cc).
- Callee list of UpdateSlot lacked CRandom::Float stand-in (none exists for audio_014) and CRandomGen::Next stand-in; both had to be added.
- Existing stand-ins for the targets themselves (UpdateSlot in audio_014.p290.cpp, Func_14A710 in audio_015.callees.cpp) are not flagged by the pack; they must be removed when the target is defined in src.
