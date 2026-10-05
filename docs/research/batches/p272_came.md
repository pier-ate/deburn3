Batch p272_came report

va | size | status | attempts | note
0x00161990 | 0x44b | MATCH | 1 | UnregisterCamTuning(char *p) (p=EAX): 52 UnregisterValue calls at +0x30..+0x200 step 0x10, then +0, +0x10, +0x20, +0x24. Called from CB3World::Release 0x1AA990 (adds 0x2C30 to the object).
0x00162A90 | 0x2db | NONMATCHING (DISABLED, #if 0) | 8 | PlaceAt(CCamPath*, pos, CCamLens *lens, int stream). Algorithm, calls and loop/switch shape agree. Game: pos=ECX (copied to EDI), lens/stream on the stack; ours puts pos on the stack too (and stream in ECX when unpinned, CONV_STACK on lens/stream does not change it). Game also hoists 1.0 into XMM5 and the lens loads (m_70/m_74/m_84) ahead of the dot. Real definition regresses Place 0x162A30 (it matches against the stand-in), so the body is under #if 0 like Hermite 0x163630 and the harness keeps the stand-in (now with the typed signature).
0x0015D340 | 0x37c (0x36c actual) | NONMATCHING | 4 | CFlowTimer::Update(CCamOut*, float) (slot 4 of vtable 0x3AA0C4; pinned thiscall). Structure and all arms agree; the game calls CVec4::Length 0x13C10, unary operator- 0x11570 and Lerp 0x340E0 out of line (ours expands them), keeps constant 2 in EDI, frame 0x44 vs 0x34. -inlT20/-inlfcsw10 broke matched Apply 0x15D170 (reverted).
0x0015DCB0 | 0x38c (0x369 actual) | NONMATCHING | 6 | C_vt_003A975C::V04(CCamOut*, float dt). 2 differing lines of 231: GetQuat set-up order in the tail (game: lea eax,[esp+0x30] then mov ecx,esi; ours the reverse). Everything else, incl. the 7-case switch, out-of-line CVec4 ops, frame 0x254, matches. Good permuter candidate.

Counts: matched 1 / attempted 4 / assigned 4. cameratuning.cpp 15/32 (was 14), C_vt_003AA0C4.cpp 4/7 (unchanged), no drift.

New matching rules
- CVec4 ops (operator=, *=, +=, TransformPoint, GetQuat) that the pack calls "HEADER INLINE, called out of line" came out out-of-line in 0x15DCB0 WITHOUT #pragma inline_depth(0): natural code matched the 231-line body; inline_depth(0) made CMatrix::operator= and the CamLookAt copy out-of-line too (wrong), manual row copies changed the frame (0x154 vs 0x254). Try natural first. The harness link flags /d2:-inlT56 -inlfcsw20 (cameratuning.drv) are what make it work; in C_vt_003AA0C4.drv they are not set and Length/operator-/Lerp expand (adding -inlT20 broke Apply).
- A real definition of a function whose callers match against a stand-in regresses them (PlaceAt/Place): disable with #if 0 + DISABLED-FUNCTION and keep the stand-in.
- Switch with `if (m_slot == 4) return;` before it still lists case 4 in the table pointing at the common tail (arm dropped).
- `CMatrix m; m = *p;` gives 4 movaps pairs; `m = CamLookAt(...)` reads the rows through the returned EAX (rule already known); a per-case hidden slot per call explains the large frame.
- Uninitialised local read in a switch default (`float s; switch ... s = p`) is how the game's "p unchanged" arms compile (cases 0 and 2 share one arm).

Split corrections
- 0x15DCB0 ends at 0x15E019 (size 0x369), jump table at 0x15E01C (8 dwords); 0x15D340 ends at 0x15D6AC (size 0x36c), jump table 0x15D6AC (4 dwords). The task sizes include the tables.

Merge items (shared headers, additions/in-place only)
- include/camera/cameratuning.h: added <stddef.h> and camera/C_vt_003A93D0.h includes; C_vt_003A975C: V04() -> V04(CCamOut *out, float dt) (signature change; the only stand-in was harness/camera/cameratuning.drv.cpp, updated), m_pad04 split into m_08 (unsigned char), m_0c (const CVec4 *) with offsetof checks; added CCamLens, CShotRacer, extern g_camEyePts/g_camAimPts (0x413D00/0x413F40, CVec4[][3], defined only in the harness; needs a real definition/owner TU before the final link), UnregisterCamTuning, PlaceAt now typed (CCamLens *lens, int stream; was int a, int b; Place casts a).
- include/race/playerflow.h: added CFlowTimer::Update(CCamOut*, float).
- harness: cameratuning.drv.cpp (PlaceAt stand-in retyped, CamLookAt stand-in, tables, calls), C_vt_003AA0C4.drv.cpp (LeaveSubState stand-in, Update pin + call).

Proposed config/symbols.csv rows
0x00161990,UnregisterCamTuning,function,custom(eax=block),medium,p272_came,52 UnregisterValue calls; caller CB3World::Release 0x1AA990
0x00162A90,PlaceAt,function,custom(eax=path;ecx=pos;stack lens,stream;caller-pop),medium,p272_came,frustum-corner ray cast moves pose forward; body disabled
0x0015DCB0,C_vt_003A975C::V04,function,thiscall ret 8,medium,p272_came,in-car/chase shot placement by m_slot (0..7)
0x0015D340,CFlowTimer::Update,function,thiscall ret 8,medium,p272_came,flow timer step: progress/ease/blend of pose records +0x10/+0x60
0x00413D00,g_camEyePts,data,CVec4[][3],medium,p272_came,eye points per mode idx stride 0x30
0x00413F40,g_camAimPts,data,CVec4[][3],medium,p272_came,aim points per mode idx stride 0x30

Context pack corrections
- Pack listed sizes 0x38c/0x37c that include the trailing jump tables (real ends 0x15E019 / 0x15D6AC).
- Pack called 0x162A90's params (a,b ints); real: lens pointer (fov at +0x6C, +0x70, +0x74, dist +0x84) and world-stream index.
- Pack showed no CCamOut/ownership for V04's `this+0xC` (pointer to CVec4 target pair) and +0x08 byte index; had to be derived from the disassembly.
- tryfn prints each function's diff BEFORE its status line (easy to misread as the next function's); filtering by status line needs "diff above".
