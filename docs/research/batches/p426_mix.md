Batch p426_mix report

va | size | status | attempts | note
0x000E9C50 | 0xc8 | NONMATCHING | 5 | Func_E9C50 (src/frontend/widgets/C_vt_003AB500.cpp, free __stdcall, w on stack). Bit8-in-BL, call set-up, slot select match; game keeps row IV i and tag-index IV k (0xEC, +=2) in stack slots with w in EBP and recomputes lea [w+(k+j)*2]; ours strength-reduces the tag pointer (lea edi,[w+0x1d8]; add 2) and keeps i in EBP. tried: separate k IV, int-cast address, &array[k+j]
0x00079B20 | 0xcd | MATCH | 4 | C_vt_003AC0F8::ShowMenuOneCol(unsigned short count) (this=EDI, count on the stack). Needed a switch with `case 2: goto plain; case 3: SetText(..0x14E); break; default: plain: SetText(..0x14D)` and the SetText call inside each arm
0x0008E800 | 0xd0 | not-attempted | 0 | false start, see split corrections
0x00014090 | 0xda | NONMATCHING | 7 | CLine3D::Draw(const CColourF*) in src/app/app_002.cpp. Frame (and esp,-16 via CONV_ALIGN16_OBJ), flush path, store order agree; game has this=EDI and vertex index=EBX, ours the reverse; game stores via absolute [idx*32+0x4a4390] (no lea). tried: plain, CONV_STACK(colour), line built in forceinline helper in CText3D::Draw (moved this stack -> EBX), CONV_ALIGN16_OBJ, copy local of this

New matching rules
- A switch whose arms share a body in the game (`sub eax,2; je A; dec eax; jne A; B...; A:`): write `case 2: goto plain;` before the distinct arm and `default: plain:` after it, with the shared call inside each arm; separate identical arms get merged or reordered, grouped `case 2: default:` collapses the sub chain to cmp.
- CLine3D::Draw's `this` was re-homed to the stack by the aligned caller CText3D::Draw writing a CVec4 `line` in its own body (R11/esc43); building the line in a static __forceinline helper (DrawGlyphSegment) moved it to EBX. Not yet EDI.

Split corrections
- 0x8E800 (batch lists 0xd0 bytes) is the tail of 0x8E0C0 (0x8E0C0-0x8E8A7): `push 0xb701a7e2; push 0xa9e00000; xor eax,eax; call CSfxPlayer::Play; pop edi/esi/ebp/ebx; mov esp,ebp; pop ebp; ret` is the shared epilogue of a function that starts earlier. Not a function; no src added.

Merge items (header owners)
- include/frontend/screenmgr.h: added `void ShowMenuOneCol(unsigned short count);` to C_vt_003AC0F8 (0x79B20).
- harness/vehicle/debugdraw_standins.h: the CLine3D::Draw stand-in is now wrapped in `#ifndef HARNESS_REAL_LINE3D_DRAW`; harness/app/app_002.drv.cpp defines it before the include (real Draw compiled in app_002). Other includers (vehicle_006/007/008, track_001, assets_004/005) keep the stand-in; progress re-run on those TUs shows no change.
- src/app/app_002.cpp: CText3D::Draw (NONMATCHING already) now calls a static __forceinline DrawGlyphSegment helper (build of the line moved into it).
- Func_E9C50 is declared in include/frontend/screens_026.h (existing); driver harness/frontend/widgets/C_vt_003AB500.drv.cpp declares it locally.

Proposed symbols.csv rows
0x000E9C50,Func_E9C50,function,stdcall,medium,p426_mix,RACE RESULTS: re-lays out value text of rows whose tag word lacks 0x400 (w on stack ret 4)
0x00079B20,C_vt_003AC0F8::ShowMenuOneCol,function,thiscall-edi,high,p426_mix,one-column options menu for modes 2 and 3 (count on stack ret 4)
0x00014090,CLine3D::Draw,function,thiscall-edi,high,p426_mix,queues a debug line into g_debugVerts4A4390 (flushes when full)

Context pack gaps
- ctxpack listed 0x8E800 with 0xd0 bytes although its extent warning showed it is a false start: fine, but the batch generator should drop such entries.
- The 0xE9C50 pack lacked the class-field offsets of C_vt_003AB500 (+0x1D8 tag shorts, m_active in CFeWidget); found by grep of feheap.h.
- tryfn prints a function's diff BEFORE its status header line; easy to misread as the next function's diff.
