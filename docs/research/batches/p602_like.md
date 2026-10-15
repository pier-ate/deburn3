p602_like report (19 assigned; 1 matched; ~12 attempted/looked at)

va | size | status | attempts | note
0x11030 | 0x49 | NONMATCHING | 0 edits | pure regalloc (14 rows): game has this=EDX, zero=ECX; ours this=EAX, zero=EDX. Look-alike 0x1B6DB0 gave nothing (different convention). A free function with a pointer param gets EDX (0x1649E0 FlowResetWeights matches that way), but a ctor can't be one without editing src/game/gameobj.cpp's placement-new call site; not tried.
0x43020 | 0x25b | NONMATCHING | 0 | already heavily tried (p54): rep movsd/identity scheduling + inlined SetVertexShader flag load; no new idea from 0x3B6B0.
0x1C5230 | 0xf9 | NONMATCHING | 2 | tried ctx->font->texture hoisted into a CTexture* local (worse: texture spilled), named temp `off` then copy into origin (worse). Temp-slot swap ([esp+0x10]/[0x18]) unchanged; reverted both.
0x1C2110 | 0xfa | NONMATCHING | 0 | same slot swap as 0x1C5230.
0x142990 | 0x170 | NONMATCHING | 0 | frame/entry differs (game has push ebp/and esp,-8 frame); not retried.
0x29DF0 | | NONMATCHING | 0 | register-choice only (per earlier note); not retried.
0x108240 | | NONMATCHING | 0 | not retried (prior list long).
0x151B70 | | NONMATCHING | 0 | racer pointer strength-reduced to +0x48 in game vs +0x44 ours; same as 0x151D30; not retried.
0x135DC0 | 0xBF? | NONMATCHING (improved) | 3 | 9 rows -> 3 rows (2 regalloc, 1 operand). Fix: params.m_volume = m_idleFrames*(1/30); params.m_volume = ClampF(params.m_volume,0,1) (the game stores the unclamped volume into params first). Left: g_playerSlots[slot] index in EAX where game uses EDX (lea edx,[eax+eax*2]; shl edx,4). Tried: arm order swapped (layout worse), int slot local (same).
0x148C10 | | NONMATCHING | 0 | only `mov ecx,[g_esmId1]` hoist above push ebx + `or eax,-1` const reg; not retried (prior list covers local-id forms).
0x56570 | | NONMATCHING | 0 | 22 stack-slot rows; not retried.
0x54CB0 | | not-attempted | 0 |
0x219C0 | 0x?? | NONMATCHING | 0 | convention: game takes player in BL (not stack, ret 4); ours stack/ret 4 and duplicated tail. Needs a convention pin, not a body edit.
0x1419F0 | 0xe? | MATCH | 1 | PlayMenuLoop: declare `CgsID id` BEFORE `CSoundParams params` so the id stores precede the parameter-block default stores. Was 4 moved + 1 stack-slot.
0x1C58A0 | | NONMATCHING | 0 | divss w/w operand order (dest=orig xmm0, divisor=copy) same cause as Setup 0x1C57C0; not retried.
0x1C9DE0 | 0x6c | NONMATCHING | 1 | 4 regalloc (ECX reuse for [this+0x30]->[+0x10] chain); tried node->next=list->free->head; if(node->next) node->next->prev=node form: identical output; reverted to the old form.
0x12E3A0 | 0xa8 | NONMATCHING | 0 | game convention this=EBX, part=ESI, caller-pop (convprobe); ours takes the part on the stack (ret 4) + extra ebx push/xor ecx: convention/stand-in problem (Func_1293D0 __fastcall dummy ECX), not the body.
0x136160 | | NONMATCHING | 0 | 4 operand rows: vtable load for Release() hoisted above the two m_decel stores in ours; previous list already long.
0x5E6C0 | | NONMATCHING | 0 | 69 regalloc rows; not retried.

TU counts (progress.py --force, before -> after)
audio_005: 0/1 -> 1/1
vehicleaudioai: 6/9 -> 6/9
render2d_005: 22/51 -> 22/51
audioengine: 56/80 -> 56/80
Whole tree after: 2625 matched / 4247 attempted. Other TUs untouched.

New matching rules
- A local whose constructor stores defaults (CSoundParams) is scheduled after an earlier-declared local's initialiser (CgsID id 64-bit store): declaration order decides which stores come first (0x1419F0).
- Storing the unclamped value into the destination field and then `field = ClampF(field, lo, hi)` makes the compiler spill the operands in the game's order (0x135DC0), vs ClampF(expr, lo, hi) directly.

Split corrections: none.
Merge items: none (no headers changed).
Proposed symbols.csv rows: none.
Context-pack issues
- tryfn.py runs the whole TU and prints diff blocks BEFORE the function's name line, so grepping output after a name picks up the next function's block; the pack/run hint should say so (or tryfn should filter to one VA).
- Foreground tool calls with a poll loop get auto-backgrounded after ~1s here.
- The pack's 0x12E3A0 entry shows no convention ("regs[ebx esi]" is only in convprobe), and ctxpack text for 0x11030 doesn't suggest the free-function EDX trick.

Files changed
src/audio/audio_005.cpp
src/audio/vehicleaudioai.cpp
