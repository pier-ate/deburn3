# Wave 4: front-end screens (`W4B_frontend_screens`)

Harness flags throughout: `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. The agent ran out of budget part-way, so only a
subset of the TUs was reached; the order followed "tiny functions first" rather than strict TU order.
Per-function MATCH is harness evidence only.

## Results (18 functions attempted: 10 MATCH, 8 NONMATCHING)

| va | size | status | attempts | note |
|---|---|---|---|---|
| 0x70B40 | 171 | NONMATCHING | 8 | C_vt_003AC064::Show; the game pushes the 0xE9DA0 call's `this` after the four SetCurrentScreen stores |
| 0x722C0 | 444 | NONMATCHING | 1 | C_vt_003AC054::Open; `and esp,-8` frame (rule 5 of wave3-frontend-2); `m_04 ? 0x10 : 0` is a branch in the game, neg/sbb here |
| 0x7A030 | 390 | NONMATCHING | 5 | C_vt_003ABE2C::Activate; same register-allocation failure as 0x765E0 |
| 0x7A1C0 | 738 | NONMATCHING | 8 | C_vt_003ABE2C::Slot1; first 90 lines identical; callee 0xF1160 takes `width` in XMM5 (no stand-in shape reproduces it); exit blocks are scheduled as separate copies |
| 0x755D0 | 5 | MATCH | 1 | C_vt_003AC0D8::Slot1 |
| 0x7F9C0 | 5 | MATCH | 1 | C_vt_003AC0E8::Slot1, a tail jump to ResetSaveFlows (0x189C0), emitted in the screens/saveprofile range |
| 0x78D50 | 60 | MATCH | 1 | COption::InitChoice |
| 0x78D90 | 57 | MATCH | 1 | COption::InitRange |
| 0x7A4B0 | 49 | MATCH | 2 | COption::InitAction |
| 0x79FF0 | 58 | MATCH | 1 | CMenuScreen::Reset, this=EDX; shared by C_vt_003ABE1C and C_vt_003ABE2C |
| 0x82F10 | 25 | MATCH | 1 | C_vt_003ABFD4::Slot1 |
| 0x86D80 | 15 | MATCH | 1 | C_vt_003ABEEC::Slot1 |
| 0x7AC20 | 27 | MATCH | 4 | C_vt_003ABFDC::HideKeyboard; needs the aligned-caller harness (rule 1) |
| 0x7AB90 | 138 | NONMATCHING | 7 | C_vt_003ABFDC::StoreName; the game pops the cdecl WStrNCpy argument once after the join |
| 0x849D0 | 37 | MATCH | 1 | SongFlagsToChoice |
| 0x84A00 | 128 | MATCH | 3 | C_vt_003ABED4::SetSongChoice |
| 0x84DD0 | 80 | NONMATCHING | 3 | ApplySongOptions; count in ESI, different load order |
| 0x848A0 | 296 | NONMATCHING | 4 | C_vt_003ABED4::Slot1; inlined `SetMode(1)` allocation (same as flow/noticechoice / C_vt_003ABEFC) |

Not functions (split corrections): 0x7A440 (middle of C_vt_003ABE2C::Slot1, which spans 0x7A1C0-0x7A4A1), 0x84320
and 0x84330 (middle of C_vt_003ABED4::Slot0, 0x84260-0x8456F, 784 bytes), 0x86B30 (tail of the function before
it), 0x8D740 (same kind).

Not started: every other function in the task's TU list (about 200). Large ones (>= 0x600) that are deferred by
rule: 0x74C60 (2412), 0x837F0 (2663), 0x7F1E0 (2004), 0x88CF0 (1530 is under; 0x88890 1064 under) were not
looked at; all remaining unattempted functions, including those 0x400-0x5FF bytes, were simply not reached.

## New matching rules

1. **A function whose callee is compiled for an aligned caller gets a `push ecx` / `pop ecx` pad.** 0x7AC20
   starts with `push ecx` only when its callee (0xCDDD0) expects an aligned stack. Harness recipe: call the
   target from two functions that hold a named `CVec2` local (`SS_ALIGNED_FRAME()` in `screen_standins.h`), and
   put a named `CVec2` local in the callee stand-in's own callee (`CSsPinned::Touch`, enabled by
   `SS_ALIGNED_CALLEE`). A local in the stand-in itself moves its `this` to the stack.
2. **A `char` temporary stored to a `bool` member gives `cmp al,bl; setne al`.** 0x7A1C0's enable store needs
   the temporary declared `char`.
3. **A `switch` on a 16-bit field is `sub eax,0; je; dec eax; jne`**, not if/else (0x7AB90).
4. **A struct local copied from a global stays a `rep movsd`** even when one field is read (0x84A00,
   0x84DD0). Statement order matters: `flags &= 0xF8` goes after the copy, and the entry flags are taken as a
   pointer (`unsigned *f = &entries[i].flags`).
5. **Out-of-line copies of inline struct initialisers (COption::Init\*) match straight from the field stores**;
   only the store order is free (try permutations with `tools/variants.py`).
6. **A float parameter in XMM5 (0xF1160)** could not be reproduced in a stand-in: a float whose first use is a
   memory operand, or that is used after a call, stays on the stack. Unsolved.

## Names and layouts

- `CMenuScreen` (new base class in `screenmgr.h`): layout shared by C_vt_003ABE1C and C_vt_003ABE2C (count,
  cursor, titleId, textIds[10], two flag arrays, singlePad, list at +0x4E, items at +0x54). C_vt_003ABE2C is the
  same menu with a sprite set-up tail (0x7A030 calls C_vt_003AB580::Setup 0xCD350).
- `COption` (`include/frontend/menuoption.h`): 0x14-byte option entries built by the menu builders at 0x8F580 and
  0x905xx (kinds 0 action, 4 choice list, 5 range).
- C_vt_003ABFDC (0x3194) is the name-entry screen: +0x40/+0x44 destination buffers (9 characters), +0x48 field,
  +0x4C keyboard-up flag; the typed text is the UTF-16 buffer at 0x553F44.
- C_vt_003ABED4 is the custom-soundtrack screen. `CMusicPreset` (`include/audio/musicpreset.h`, 0x58 bytes at
  0x3EC870) points (+0x4C) at 44 entries of 0x18 bytes whose +0x14 flags (bits 1/2/4) mirror the first 44 bytes
  of the options block (0x4AE1A0).
- 0x1B2E20 is `WStrNCpy`; 0xF0CB0 is `CB3VOptionsSelectComponent::SetItemOn` (this=EDX, item=ECX, `on` on the stack, ret 4);
  0xF1160 is `CB3VSelectComponent::RefreshItem` (this+index on the stack, selected=CL, width=XMM5, ret 8).
- C_vt_003AB520 (0x5B58) has a six-argument setup at 0xE9DA0; CB3HelpBarComponent::SetHelp 0xCA090 lays out a
  one-entry list (`CFeHelpText`, 0x46889C).
- vtable 0x3AC0E8 slot 1 is a thunk to ResetSaveFlows (0x7F9C0).

## Merge items

- `include/frontend/feheap.h`: added `CFeWidget::Raw<T>(offset)` (escape hatch; replace by named fields).
- `include/frontend/widgetmgr.h`: added `C_vt_003AB520::Setup`, `CB3VSelectComponent::{RefreshItem,Items,Selected,Width}`.
- `include/frontend/voptionsselect.h`: added `SetItemOn`. `helpbar.h`: added `SetHelp`, `CFeHelpText`.
  `eventsummary.h`: added `Show` (0xC4AC0). `totalwins.h`: added `Setup` (0xCD350).
- `include/game/savegame.h`: declared `ResetSaveFlows()`. New headers `include/audio/musicpreset.h` and
  `include/frontend/menuoption.h`.
- `screenmgr.h` (owned): CMenuScreen refactor, C_vt_003AC054::Open, C_vt_003AC064::Show, fields for
  C_vt_003ABFDC/FD4/EEC/ED4. The flow state C_vt_003AC124 still calls the free `OpenPauseMenu`; it should call
  `C_vt_003AC054::Open`.
- `SGameOptions::pad00[0x2C]` are the per-song flag bytes.
- `tools/progress.py` shows screens/twoplayernames as 0/0 because its driver needs the extra `twoplayernames.string.cpp`.
- Harness: `harness/frontend/screens/screen_standins.h` gained SS_E9DA0, SS_F0EA0, SS_F1160, SS_CD350, SS_C4AC0,
  SS_CA090, SS_FINDVEHICLE, SS_CDDD0, SS_F0CB0, SS_ALIGNED_CALLEE. Per-TU extras: `*.input.cpp`, `*.music.cpp`,
  `*.string.cpp`.

## Proposed `config/symbols.csv` rows

```
0x000755D0,C_vt_003AC0D8::Slot1,func,thiscall,matched,src/frontend/screens/worldmap.cpp,
0x0007F9C0,C_vt_003AC0E8::Slot1,func,thiscall,matched,src/frontend/screens/saveprofile.cpp,tail jump to ResetSaveFlows
0x00078D50,COption::InitChoice,func,"this=eax 5 stack ret 0x14",matched,src/frontend/screens/tracksetup.cpp,
0x00078D90,COption::InitRange,func,"this=eax range=ecx textId=esi 2 stack ret 8",matched,src/frontend/screens/tracksetup.cpp,
0x0007A4B0,COption::InitAction,func,"this=eax 3 stack ret 0xC",matched,src/frontend/screens/screens_013.cpp,
0x00079FF0,CMenuScreen::Reset,func,"this=edx",matched,src/frontend/screens/tracksetup.cpp,
0x00082F10,C_vt_003ABFD4::Slot1,func,thiscall,matched,src/frontend/screens/soundoptions.cpp,
0x00086D80,C_vt_003ABEEC::Slot1,func,thiscall,matched,src/frontend/screens/pausemenu.cpp,
0x0007AC20,C_vt_003ABFDC::HideKeyboard,func,"this=eax",matched,src/frontend/screens/twoplayernames.cpp,
0x0007AB90,C_vt_003ABFDC::StoreName,func,"this=esi",guess,src/frontend/screens/twoplayernames.cpp,NONMATCHING
0x000849D0,SongFlagsToChoice,func,"flags=eax",matched,src/frontend/screens/soundtrack.cpp,
0x00084A00,C_vt_003ABED4::SetSongChoice,func,"this=ebx song=edx choice=stack ret 4",matched,src/frontend/screens/soundtrack.cpp,
0x00084DD0,ApplySongOptions,func,,guess,src/frontend/screens/soundtrack.cpp,NONMATCHING
0x000848A0,C_vt_003ABED4::Slot1,func,thiscall,guess,src/frontend/screens/soundtrack.cpp,NONMATCHING SetMode inline
0x000F0CB0,CB3VOptionsSelectComponent::SetItemOn,func,"this=edx item=ecx on=stack ret 4",likely,,
0x000F1160,CB3VSelectComponent::RefreshItem,func,"this+index=stack selected=cl width=xmm5 ret 8",likely,,
0x00084260,C_vt_003ABED4::Slot0,func,thiscall,likely,,784 bytes; 0x84320 and 0x84330 are inside it
0x0007A1C0,C_vt_003ABE2C::Slot1,func,thiscall,guess,src/frontend/screens/C_vt_003ABE2C.cpp,NONMATCHING; spans to 0x7A4A1
0x0007A030,C_vt_003ABE2C::Activate,func,"this=eax",guess,src/frontend/screens/twoplayermodeselect.cpp,NONMATCHING
0x00070B40,C_vt_003AC064::Show,func,"this=eax index=esi",guess,src/frontend/screens/titledpage.cpp,NONMATCHING
0x000722C0,C_vt_003AC054::Open,func,"this=ecx b=stack canRestart=al ret 4",guess,src/frontend/screens/raceintro.cpp,NONMATCHING
```
