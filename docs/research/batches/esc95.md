esc95 (opus escalation): LobbyTranslateError 0x1BCA20 vs LobbyGameCallback 0x1BAF10, src/cg1/online/C_vt_003AC6F8.cpp

TU count: before 92/95 (body compiled out, volatile-reading driver stand-in); after 93/96 (progress.py C_vt_003AC6F8).
The 3 non-matching functions are unchanged: 0x1BB040, 0x1BBAE0, 0x1BB6B0.

va | size | status | attempts | note
0x1BCA20 | 1657 | MATCH | 14 variants | enabled for the harness (#if B3_MVP/B3_FINAL_DRAFTS guard removed), stand-in removed from the driver; result read back via `const int &result = status; return result;`
0x1BAF10 | 0x56 | MATCH (kept) | - | matches again with the real 0x1BCA20 body
0x1BC310 | 0x6B | MATCH (kept) | - | it constrains the fix from the other side (see below)

Exact cause:
LTCG's mod/ref summary of a callee comes from the code before optimisation, not from the emitted body. The
game's callers show that the game's summary of 0x1BCA20 is "reads memory, writes none":
- 0x1BAF10 keeps the m_failed/m_busy stores after the call ("reads": stores can't move above it).
- 0x1BC310 keeps m_46C+'new0' in EDX across the call ("no writes": no reload).
Our plain `return status;` body is memory-free, so LTCG sank the call in 0x1BAF10 below the stores (client
in EDX, zero in EBX, push/pop ebx). A write through a pointer to the local (`*ps = K`) fixed 0x1BAF10 but
broke 0x1BC310 (the sum was recomputed after the call). A read through a reference or pointer to the local
fixes both, and the emitted 0x1BCA20 is unchanged (440/440).
No effect (still memory-free): `return *&status;` (folded by the front end), a dead load of a non-volatile
global, a static const int[1] initialiser, an empty static vararg debug call, __declspec(noinline), and
per-case `return K;` (that one also changes the body: 78/96).

New matching rule (docs/research/ltcg-matching.md "esc95"; docs/RULES.md line):
- LTCG's mod/ref summary is taken before the callee is optimised. "Reads only" = a reference/pointer read of a
  local (`const int &r = x; return r;`); "writes" = a write through `int *p = &local`. Diagnose it from the
  callers: stores kept after the call mean "reads"; a value kept in a register across the call means "no writes".

Follow-up for others (not done):
- harness/frontend/online/C_vt_003AC0C0.stubs.cpp:98 still has a volatile-reading stand-in for 0x1BCA20 (it
  reads only, so that is consistent). Nothing to change unless that TU ever includes the real body.
- tools/finallink.py:264 names 0x1BCA20 as an example of a B3_FINAL_DRAFTS function. It no longer is, but the
  docstring is only an example.
- The MVP build already compiled this body (it was under B3_MVP), so the MVP link is unaffected apart from the
  reference read.

Split corrections: none.
Merge items for header owners: none.
Proposed symbols.csv rows: none (0x1BCA20 is already present).

Files changed:
src/cg1/online/C_vt_003AC6F8.cpp
harness/cg1/online/C_vt_003AC6F8.drv.cpp
docs/research/ltcg-matching.md
docs/RULES.md
