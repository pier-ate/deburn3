p422_traffic report (0 matched / 4 attempted / 4 assigned)

va | size | status | attempts | note
0x00125790 | 0x2b3 | NONMATCHING | 6 | EnvChannelApply: 4 instructions differ (the -1 scale's temp pointer is ECX and its lea follows the destination lea; game uses EAX and the destination lea after the shufps). Everything else (both branches, tail-merged plane stores, 4 more planes, stack arg, ret 4) equal.
0x00125490 | 0x2f3 | NONMATCHING | 4 | CCarView::Func_125490: prologue, stack args (CONV_STACK on p/n), cross products and the normalise loop match; the game keeps every scalar splat in its own stack slot (frame 0x8c vs 0x2c), loads 0.707 once into XMM6 and splats k first in vector*qz*k; ours reloads the constant and orders products differently (~170 diff lines).
0x001a7600 | 0x307 | NONMATCHING | 5 | CTrafficDriver::InitalisePosition (PS2 CB3TrafficVehicle::InitalisePosition): only the first 6 instructions differ (game: 1.0 loaded into XMM1 before the three zero stores; ours loads it into XMM0 after). Whole rest MATCHes with the real callee shapes.
0x001a7210 | 0x388 | NONMATCHING | 4 | CTrafficDriver::Setup: store schedule differs (game keeps zero in EBX, compares body flag bytes against BL, interleaves ax0/route/link/ax1 stores, loads body late). Source is the old MVP draft rewritten with named fields; promoted out of #ifdef B3_MVP.

Files touched
- src/traffic/C_vt_003B1188.cpp: added SEnvPlane/SEnvPlanes view, Func_125490, EnvChannelApply (ENV_TRI/ENV_NORM macros, #pragma inline_depth(0) region around EnvChannelApply), include world/worldenv.h.
- harness/traffic/C_vt_003B1188.drv.cpp: HarnessEntryP422 + noinline CallEnvChannelApply helper (CVec4 local so the target stays on the stack, R7d); includes audio/sound3d.h, world/worldenv.h.
- src/traffic/traffic_003.cpp: Setup and InitalisePosition now outside #ifdef B3_MVP (externs g_trafficTypeLean/g_trafficModelTab/g_trafficScriptLock/g_trafficScriptDriver moved out too); old MVP drafts of Setup and Mvp_TrafficPlace_1A7600 wrapped in #if 0 (dead); MVP call site now d->InitalisePosition().
- harness/traffic/traffic_003.drv.cpp: defines g_trafficFrames, g_trafficTypeLean, g_trafficModelTab, g_trafficScriptLock, g_trafficScriptDriver; HarnessEntrySetup, HarnessEntryPlace.
- harness/traffic/traffic_003.vec.cpp (new): CVec4::NormaliseLength stand-in that clobbers all registers (the game reloads constants after every call; the real body's include left XMM4+ alive).
- harness/traffic/traffic_003.axle.cpp (new): stand-ins CTrafficAxle::Attach (this=EAX, driver=ECX: driver used before the call) and CTrafficDriver::InitaliseTrailerPosition (0x1A8220, this=EAX, ALIGN_NEED).
progress.py: C_vt_003B1188 13/27 (was 13/25), traffic_003 2/4 (was 2/2), C_vt_003B122C 12/17 unchanged. No regression.

New matching rules / findings
- tryfn.py output prints each function's diff BEFORE its label line (the "differs" line closes the block above it).
- A target the driver never calls is "symbol not found": add a HarnessEntryXxx that calls it like the original caller.
- Inside #pragma inline_depth(0) copying CVec4 with `=` or taking a header operator makes an out-of-line call (ext 0x10001060 etc.): use `.v = x.v` and open-coded __m128 ops there.
- Cross product arguments: the game computes b = p - r before a = p - q (declare tb before ta).
- Two triangles whose second one is identical in both arms of an if/else: compute the second normal in each arm into one variable (plus the point in p2) and do the shared stores after the join; computing the triangle in the arms with stores inside lets the compiler merge the whole tri.
- A stand-in for a callee whose caller reloads constants after the call (game: ucomiss against memory, zero re-xorps'd) must clobber XMM4+: a real leaf body leaves them alive; use noinline + `g = (int)this;` + a call through a volatile pointer, with a CVec4 local for the aligned frame.
- Axle init (two copies of identical field stores): use a __forceinline helper called twice rather than a k<2 loop (the loop stays rolled, edi=2).
- CVec4 read from a pointer then .z taken: `v = **p;` (operator=) gives the game's movaps copy; `CVec4 v = **p;` gives four integer moves.

Split corrections: none.

Merge items (header owners)
- include/traffic/trafficcar.h: added CTrafficDriver::InitalisePosition() (0x1A7600, this=ESI) and CTrafficDriver::InitaliseTrailerPosition() (0x1A8220, this=EAX). Only additions.
- src/traffic/traffic_003.cpp: the MVP link (B3_MVP) previously got Setup from the draft inside #ifdef; it is now the plain definition (same signature, bool Setup(int type, int a2)). Mvp_TrafficPlace_1A7600 is gone, replaced by CTrafficDriver::InitalisePosition (aliases.csv entries for Mvp_TrafficPlace_1A7600, if any, need re-pointing; none found in grep of src/include/harness). Please re-run the MVP link check.

Proposed config/symbols.csv rows (only addresses not already in the file; 0x1A7600 and 0x1A8220 are already present)
0x00125790,EnvChannelApply,func,"stdcall flag=al ch=edi car=esi target=stack ret 4",guess,src/traffic/C_vt_003B1188.cpp,"builds the six collision planes (3 vertices + unit normal each, car+0x11D0, flag byte +0x1351) of an env channel; caller CEnvChannel::Update 0x17D0F0"
0x00125490,CCarView::Func_125490,func,"this=eax q=ecx p,n stack ret 8",guess,src/traffic/C_vt_003B1188.cpp,"builds four fan planes (A,B,D,E,G,H points from q half-extents, p centre, n forward; 0.707 diagonals) at this+0x11D0, flag byte +0x1350"

Context pack gaps
- Pack gave no hint that tryfn prints the diff before the label line.
- Func_125490's stack-arg order (n = first pushed, p second) had to be read off the caller; pack showed only the first call site's pushes.
- Pack listed CTrafficAxle/driver fields but not that CTrafficDriver already had m_60/m_matrix/m_b4..m_c0/m_130/m_14c/m_150 named (found by reading the header).
- 0x3b16c0 is listed as "g_shotMaxDist+0x8?" but is just the pooled literal -1.0f.
