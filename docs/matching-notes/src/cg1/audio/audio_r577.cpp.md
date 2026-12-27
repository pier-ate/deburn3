# Matching notes: src/cg1/audio/audio_r577.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

audio_r577. Part of audioengine.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x001C9580 CMemStream::Read

(q33x: from core/vecdata.cpp) The two halves of a cubic Bezier curve as matrices (de Casteljau at 1/2); UiItemSplit in render2d_004.cpp
reads them, but their address is among this file's data (row 577).

(q38x) In front of them and behind them the game has the unit axes twice more and a unit matrix; nothing reads them.
