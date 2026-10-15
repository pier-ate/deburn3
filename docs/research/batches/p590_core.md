p590_core report (stopped early: no function reached MATCH; budget use ~55 calls)

va | size | status | attempts | note
0x1B2EF0 | 148 | NONMATCHING | 5 | "symbol not found" fixed: the FUNCTION line lacked the mangled name (now ?IntToWStr@@YAPAGPAGIHG@Z) and HarnessNumbers is now in inline_depth(0). Harness now compares it: body identical, only entry convention differs (game dst=EAX copied to EBX, minDigits/separator on stack; ours 3 stack args, value=ECX). Tried: non-constant dst at all callers, no stack-local caller, no ITOW callers, dst used directly, pad as while(pad--). Unmatched; not a caller-set-up issue.
0x52AB0 | - | not-attempted | 0 | "symbol not found" because CHud::Setup is under #if B3_MVP||B3_FINAL_DRAFTS (not compiled in the harness); esc28 notes say the fix is in hud_009 stand-in alignment, not in Setup. Left alone.
0x1C99D0 | 348 | NONMATCHING | 2 new (+prior) | variants count-first, key-first/do-while: worse. Note extended in source.
0x1C9E50 | 55 | NONMATCHING | 6 new variants | same 6 differing lines (flag AL vs CL, bank lea ECX vs EAX); note extended.
0x1CC3E0 | - | not-attempted | 0 | equiv "convention" line is a probe artifact (ours stack[+8]); real diff is XMM numbering only.
0x125100 | - | not-attempted | 0 | scheduling-only note, permuter already ran 900 s; MakeBasis 0x121C00 in same TU also differs.
0xF68E0 | - | not-attempted | 0 | Interface fix identified, not applied: game is text=EAX, pivot=ECX, this+pos,colour,colour2,height,scale,flags,maxWidth on stack (ret 0x20). Declared order (text, pivot, pos, colour, colour2, height, scale, flags, maxWidth) should give that by R3, but needs changing the CFeSprite::SetText signature in include/frontend/C_vt_003AB5D8.h and ~25 callers across src/frontend/widgets/*, src/hud/{awards,hudsigns,hud_001}.cpp, harness stand-ins (other agents' TUs). Merge item below.
0x1AE340, 0x1AE6F0 | - | not-attempted | 0 | not harness-compared / draft state.
0x9EE60, 0x57040, 0x165F0, 0xADFE0, 0x977D0 | - | not-attempted | 0 | multi-KB diffs (equiv: 2269 / 3890 / 1752 B different); out of budget.

Before/after TU counts: string_001 5/8 -> 5/8; audioengine 56/80 -> 56/80 (progress.py re-run after edits). Whole-tree 2619 matched (cache value).

New matching rules: none.

Split corrections: none.

Merge items:
- include/frontend/C_vt_003AB5D8.h CFeSprite::SetText: reorder declaration to (text, pivot, pos, colour, colour2, height, scale, flags, maxWidth) and update all callers (list above) in one coordinated change; expected to give game's text=EAX/pivot=ECX, ret 0x20 and fix the interface for 7 final-link neighbours.

Proposed symbols.csv rows: none.

Context pack gaps: build/ctxpack_p590_core.md did not exist; used tools/tryfn.py + equiv.py. tryfn prints the full diff of the TU's other differing functions (long output). variants.py replaces the function body up to the next // FUNCTION, so trailing extern declarations between functions must be re-added to every variant block.

Files changed:
harness/cg1/string/string_001.drv.cpp
src/cg1/string/string_001.cpp
src/cg1/audio/audioengine.cpp
