# Matching notes: src/eaonline/cryptmd5.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x002255E0 CryptMd5Final

FUNCTION: 0x002255E0 _CryptMd5Final (l2s 26 -> 0: uWord cleared before pOut is copied, iLen re-read through volatile; k4s 46 -> 26: the byte's word in a local of its own per round)

`uWord = 0;`
set before pOut is read for the last time: a slot of its own, not pOut's home (l2s)
