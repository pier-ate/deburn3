# Matching notes: src/frontend/screens/loadingscreen.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Gives the caller its `and esp,-16` frame without a 16-byte object in the caller's own body (conv.h
CONV_ALIGN16_OBJ; R11 / esc43). esc684: with a `CVec4 dead` and CVec2 rectangle locals in Activate itself,
Func_CB5F0 0xCB5F0 lost its this=EBX in the whole program (Activate is one of its two callers; the other,
C_vt_003AC06C::Show 0x86F70, already had this form). The rectangle is three plain float pairs for the
same reason.

## 0x000778D0 C_vt_003AC014::Activate

FUNCTION: 0x000778d0 ?Activate@C_vt_003AC014@@QAE_NXZ
(h14d 60 -> MATCH: the driver links the real Func_CB5F0, harness/frontend/screens/loadingscreen.cb5f0.cpp. h13d 122 -> 60, and
108 -> 0 in the whole-program link (build/relink/h13d), so the rest is the driver's (Func_CB5F0's stand-in takes this in ESI,
the real one in EBX). m_0B stored before m_active scores 50 here but 12 there: not kept. Both arms are one inlined helper that takes the backdrop flag, the layer array is read again for the second mode store, the current screen
and the load mode are read into locals first (~2,600 forms climbed). Older: esc684: 122 unchanged in the harness with the 16-aligned frame from FeAlign16Frame and float-pair rectangles (the whole-program form, see above); the game keeps zero in EBX (xor ebx,ebx at entry, bl stores, push ebx) and loads g_feTextureId (ESI) / g_feHeapLayers (EDI) up front; ours puts `true` in EBX and loads them later; frame is and esp,-16 but sub 0x18 vs 0x24; same cause as Func_77BC0; tried: return in case 0, texId/layers locals, zero local, dead CVec4. esc394 (122, frame now 0x24 as the game): the convention verdict flags Func_CB5F0 0xCB5F0 (game this=EBX, ours ESI): ours keeps `true` in EBX live to the final `mov al,bl`, so EBX is not free for the callee's `this`; the game's EBX is the zero, dead after `push ebx`; the playvideo.drv.cpp stand-in shape (16-aligned array, two values across the clobbers) left it at ESI; the game also reloads g_feFade.m_texDict.m_layers for the second mode store (no `layers` local) but loads it up front in case 1; w59a probes (build/agent_w59a/q4.cpp, same structure compiled alone): the `mov ebx,1` is a constant-1 web that wins EBX against the zero web as soon as one arm has >= 3 byte stores of 1 (case 1: [55927D], m_active, m_64) plus `return true`; with only 2 of the 3 constant (a probe with one store from a variable) or 4 zero byte stores in the entry block the zero web forms (xor ebx,ebx, bl stores); the game has all 3 one-stores and still the zero web, so its zero count or the one-stores' blocks differ in a way the source does not show yet)
Becomes the current screen and sets up the loading overlay for the front-end's load mode
(g_fe_463AF0): 0 only picks the race music, 1/3 show the fader with a backdrop, 2 also arms the
car-slot wait.

## 0x00077B20 C_vt_003AC014::Slot0

Text ids by the number after "CARS" / the other prefixes in the loaded car's name. q10x: the other prefixes count from 1 (the
game's base address is one entry in front of the table, where krPopupWidth, 600.0f, stands: not an id).
0x0038FC00 kTextIdsA, 0x0038FC1C kTextIdsCars

## 0x00077BC0 Func_77BC0

FUNCTION: 0x00077bc0
esc113: matched with the fader block in the esc112 form (layer, layer+1, layer+2 each read through
g_widgetMgr.m_w0000, in that order, 36 -> 23), m_textureId read before them (23 -> 6) and m_handle stored
before the pos vector is built (6 -> 0).
Starts the loading overlay: shows the fader with the loaded car's image and its hint text.
