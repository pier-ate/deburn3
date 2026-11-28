# ea12b: EA SDK small-TU leftovers (Sonnet, partial)

The worker stopped at its tool-call budget after writing 6 of the 24 functions. Four of those match. Nothing was lost
(tuscore --cmp):
- tagfield went from 12 to 14 of 25 functions matching;
- eaonline_21c3e0 went from 3 to 5 of 6.

The coordinator copied this report from the worker's build/reports/ea12b.txt.

## Results

| va | name | status | note |
|---|---|---|---|
| 0x21C400 | HexParse | MATCH | static: the text arrives in EAX, the out pointer in ESI |
| 0x21C550 | NetTime | MATCH | the local-minus-UTC offset in seconds, cached at 0x3C5E20 (-1 means not computed yet) |
| 0x213AB0 | TagFieldSetHex | MATCH | |
| 0x213B70 | TagFieldSetCrypt | MATCH | `const char *pChar = pValue` declared first (24 -> 0) |
| 0x21C440 | NetMd5Digest | NONMATCHING 11 | the ESI / EBP roles of the text pointer and its copy are swapped |
| 0x2141D0 | TagFieldGetHex | NONMATCHING 57 | pData and the char sit in EDX / CL; the game has ECX / DL |
| 0x213970 | TagFieldSetString | NONMATCHING 179 | first draft |
| 0x213770 | TagFieldSetAddress | NONMATCHING 180 | first draft |
| 0x213EC0 | TagFieldGetListItem | NONMATCHING 154 | |
| 0x214040 | TagFieldGetString | NONMATCHING 176 | |
| 0x213230 | TagFieldDecode7 | written, not scorable on its own | static: source in EAX, destination in EBX, the count on the stack; decodes '^' 7-bit packed bytes |

## Not attempted

- tagfield:
  - 0x213280 TagFieldSetRaw, still a harness stand-in;
  - 0x2142B0 TagFieldGetStruct.
- dirtynetxbox: 0x214840, 0x214910.
- netconnxbox:
  - 0x2152A0, 0x2157E0, 0x2153B0, 0x214FC0;
  - the re-check of the four statics annotated "NONMATCHING unverified".
- rankquery: 0x21ACA0, 0x21A770, 0x21A5D0.
- lobbysession 0x21AE50 and 0x21AEB0. These two can't be scored yet: their only callers (0x21B326 / 0x21B32D and
  0x21B38C) are in a function between 0x21B1A0 and 0x21B470 that lobbysession.cpp does not have yet.
  - **0x21AE50:** a static that takes the record in EBX and, on the stack, a struct pointer and a name. It reads up
    to four 0x20-character list items through TagFieldFind and TagFieldGetListItem(..., g_lobbyRequestData, i, 0x2C),
    and stores the count at +0x80.
  - **0x21AEB0:** a static that takes a session pointer in EAX. It reads the XBOX_REMAP list of the "conf" record
    into the host table at 0x41CE00, then calls NetConnStatus('uces') and BuddyXboxControl('xmap', 'xdns').

## Rules

- **Early pointer load:** when the game loads a pointer parameter into a callee-saved register early (`mov ebp,[esp+..]`
  between the pushes), write a local copy of it declared first, e.g. `const char *pChar = pValue;` (0x213B70).
- **Default selection:** write `pKeyText = pKey; if (!pKey || !*pKey) pKeyText = "GS";`. That keeps the game's
  register for both the test and the copy. Assigning `pOut = aField` only after the selection moves the buffer
  pointer's set-up to where the game has it.
- **Two copies of one loop:** the start is parsed inline in the source and the end through a call to the static
  HexParse (0x21C440).
- **String length idiom:** an inlined `strlen(pDefault)` gives the `lea edx,[eax+1]; ..; sub eax,edx` sequence
  (0x214040, 0x213EC0).

## Proposed symbols.csv rows

- 0x21C440 NetMd5Digest, 0x21C550 NetTime, 0x21C400 HexParse, 0x213230 TagFieldDecode7.
- Data: 0x3C5E18 g_uNetMd5Lo, 0x3C5E1C g_uNetMd5Hi (the bounds of NetMd5Digest's memory window).
- Guesses: 0x21AE50 LobbySessionParseList, 0x21AEB0 LobbyRemapInit.

Full rows: build/reports/ea12b.txt.
