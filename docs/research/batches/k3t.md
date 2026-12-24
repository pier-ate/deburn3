Batch k3t (Opus): link gap, harness repairs, online leads. Worktree D:/Projects/b3-alloc, snapshot wave-i build/ltcgfull_i11 (3,969).
STATUS: running (draft)

FINDINGS SO FAR
- 0x13B480: the 9 comes from ltcgfull's automatic /EXPORT of g_skidTuned (0x4A1DC6), which starts as soon as src defines the global.
  k2t's relink kept the older snapshot's export list, so it did not show. Sublink: exported 9, not exported 0.
- k2t's sublink tool (sl.py) dropped EVERY data /EXPORT (it looked up the name with ",DATA" attached). Its "own TU alone" figures
  therefore describe links without data escapes.
