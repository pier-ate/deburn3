ddc03 (2026-10-31): six more functions from the live decompdecomp project (Windows c8847bc1), after
tools/ddcdenames.py gave its raw D_<addr> names back their names here (or float literals for unnamed .rdata
constants). Each TU has no D_ name left in its source and keeps every match.

va | size | status | attempts | note
0x168FC0 | | MATCH | | C_vt_003A94F4::OnMessage
0xBB320 | | MATCH | | C_vt_003AB560
0x2B3B0 | | MATCH | | gamemodes_013
0xFD490 | | MATCH | | netsession
0x313E0 | | MATCH | | radialblur
0x19DC60 | | MATCH | | world_009

ddcdenames over the 38 pending TUs: 9 came out with no D_ name; 6 of those keep their matches (above). The other
3 (C_vt_003AB368, trafficmodels, audio_018) and the 29 with names left need hand work: the project's harness defines
its D_ stand-ins as non-const extern "C" objects, and its matched code depends on them, so after a rename the
stand-ins must define our name (C++ linkage, its real type). 581 D_ uses in total: 224 .rdata floats, 224 with an
exact name here, 133 at addresses with no exact name (mostly fields inside a struct global).
Pending in git stash "ddc03 pending" (32 TUs, 47 harness matches).
