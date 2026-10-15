esc91_close report (in progress)

va | size | status | score before -> after | attempts | cause / note
0x170B0 | 228 | MATCH | 39 -> 0 | 5 | FrameService: frameSteps/frameDt real members (the RaceField float store aliased feLocalPlayer and kept its cmp below the mulss); each flow addressed from this (lea esi,[edi+0x295d0], not flows+1 = add esi,0xc50); harness stand-ins: Func_13EF40 uses this only before its call (this=EAX), CPlayerFlow::Tick has the real early-out on +0xC44 (else LTCG pushed this as well).
0x16EF0 | 367 | NONMATCHING | 41 -> ~10 rows | 6 | UpdateFrameFlags: saver/request members; render-state call as if/else of two calls (game hoists mov eax,0x7f above the edx pair). Left: -1 in EBX (game pops EBX after app's last test, -1 in EBP).
0x15A60 | 1187 | NONMATCHING | 66 -> 21 | 9 | Init: see rule below (push placement follows char*-aliased stores).
