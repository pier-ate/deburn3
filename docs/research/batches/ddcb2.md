Batch ddcb2 report

va | size | status | attempts | note
0x135350 | 0x142 | MATCH | 3 | CSoundMgr::ApplyOptions: volume stores through a MATCH_VOLATILE float* (ddc form) plus g_sfxScaleB read through a const alias (g_sfxScaleBc, /alternatename to ?g_sfxScaleB@@3MA); plain non-const global is reloaded after the volatile stores
0x1637C0 | 0xa6 | MATCH | 1 | AddPoint: ddc body (m_960 stored per arm, keys + (m_964 - 1) indexing)
0x1CC3E0 | 0x31d | MATCH | 3 | CVoice::SetParams: one shared `out` float, flags&0x10 arms with handle local, `else if (flags&0x80)` tail with shared PoolVoiceUpdate
0x1CAE30 | 0x381 | NONMATCHING | 4 | StartChannel 114 -> 40 (ddc clamp / min-max distance arm shapes); left XMM alloc: game computes volume in XMM0 with 0.0 in XMM1, ours 0.0 in XMM2; const aliases of g_audio4A1EF0/g_streamBaseVolume did not help (reverted)
0x1BF410 | 0x17a | MATCH | 1 | SSphereNode::Recompute: ddc intrinsics loop, g_k3B168C[0] / (float)n, inline dirty-list insert; needs harness/cg1/online/online_010.consts.nogl.cpp (new)
0x1BF130 | 0x2dc | MATCH | 1 | CSphereTree::Insert: ddc goto-again form, Vec4Sub().Length(), inline list inserts (was 337)
0x1C8A60 | 0x1aa | MATCH | 3 | CViewCamera::Update: ddc body (w/h locals, inv ref, tmp0/tmp1, CopyMatrix); TexProjection definition takes (cam, offset, invWindow) (same types, only the order) so invWindow lands in EDX; literal 1.0f (not g_k3B168C[0], which reloads)
0x1C7960 | 0x324 | MATCH | 1 | Draw2DColouredVerts: parameter order (origin, points, ...) as ddc; join block and loop as ddc. See merge items
0x6E370 | 0x67 | MATCH | 1 | FlowState170_Mode4: case 1 if/else with volatile int* compares on g_xnetLink.m_18, both arms call Func_FC9F0 first
0x9E160 | 0x426 | NONMATCHING | 1 | Func_9E160 77 -> 6 with ddc's sequential entry stores; left: `lea esi,[esi+esi*2]` vs `xor edi,edi` order in the j==2/3 arm (2 moved rows)
0xB2860 | 0x32e | not-attempted | 0 | out of tool budget; ddc body differs from ours (p-pointer form with new_var, timer local before the stores, CgsID copies, track local); port from build/ddc_c8847bc1/src/auto/b3_frontend_online_C_vt_003ABE84.cpp:156

Side effect: TexProjection 0x1C8870 (not assigned, NONMATCHING before and after) now carries ddc's body; its best score is 121 (163 with our old body under the swapped order). Not re-checked against its HEAD score; it was NONMATCHING either way.

TU: soundmgr HEAD 2/3 -> 3/3 (ours file: 3 annotated)
TU: cameratuning HEAD 25 -> 26 of 42
TU: audioengine HEAD 68 -> 69 of 80
TU: online_010 HEAD 3 -> 5 of 7
TU: movieplayer HEAD 0 -> 1 of 2
TU: render2d_006 HEAD 25 -> 26 of 35
TU: C_vt_003AC170 HEAD 10 -> 11 of 11
TU: C_vt_003ABE7C HEAD 8 -> 8 of 14 (Func_9E160 77 -> 6)
TU: C_vt_003ABE84 HEAD 4 -> 4 of 5 (untouched)
Whole-tree matched count at the end of the per-TU progress runs: 3121 (each TU step +1/+2, no drops seen).

New rules learnt
- A non-const .data float that the game reads next to MATCH_VOLATILE stores must be read through a const alias or the compiler reloads it after the stores: `extern const float g_xc; #pragma comment(linker,"/alternatename:?g_xc@@3MB=?g_x@@3MA")` reproduces ddc's `extern "C" const float D_<addr>` effect without a raw D_ symbol (ApplyOptions 0x135350, score 3 -> 0). The same alias for g_audio4A1EF0 in StartChannel had no effect.
- 1.0f at 0x3B168C: the incomplete array g_k3B168C[0] fits Recompute (reads once as `divss`), but Update 0x1C8A60 matches only with the literal 1.0f (the array form reloads the constant per use, 44 -> 10).
- A parameter-order swap of two same-typed params (TexProjection offset/invWindow, Draw2DColouredVerts origin/pts) is not a header change (same mangled name) but it decides which register/stack slot each gets: R9 says swap the definition and every call.

Merge items
- Draw2DColouredVerts (0x1C7960) now takes (origin, points, count, uvs, colours). Callers in other TUs still pass (pts, &origin, ...) and must swap the first two arguments: src/frontend/render/render_004.cpp:245,257,384,399; render_005.cpp:218; render_008.cpp:65,185; src/game/game_010.cpp:250 (own decl), 322; src/net/net_005.cpp:26 (own decl), 68,75,122,130; src/render/C_vt_003AB368.cpp:1340,1459,1460,1523,1617; their harness drivers/stand-ins likewise. Header include/cg1/twod.h:92 should rename the first two params (origin, points). Matching of those callers is unaffected for now (same types), but their semantic arguments are now swapped until fixed; run their TUs' progress after fixing.
- harness files added: harness/cg1/online/online_010.consts.nogl.cpp, harness/cg1/render2d/movieplayer.consts.nogl.cpp (each defines `extern const float g_k3B168C[1] = {1.0f}`); the movieplayer one is currently unused by src (Update uses the literal) but harmless.
- include/input/options.h g_sfxScaleB: could be declared `extern const float` if the loader writes it elsewhere; the alias in soundmgr.cpp is the workaround.

Proposed symbols.csv rows: none.

Pack corrections / gaps
- ddc's source for 0x1637C0 carried the same stale NONMATCHING comment as ours but a different body that matches; the pack's "ddc matched" claims are only verifiable by building (ddc's comment lines are not reliable).
- ddc's 0x9E160 was also still annotated NONMATCHING 77; its body (sequential entry stores) gave 6 here, not MATCH.
- Pack did not show that TexProjection's param order differs between ddc and ours (ddc swapped offset/invWindow).
