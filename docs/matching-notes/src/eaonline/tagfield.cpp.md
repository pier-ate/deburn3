# Matching notes: src/eaonline/tagfield.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

---- the module's tables, in the game's order (.rdata 0x36F850-0x36FFD0; p4x: a native object keeps the source order) ----

flag bit -> letter (.rdata 0x36FE50): a table like the others, not a literal, which would stand behind them (p4x)

month lengths (.rdata 0x36FF70): the leap-year row first, indexed by `iYearDays & 1` (366 -> 0, 365 -> 1)

## 0x00213000 TagFieldParseDigits

FUNCTION: 0x00213000 _TagFieldParseDigits
up to iMax decimal digits (256 when iMax <= 0) into *pValue; returns the first character not consumed.
Static, not address-taken: register convention eax = pStr, esi = pValue, ecx = iMax (ea3e)

## 0x00213050 TagFieldGmTime

`static TagFieldTmT *TagFieldGmTime(TagFieldTmT *pTm, unsigned int uTime)`
(pTm, uTime): the time is computed before &tm is pushed (ea10e)

## 0x002131A0 TagFieldMkTime

---- ea12b: hex / escaped / address writers and the getters ------------------------------------------------------

the quote character a value starts with into *pQuote ('"' is skipped, else 0); returns the advanced pointer: the
SDK's inlined getter (ea22e: as an out-parameter getter TagFieldGetString's count loop keeps iCount in EAX,
123 -> 88, GetListItem 154 -> 150; a char-returning `char QuoteChar(const char **)` or local-variable forms 118-167)

## 0x00213230 TagFieldDecode7

the read cursor is a local copy of pSrc (ea16e: stepping pSrc itself scored 58 in all six parameter orders)

(p1x) static: only this file knows it, and nothing ever writes it. A public byte is loaded early for both uses at the
end of TagFieldSetRaw (94 -> MATCH)

## 0x00213280 TagFieldSetRaw

FUNCTION: 0x00213280 _TagFieldSetRaw (p1x, 212 -> MATCH: one search loop with its three ends written in it and left by
`break`. With `while (*p != '\0')` and the end of the record behind the loop, VC lays "found" out in front of it and
then joins the two delimiter appends (386); see also _TagField_cDelim)
set the field pField ("NAME=value", at most one line) in pRecord: replaces the field of that name, else adds it at
the end; a pField that starts with '~' is added (with the '~') without looking for its name. Returns the length
written (0 when the field is there already), or -1

## 0x002134B0 TagFieldFind

pTag is initialised and stepped first (ea16e: with pRec first the two movzx indices swap registers)

## 0x002135F0 TagFieldCopyStr

the same name copy as an inlined function returning the cursor (ea16e): its result is a new variable, so the
copy loop keeps its own pointer register (ECX) and the caller's cursor starts as a copy of it (`mov esi, ecx`).
SetNumber / SetFlags were stuck on that register choice with the macro (25 / 27 -> MATCH); SetToken, SetHex and
SetCrypt match with the macro.

## 0x00213770 TagFieldSetAddress

FUNCTION: 0x00213770 _TagFieldSetAddress (MATCH l4t 21 -> 0: the last byte is read, through volatile, before the third byte's last digit is stored; that keeps the digit in AL, so the byte goes to DL as in the game. k3s 73 -> 21: chained shifts TOGETHER WITH a digit variable of its own per byte (either alone: 84 / 118), *pOut++ for every character)
the field pName as the dotted decimal form of uAddr (most significant byte first)

## 0x00213D40 TagFieldSetMulti

the cursor is a local copy of the parameter (ea16e, permuter param_to_local: stepping the parameter itself
gave a rotated loop test and iLength loaded inside the loop, score 19)

## 0x00213EC0 TagFieldGetListItem

FUNCTION: 0x00213EC0 _TagFieldGetListItem (k1s 3 -> MATCH, j1s 150 -> 3: the length loop in an inlined helper, the copy
loop with its own cursor and one if / else-if chain; the item walk is ONE endless loop that steps, `continue`s, and
counts at its end: two nested loops rotate the inner one)
item iIndex of the pData list (separated by iDelim, optionally quoted) into pBuf (at most iLength - 1 characters,
%xx decoded); pDefault when there is no such item. pBuf 0: the length only. -1 when there is nothing to return

## 0x00214040 TagFieldGetString

FUNCTION: 0x00214040 _TagFieldGetString (k1s 9 -> MATCH: TagFieldDecode7's source is its LAST parameter.
j1s 88 -> 9: the copy loop with its own cursor and one if / else-if chain instead of nested ifs)
the value pData into pBuf (at most iLength - 1 characters, %xx decoded; "^" values are 7-bit packed bytes);
pDefault when pData is 0. pBuf 0: the length only. -1 when there is nothing to return

## 0x002141D0 TagFieldGetHex

FUNCTION: 0x002141D0 _TagFieldGetHex (k1s 42 -> MATCH: TagFieldDecode7's source is its last parameter, and both decoders set
iCount for one return. Earlier notes: ea16e 57 -> 42: stepping pData itself fixed the ECX/DL registers; left: block layout (the game's count loop exits to the shared `pop edi; ret` of the -1 path, no loop padding before it; the decode loop's `jmp` + pad and `push ebx` before the `$` test); tried: kind local, nested vs early returns, pointer cast, a 300-s permuter run (41, cast / cmp rewrites only); best score 42)
the bytes of a "$hex" or "^" (7-bit packed) value into pOut, at most iBytes; the count. pOut 0: the byte count only.
-1 when pData is neither

pData itself is stepped (ea16e: a `const unsigned char *` copy of it moved the registers, 57 -> 29)

## 0x002142B0 TagFieldGetStruct

FUNCTION: 0x002142B0 _TagFieldGetStruct (k1s 370 -> MATCH, rewritten from the disassembly: the start is pOut itself, plain loops, the zero padding a byte loop)
Unpack the comma separated text pData into the struct pOut (iSize bytes; iSize < 0 = 64 KB, pOut 0 = a scratch
buffer) following pFormat: per item an optional repeat count and one of a (skip count bytes), b / w / l (hex
byte / word / dword, '-' = negative) or s (count characters, % escapes decoded, zero padded); a leading
"#name=" is skipped and a trailing '*' repeats the last item. Returns the number of bytes written

## 0x00214520 TagFieldGetTime

FUNCTION: 0x00214520 _TagFieldGetTime (k1s 3 -> MATCH: no iYear local, `tm.iYear -= 1900` in place (a compound
subtraction gives `sub eax, 1900`, `x - 1900` gives `add eax, -1900`). j1s 133 -> 3: memset of the tm fields,
the second digit test on *pStr)
"$hex", decimal seconds, or "yyyy.mm.dd hh:mm:ss" (any one-character separators) -> seconds since 1970;
uDefault when it does not parse, the current time when that is 0 too
