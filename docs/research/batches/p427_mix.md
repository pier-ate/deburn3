Batch p427_mix report

va | size | status | attempts | note
0x0008E800 | 0x1a (batch said 0xd0) | skipped: false start | 0 | tail of 0x8E0C0 (0x8E0C0-0x8E8A7); `push 0xb701a7e2/0xa9e00000; call CSfxPlayer::Play; pop x4; ret` is that function's epilogue. Split correction: drop 0x8E800 from the function starts (eatos.cpp).
0x001486D0 | 0x149 | MATCH | 3 | CAmbientSlot::Func_1486D0 in src/audio/audio_014.cpp. audio_014 TU 25 -> 27/51 together with 0x142690 (the TU count was 25/50 before).
0x00142690 | 0x1f6 | MATCH | 2 | CAmbientLoop::Update in src/audio/audio_014.cpp.
0x00163630 | 0x183 | NONMATCHING | 5 | CKey::Hermite, now the real body in src/camera/cameratuning.cpp (was #if 0 + harness stand-in). Convention, frame, basis call, TransformVec4 call all match and the caller PosAt 0x163C90 still MATCHes against the real body; left: the 1.0 literal is hoisted into XMM5 before the matrix copy-back in ours, the game loads it into XMM0 just before the TransformVec4 call.
0x000B6F90 | 0xa06 | not-attempted | 0 | DrawTallySprite (draw callback, ~600 instructions: fcos animation of up to 6 effects keyed by ctx flag bits, glyph walk of the points text through g_font tables, up to 4 outline draws via Draw2DRects 0x1C7430). Too large for the call budget left after the other three; ctx layout read so far: ctx+0 C2DTexture*, +4 points (-1 = none, else IntToWStr text), +8 float t (0..1 animation), +0xC flag byte (bits 1,2,4,8,0x10,0x20,0x40), +0xD flag byte (bit 0).

New matching rules
- (0x1486D0) A function with `and esp,-16` and no aligned local, whose params are plain stack floats and a CSoundParams: `CONV_ALIGN16_OBJ();` at the top gives the frame (CVec4 alignment object); with it the whole body matched. CSoundParams stores `m_volume = volume;` BEFORE `m_sound = sound;` here (game: volume at P+0x1C stored first); AmbientPlayAt 0x148520 is still untouched (not retried).
- (0x142690) A helper the game expands inside another function (CAmbientLoop::StopVoice 0x142C80 inlined into Update's else arm) must be written out in place: the extra zero stores (m_voice = 0, m_1c = 0, m_04 = 0, active = false, m_38 = 0) then count as >= 4 zero stores and give EBX = 0 (esc50). Calling the member left EBX unused and cost the whole function.
- (0x142690) A per-racer flag at g_hudHidden 0x73BACA (+0x27E0 stride) walked in a loop needs g_numLocalRacers and g_hudHidden in the harness escape array (they are owned by other TUs: defined in harness/audio/audio_014.p290.cpp).
- (0x163630) CKey::Hermite = member of the PREVIOUS key (this = ESI = row 0), declared (m0, next, m1, t) with t and m1 on the stack/EAX as the game: (m1, next, m0, t) swaps the roles of EAX and the stack pointer; (m0, next, m1, t) gives game's this=ESI/next=ECX/m1=EAX/m0=stack and PosAt (`k->Hermite(&m0, &keys[i + 1], &m1, t)`) MATCHes with the real body. `CMatrix basis = HermiteBasis(..); g = basis;` and `CVec4 r; r = TransformVec4(..)` make the copy-backs read the stack slots / EAX like the game.

Split corrections
- 0x8E800: not a function (see above); config/function_starts: remove it.
- 0xB7120 is a false start inside DrawTallySprite (real extent 0xB6F90-0xB7996), as the pack said: config/function_starts_vtable_agent.csv.

Merge items
- include/camera/cameratuning.h: CKey::Hermite signature CHANGED from `Hermite(const CKey *prev, const CVec4 *m1, const CVec4 *m0, float t)` to `Hermite(const CVec4 *m0, const CKey *next, const CVec4 *m1, float t)` (this = previous key). Updated: src/camera/cameratuning.cpp (definition + PosAt call site), harness/camera/cameratuning.drv.cpp (stand-in deleted; HarnessEntry untouched). No other prototype/stand-in existed (grep src/ include/ harness/).
- harness/audio/audio_014.p338.cpp: stand-in of CAmbientSlot::Func_1486D0 removed (real body in src). harness/audio/audio_014.p290.cpp: stand-in of CAmbientLoop::Update removed; g_numLocalRacers and g_hudHidden defined + escaped there (progress.py audio_014: 27/51; cameratuning: 18/42, PosAt still MATCH).
- src/audio/audio_014.cpp declares `extern int g_numLocalRacers; extern bool g_hudHidden;` locally (also declared in include/app/racetask.h / audio_015.cpp); move to a header if wanted.

Proposed config/symbols.csv rows
(none: all four addresses are already named in the pack)

Pack gaps
- ctxpack's "first lines at 0xb7096" for DrawTallySprite: the first 600 instructions need two xbedis calls; consider --full for large functions.
- The pack said CAmbientLoop::Update has "no stand-in" for its callees, but harness/audio/audio_014.p290.cpp held the stand-in for Update itself; and Func_1486D0's stand-in lived in p338. ctxpack lists `stand-in` only for callees, not for the target itself: a duplicate-definition trap when the target is added to src (had to find/remove them by grep).
- tryfn prints every differing function of the TU in the file order and puts each function's header line AFTER its diff lines; easy to misread which diff belongs to which address.
