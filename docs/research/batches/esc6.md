esc6 (Opus escalation): loadscreen NextList0..6 shared-tail diff

va | size | status | attempts | note
0x62830 | 0x48 | MATCH | 13 variants (2 batches) | NextList0, shared-return shape found here
0x62880 | 0x50 | MATCH | 1 | NextList1, same shape applied
0x628D0 | 0x50 | MATCH | 1 | NextList2
0x62920 | 0x50 | MATCH | 1 | NextList3
0x62970 | 0x50 | MATCH | 1 | NextList6
0x629C0 | 0x50 | MATCH | 1 | NextList4
0x62A10 | 0x50 | MATCH | 1 | NextList5
progress.py loadscreen: 10/11 (was 3/11). The remaining one, 0x61E00 ApplyPendingProfile, was not assigned and is unchanged.
No driver or header change; only src/frontend/loadscreen.cpp was edited (7 bodies; NONMATCHING annotations removed).

Root cause / new rule (added to docs/research/ltcg-matching.md "Shared return tail" and as one line in docs/RULES.md "Branches, returns, bool"):
When unrelated paths branch into the same constant-return block, the source has ONE `return -1;` at the end
of the function that those paths fall through to. Here the loop guard `n<=0` jumps into the plain path's `or eax,-1`.
Matching shape:
    if (plain) { if (cur + 1 < K) return cur + 1; }
    else { if (cur == -1) return list[0];
           for (int i = 0; i < n; i++) if (list[i] == cur) return list[i + 1]; }
    return -1;
A `goto none; ... none: return -1;` form also matches.
A ternary or per-path `return -1` (the old source) gives the 2-line jl->last-ret diff, and so do while/for/early-ret variants.
A shared result variable or `if (!plain)` ordering gives a 22-29 line diff (the convention or registers change).
Variant files: build/agent_esc6/v1.txt, v2.txt; outputs in build/variants/frontend__loadscreen/.

Split corrections: none.
Merge items for header owners: none.
symbols.csv: all 7 addresses already present (p11_fe). Suggest the coordinator change their confidence from `likely` to `matched`. There are no new rows.
