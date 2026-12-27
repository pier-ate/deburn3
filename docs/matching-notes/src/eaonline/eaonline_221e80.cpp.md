# Matching notes: src/eaonline/eaonline_221e80.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00221F20 EaTablePop

FUNCTION: 0x00221F20 _EaTablePop (removes some node and returns its value, 0 when empty)
ea20e: 33 -> MATCH with the skip loop's cursor stored through `int *pPop = &pTable->iPop` (the store through a
pointer kills the CSE of pTable->apBucket, as ea16e's dead `pTable++; pTable--;` did); an inline helper did not

the cursor is stepped through a pointer to the member: the store may alias pTable->apBucket, so the
game reloads it every pass (ea20e)

## 0x00222340 EaCacheOldest

FUNCTION: 0x00222340 _EaCacheOldest
ea20e: the bound in a local (the game's EBP), the age as the int difference masked `& 0xFF` (the clock's
zero-extended copy spilled to a slot) and `i = 0` at the declaration (the counter zeroed first): 47 -> 3 -> MATCH
(static, cache in ECX: index of the entry with the oldest stamp)

## 0x00222450 EaCacheUpdate

FUNCTION: 0x00222450 _EaCacheUpdate (k1s 78 -> MATCH: one entry-table pointer for the whole function, set before the
first call; j1s 206 -> 78: one text buffer, the key search in an inlined helper, the masked differences in int. The names in the poll record are guesses)
age the cache: expire stale entries, send queries for the entries that are due (at most one per 100 ms since
the last send) and process the answers the resolver has ready

## 0x00222710 EaCacheTouch

the found arm first (ea22e: `iFound == -1` with the arms the other way round put the found block last, 94)
