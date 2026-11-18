# f7c: finishing round, seven small near misses (2026-11-19)

2 MATCH, 1 improved, 5 unchanged of 8 functions in 7 TUs; 0 lost (tuscore `--cmp` against a baseline saved
before the first change, every TU). Harness 3484 -> 3487 in build/progress.json (the third is another batch's).
No ltcgfull run and no permuter (brief). No behaviour change. No call to a helper added or removed.

## Functions

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0x1CE6A0 | 583 | 21 -> 0 | MATCH | 19 forms | CAudioStream::Play: the entry read through the member `m_entry`, no local |
| 0x1C0790 | 91 | 12 -> 0 | MATCH | 4 object orders | UpdateUiList: `// HARNESS-ORDER: drv-first` in the driver, no source change |
| 0x1C81C0 | 288 | 12 -> 10 | NONMATCHING | 34 forms | Draw2DTriangles: increments in the order pts, uvs, v |
| 0x1CE290 | 278 | 8 -> 8 | NONMATCHING | 24 forms | StreamReadData: ECX/EDI home of the m_available temp |
| 0x1CA270 | 214 | 12 -> 12 | NONMATCHING | 15 forms | CListenerSet::Find: `set = this` alias dropped (same code) |
| 0x1B33A0 | 107 | 10 -> 10 | NONMATCHING | 15 forms | CFileDevice::OpenFile: result web |
| 0x21790 | 268 | 11 -> 11 | NONMATCHING | 1 (object order) | WaitDiscReady: constant-address CSE, read only |
| 0x1DFC0 | 137 | 9 -> 9 | NONMATCHING | 1 (object order) | SelectEventOrVehicle: ECX/EDX tie, read only |

## What worked

1. **0x1CE6A0 Play (21 -> MATCH): read a pointer through the member it was just stored to, not through a local.**
   The game has `mov ecx,[esi+0x254]; add eax,ecx` (m_table loaded into a register of its own) and
   `mov edx,[esi+0x250]; mov ecx,[edx+0x20]; mov edx,[eax+8]; add ecx,edx` with EAX (the entry) kept alive to
   the end of the block. With `SStreamEntry *entry = ..; m_entry = entry;` and reads through `entry`, VC folds
   the loads into `add eax,[mem]` and reuses EAX for the entry's offset; every form of the sum scored 21-107
   (three earlier rounds and 14 forms here). Written as
   `m_entry = (SStreamEntry *)(m_table + ..); if (offset >= (int)m_entry->m_length) ..;
   m_dataStart = m_header->m_dataOffset + m_entry->m_offset;` the value VC forwards from the m_entry store
   stays in its register and the other loads get registers of their own. The sum is then one statement with no
   early store (`m_entry->m_offset + m_header->m_dataOffset` matches too; `m_dataStart = ..; m_dataStart +=
   m_entry->m_offset` 28; the local for the clamp and the member for the sum 90).
   Signature in a diff: the game loads an operand into a scratch register and adds register to register where
   ours has `add reg,[mem]` or `lea`, and a pointer register outlives its last visible use.

2. **0x1C0790 UpdateUiList (12 -> MATCH): object order.** The only difference was the entry `push ecx` pad
   for the recursive DrawUiItem. esc696 had already found it matching in the whole-program link in address
   order. In the harness the pad appears as soon as the driver's object is linked before the TU
   (drv, TU, .. and r2d6, drv, TU, ..: MATCH; TU, drv, .. and r2d6, TU, drv, ..: 12). The driver now carries
   `// HARNESS-ORDER: drv-first` (the second driver to use it). 6/8 in the TU, the two other NONMATCHING
   scores unchanged (44, 118).

3. **0x1C81C0 Draw2DTriangles (12 -> 10): f2d's increment rule.** `for (..; pts++, uvs++, v++)` gives the
   game's `add ecx,8; add eax,0x18; add edi,8` (the stack-homed uvs pointer's add is emitted first when it is
   written second). Left: the for loop's entry test `cmp eax,edx; jae`. The same order as a do-while (the
   game's structure) has no structural difference but rotates used / end / temp from ESI/EDX/EBX to
   EDX/EBX/ESI (19); `__assume(v < end)` before the for removes the test and gives the same rotation, so the
   for loop's homes come from the entry test's two extra uses. 34 forms are listed in the FUNCTION note.
   The for loop stays (as before this batch) with its known edge: at tris == 0 the game's do-while writes one
   vertex past the batch and ours writes none; the count is unchanged either way.

