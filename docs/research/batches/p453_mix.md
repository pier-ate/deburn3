p453_mix report

va | size | status | attempts | note
0x000B2860 | 0x32e | NONMATCHING | 5 | COnlineScreen3ABE84::Func_B2860, real body in src/frontend/online/C_vt_003ABE84.cpp (driver stand-in removed). Logic/block order agree. Game keeps a 4-byte stack local (push ecx), no EBP, stores [edi+0x10] before the GetEventTrack call and sinks the g_fe_557A6C store below the phase store in case 2; ours uses EBP/ESI for the track id. Slot0 0xB2820 and Func_B2B90 0xB2B90 still MATCH (TU 2/5).
0x00146530 | 0x531 | NONMATCHING | 3 | AmbientSlotUpdate, real body in src/audio/audio_014.cpp (harness stand-in removed). Calls, ret 0x1C convention, flow and float formulas follow the disassembly. Differs in register homes (game v=ESI, vel=EBX, matCol30=EDI, 0x3C in BL, pos reloaded per use), frame 0xB4 vs 0xA4, x87 tail order. Caller 0x147DF0 UpdateVoice still MATCH; audio_014 stays 28/52.

Files changed
- src/frontend/online/C_vt_003ABE84.cpp (added Func_B2860, includes frontend/fescreen.h and frontend/felist.h)
- harness/frontend/online/C_vt_003ABE84.drv.cpp (removed the Func_B2860 stand-in)
- harness/frontend/online/C_vt_003ABE84.b2860.cpp (new: stand-ins CFeListPos::Next 0xCBDC0, CSfxPlayer::Func_141400, C_vt_003AB5D0::Func_D5DA0, GetEventTrack)
- src/audio/audio_014.cpp (added AmbientSlotUpdate under #pragma inline_depth(0); the "// HAND-ASM" fabs and ClampF are spelled out)
- harness/audio/audio_014.standins.cpp (removed the AmbientSlotUpdate stand-in)
No include/ changes; AmbientSlotUpdate keeps its declared signature (arg is declared int but is a float distance; read via *(float*)&arg).

Behaviour notes (for the MVP glitchy-audio backlog 13)
- 0x146530 layout of the voice (slot+0x10): +0 CVoice*, +4 state (0 idle, 1 "cardry1" voice playing), +5 count, +6 timer (max 0x3C), +8 volume, +0x10 CVec4 pos, +0x20 kind (7 = unused), +0x24 closing, +0x28 prevClosing, +0x2C pitch, +0x30 pitchRate, +0x34 voiceId, +0x38 carSlot.
- Tuning floats are g_soundMgr.m_pad47A0 + 0x140..0x174 (0x40FBF0..0x40FC24).
- Fires the "bstpsl0N"/"bstpss0N" one-shot (priority 10, not looped, frequency = bstpss01 sample rate * pitch) when prevClosing >= 0 and closing < 0.

New matching rules
- (none confirmed.) A `void *volatile pos` parameter on a /GL stack-arg function makes the compiler reload it at every use (3 loads) instead of the game's one load + offsets: not the game's shape.

Split corrections: none.
Merge items: none (no shared header changed).

Proposed symbols.csv rows
0x000B2860,COnlineScreen3ABE84::Func_B2860,function,thiscall,medium,p453_mix,this=EDI; options screen Slot0 case 0 input handling (accept/back/up/down/left/right)

Context pack gaps
- Pack declares the 7th arg of 0x146530 as int; it is a float (movss [ebp+0x20]).
- Pack lists Dot as this=ECX/o=EAX but the 0x146530 call sites are d.Dot(*mat)/a.Dot(b) with this in ECX (first-listed lea ecx) - consistent; no gap.
