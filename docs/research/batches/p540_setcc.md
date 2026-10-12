p540_setcc report

va | TU | result | notes
0x152ED0 | audio_020 | MATCH (1 of 4 runs used: 4) | tail: keep a CMusicStream *stream = &m_stream pointer across Stop(), `if (stream->m_state != 6) stream->Stop(); bool stopped = stream->m_state == 6; return stopped;` -> game's shared `cmp [esi+0xc0],6; sete al` (no xor, no reload). Plain `return stream->m_state == 6` gave `mov ecx,[..]; xor eax,eax; cmp; sete`; the bool local fixes that. NONMATCHING note dropped.
0x1A4150 | trafficmodels | still differs (closer) | `if (bits & mask) return true; return false;` with `unsigned char bit/mask` gives test+setne and byte-wide `shl cl,1; add cl,dl` like the game; left: game loads the table byte into AL before the side test (ours folds it into `test [mem],dl`). Kept this form; note updated below. (3 runs)
0xA01F0 | C_vt_003ABF34 | still differs, restored | sete-after-test of the entry flag: tried OnlineIsZero(link) inline helper, `link > 0`; both unchanged. 2 runs, reverted.
0x2AF10 | gamemodes_013 | skipped | diff is regalloc/loop strength reduction (neg/sbb state is a minor part; earlier attempts cover it)
0x53A10 | hud_009 | skipped | diff is float store scheduling / flag-via-neg/sbb across a whole function, not a lone setcc/branch shape (not tried)
0x84CF0 | C_vt_003ABED4 | skipped | only EAX/ECX role swap around `xor; setne; inc`, regalloc
0x732E0 | C_vt_003AC0A4 | skipped | AL/CL role swap on the first dozen instructions (regalloc), notes already list tries
0x1CD800 | audioengine | still differs, restored | busy bool + single `if (busy) continue` after the switch: worse (and 1 and test form). 1 run, reverted
0x1CD620 | audioengine | skipped | channel-pointer anchoring (+0x2324) and `ja` forms, not setcc
0x1A5680 | trafficmodels | still differs, restored | game builds m_scripted via a 0/1 register diamond (`xor eax,eax / mov eax,1`, then `mov [edi+0x114],al`); per-arm stores of m_scripted + the zero pair gave constant stores in the arms (worse). 1 run, reverted
0x157B40 | assets_010 | still differs, restored | game's inlined IsInRegion threads each case straight into the branch (`cmp [..],0x41; je`), ours keeps one sete/test; `if (c) return true; break;` per case threads differently and breaks the standalone IsInRegion (0x157940 stopped matching), reverted. 1 run
0xC7C20 | C_vt_003AB530 | skipped | game keeps `target` in ESI (extra copy) in the first arm, register pressure; not setcc
0x17DB20 | C_vt_003B122C | still differs, restored | (slot==0): game `xor ecx,ecx; cmp [esp+0x10],ecx; sete cl`; non-volatile slot made it worse, reverted to volatile. 1 run
0x125100 | C_vt_003B1188 | skipped | scheduling of `cmp byte [esi+0x215],1; sete cl` after the world-time store; previous notes already tried inline/ternary/char/permuter

TU counts (tryfn matched/total, before -> after)
C_vt_003ABF34 24/47 -> 24/47
audioengine 56/80 -> 56/80
trafficmodels 31/66 (no matching function touched) -> 31/66
audio_020 35/45 -> 36/45
assets_010 3/4 -> 3/4
C_vt_003B122C 13/21 -> 13/21

Files changed: src/audio/audio_020.cpp (0x152ED0 matched), src/world/trafficmodels.cpp (TestEdgeBit 0x1A4150 body; still NONMATCHING; FUNCTION comment's note not updated, now: only the table byte is folded into `test [mem],dl` instead of loaded into AL first). All other edits reverted.

New matching rule: an `x == C` / `x != C` return over an object that a call may modify: keep a pointer local to the member object and test through it on both sides of the call, then return through a bool local (not directly `return p->s == 6`, which adds `mov ecx,[..]; xor eax,eax`).
Another: `if (bits & mask) return true; return false;` with unsigned char bit/mask yields test+setne and byte-wide index arithmetic, where `return (bits & mask) != 0` yields and/neg/sbb/neg.

Split corrections: none. Merge items: none. symbols.csv rows: none.

Context pack / tool notes: tools/tryfn.py prints the whole TU's diffs with each function's block BEFORE its header line, and the first block shown is the previous function; a helper (build/agent_p540/blk.py) that prints only the requested function's block with its diff count would save many calls.