## Unchanged, with what is new

- 0x1CE290 StreamReadData (8): 24 more forms, none below 8. The three values after the first memcpy
  (m_available, m_readPos, m_wrap) are live together in the game (ECX, ESI, EDI); ours puts the m_available
  temp in EDI, so the m_wrap load waits. Moving `rest` earlier costs 11-55.
- 0x1CA270 CListenerSet::Find (12): the first copy stores z before y and the pb pointer takes ECX. 15 forms;
  reading the second listener through m_listeners[1] instead of `other` costs 39.
- 0x1B33A0 OpenFile (10): the game's success tail is its own return of EDI (`mov eax,edi` before `pop edi`);
  ours is a clone of the not-found epilogue (`pop edi; mov eax,ebp`), which keeps the `mov ebp,edi` copy
  alive. Every form that returns the file directly folds the NULL (56).
- 0x21790 WaitDiscReady (11): ours CSEs only the two stores of &g_dvdDevice (Init's `mov eax,imm` is an
  immediate in both builds) and ESI/EDI are free at that point in the game too.
- 0x1DFC0 SelectEventOrVehicle (9): nothing new beyond the object-order check.
- Driver object first moves none of 0x1CE290, 0x1B33A0, 0x21790, 0x1DFC0.

## Rules (merge items for docs/RULES.md and ltcg-matching.md)

- (f7) A pointer the game keeps in its register after its last visible use, with the operands around it loaded
  into registers of their own (`mov ecx,[m]; add eax,ecx` where ours has `add eax,[m]` or `lea`) = the source
  reads it through the member it was just stored to, not through a local: `m_entry = ..; m_entry->m_length ..;
  m_dataStart = m_header->m_dataOffset + m_entry->m_offset;` (CAudioStream::Play 0x1CE6A0 21 -> MATCH after
  33 local-variable forms).
- (f7) A harness-only missing entry pad (`push ecx`) in a function that matches in ltcgfull: try the driver
  object first (`// HARNESS-ORDER: drv-first`), one harness.py run with the files reordered tests it
  (UpdateUiList 0x1C0790 12 -> MATCH; no effect on register or CSE ties in four other TUs).
- (f7) Loop-tail increments: the f2d order (register pointer, stack-homed pointer, vertex pointer) holds for
  Draw2DTriangles 0x1C81C0 too (12 -> 10).

## Merge items

- Tools that read `build/harness/src__<tu>` by name see a stale directory for a `drv-first` TU: the build
  lands in `build/harness/harness__<tu>.drv` (tools/tuscore.py needs the directory passed:
  `python tools/tuscore.py src/cg1/render2d/render2d_004.cpp build/harness/harness__cg1__render2d__render2d_004.drv`).
  tools/progress.py is right. The stale `build/harness/src__cg1__render2d__render2d_004` is still there (not
  created by this batch, left alone); regwebs / callset / fieldcheck style tools will read it until it is
  removed or they learn the marker.
- Run ltcgfull at the round's end as usual: 0x1CE6A0 should come out matching there; 0x1C0790 already did.
- No shared header was touched. No symbols.csv rows.

## Files changed

- src/cg1/audio/audiostream.cpp (0x1CE6A0 source + note; 0x1CE290 note)
- src/cg1/render2d/render2d_006.cpp (0x1C81C0 increment order + note)
- src/cg1/render2d/render2d_004.cpp (0x1C0790 note only)
- harness/cg1/render2d/render2d_004.drv.cpp (`// HARNESS-ORDER: drv-first`)
- src/cg1/audio/audioengine.cpp (0x1CA270: `set = this` alias dropped, note)
- src/cg1/fs/filedevice.cpp, src/app/discerror.cpp, src/profile/profile_001.cpp (notes only)

## Follow-ups

- 0x1C81C0: find what gives a do-while the for loop's homes (two more uses of v and end outside the loop
  body); that would also restore the game's tris == 0 behaviour.
- 0x1B33A0: a form where the file's return is separate from the result web and the NULL still does not fold.
- Apply rule 1 as a scan: NONMATCHING functions where ours has `add reg,[this+d]` / `lea` and the game a load
  plus a register add, right after a store of a freshly computed pointer to a member.
