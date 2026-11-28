# ea15a: EA SDK first drafts of the large functions (Sonnet, partial)

No new MATCH, nothing lost (`tuscore --cmp` on tagfield and buddyxbox; `progress.py eaonline/` shows DRIFT rows only in
buddyclient.cpp, which ea14e is editing). Five drafts written, all NONMATCHING; the tool budget ended before the other
six functions.

## Results

| va | name | size | status | score | note |
|---|---|---|---|---|---|
| 0x213280 | TagFieldSetRaw | 0x225 | NONMATCHING | 423 | real body; the harness stand-in is removed (a `memmove` stand-in for 0x2442A0 was added) |
| 0x2142B0 | TagFieldGetStruct | 0x26C | NONMATCHING | 370 | format-driven unpacker; `TagFieldGetStruct` added to include/eaonline/tagfield.h |
| 0x225FD0 | BuddyXboxDiff | 0x26E | NONMATCHING | 237 | stand-in removed; `strncpy` stand-in (0x243880) added; frame within 1 byte |
| 0x222450 | EaCacheUpdate | 0x2C0 | NONMATCHING | 206 | new name; the callees 0x226860 / 0x2268C0 are stand-ins with guessed signatures |
| 0x222AE0 | EaSortCtx | 0x376 | NONMATCHING | 366 | natural merge sort over pointer arrays plus an in-place cycle permutation |
| 0x221630 | ProtoAries (1292) | | not attempted | | budget |
| 0x21A8B0, 0x219F10 | rankquery | | not attempted | | budget |
| 0x2190E0, 0x219570 | protohttp | | not attempted | | budget |
| 0x224CA0 | cryptmd5 transform | | not attempted | | budget |

TagFieldDecode7 0x213230 is still only called from GetListItem / GetHex; it has no caller in the two new functions, so
it was not touched.

## What the functions do (for the next worker)

- **TagFieldSetRaw 0x213280** `(record, length, "NAME=value")`:
  - character class table at 0x36FD50 (letters upper-folded, digits and `_` as themselves, `:` and `=` = 1, else 0), now `_TagField_aClass` in the file;
  - delimiter global `g_cTagDelim` (0x3C5DA0, `'\n'`);
  - a field starting with `~` only appends the delimiter;
  - otherwise the record is scanned token by token; a match replaces the old field, no match appends;
  - the tail is moved with `memmove` (0x2442A0), the field copied with `memcpy`, and the last byte is the delimiter or NUL;
  - the shrink case in the game calls `memmove(start, start - delta, ...)`, which looks like an original bug (kept as is);
  - the game returns -1 for the pRecord test with its own `or eax,-1; ret` before `push ebx`, while ours merges the returns; the game's loop is also laid out differently.
- **TagFieldGetStruct 0x2142B0** `(data, out, size, format)`: `#name=` prefix skipped, `<count><a|b|w|l|s>` items (a = skip, b/w/l = 2/4/8 hex digits, `-` negates, s = string with `%xx` escapes), trailing `*` repeats the last item. With `out == 0` it writes into a 0x3F8 byte stack buffer and its end pointer stays `0 + size`.
- **BuddyXboxDiff 0x225FD0** `(pX, pPrev, pFresh, pEvents)`: events 'A' (0x41, new friend), 'C' (0x43, state changed, flags = old ^ new) and 'D' (0x44, dropped). It flushes every 25 events through BuddyXboxNotify and `pCallback4630(pX, count, iState, events, pUser462C)`. The header names the two list parameters `pNew, pOld` in the opposite order; BuddyXboxUpdate passes (previous list, freshly polled list).
- **EaCacheUpdate 0x222450**: ages the cache (clock = seconds since creation, +1 per 1000 ms), re-queries stale entries, handles the answers from 0x2268C0, calls the per-entry and the global callbacks.
- **EaSortCtx 0x222AE0**: signature `(ctx, base, count, size, cmp(ctx, a, b))`; the one declared in lobbylist.cpp (`EaSortCtx`).

## New matching notes

- A function that is a plain `or eax,-1; ret` for its first parameter test but `pop ebx; ret` for the second means the two returns were not merged in the game; ours merges them whatever the source shape (0x213280). Not solved.
- `mov eax, N; call 0x244C10` is `_chkstk` (large local frames: 0x1C28 in EaSortCtx); the harness DLL does not need a stand-in for it.

## Proposed symbols.csv rows

- 0x00222450,EaCacheUpdate,func,cdecl,likely,ea15a,"(cache): ages the shared address cache, re-queries stale entries, handles resolver answers"
- 0x00222AE0,EaSortCtx,func,cdecl,likely,ea15a,"(ctx, base, count, size, cmp(ctx,a,b)): merge sort over a pointer array + cycle permutation"
- 0x00225FD0,BuddyXboxDiff,func,cdecl,likely,ea15a,"(pX, prev list, fresh list, events): 'A'/'C'/'D' events, flushes every 25"
- 0x00226860,EaDnsQuery,func,cdecl,guess,ea15a,"(handle, name, text, -1) sends a query"
- 0x002268C0,EaDnsPoll,func,cdecl,guess,ea15a,"(handle, name buffer, &len, &result) next answer"
- 0x003C5DA0,g_cTagDelim,data,,likely,ea15a,"char: field delimiter of TagFieldSetRaw (0x0A)"
- 0x0036FD50,_TagField_aClass,data,,likely,ea15a,"name character class table (0 other, 1 ':' '=', else upper-cased char)"

## Merge items

- include/eaonline/tagfield.h: added `TagFieldGetStruct`; include/eaonline/eaonline_221e80.h: added `EaCacheUpdate`. (Only additions.)

## Pack notes

There was no context pack for this batch; I disassembled with tools/xbedis.py. The scripts in build/ea15a/ are scratch.
