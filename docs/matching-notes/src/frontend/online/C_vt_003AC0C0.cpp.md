# Matching notes: src/frontend/online/C_vt_003AC0C0.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`const CVec2 kMessagePivot(0.5f, 0.5f);`
0x00405638 (q38x: in the order of the addresses)

## 0x000A52F0 OnlineTermsShow

FUNCTION: 0x000a52f0 ?OnlineTermsShow@@YG_NPAVC_vt_003AC0C0@@PBD1_N@Z
(esc374 89 -> MATCH: the driver's SetHelp stand-in now stores width to a float sink first so it
arrives in XMM0 as in the game (89 -> 80); the text heap is read into a local and stored to m_04
after the screen globals (80 -> 14); the tail stores follow the game's order flag, name, state,
tag (14 -> 0). Earlier: esc188 driver alignment helper, esc153 Login stand-in this=ECX.)
Opens the terms-of-service screen for a persona: resets the front-end transition state, sets up
the entry widgets (title, help text, text box and panel) and logs in to the lobby.

## 0x000A5890 COnlineScreen3AC0C0::PollDownload

FUNCTION: 0x000a5890 ?PollDownload@COnlineScreen3AC0C0@@
esc125: SkipBlockHeader reads the buffer back from m_download (just stored): the forwarded value is
its own web, hence the game's `mov edx,[g]; mov eax,edx; mov [edi+18h],edx` copy (22 -> MATCH).
The terms text download: nothing yet, failed (a prompt) or done (convert it and show it).

## 0x000A59A0 COnlineScreen3AC0C0::ShowTermsText

FUNCTION: 0x000a59a0 ?ShowTermsText@COnlineScreen3AC0C0@@ (esc49: Init 0xE2880 declared (pivot, list, ...) so list is set up first, like the game; the Init stand-in dereferences list, which keeps it in EAX. esc45: rows computed before the list stores through one `list` pointer, no direct PollDownload call from the aligned HarnessEntry)
The text arrived: close the entry widget, lay the text out in the text box and add the scroll bar.

## 0x000A5E70 COnlineScreen3AC0C0::ShowDeclinePrompt

`FE_SET_PROMPT_DIRECT(7, g_textBank->strings[0xB3], 5, false);`
pads for SetPromptTexts (esc97)

## 0x000A5EE0 COnlineScreen3AC0C0::PollTermsPrompt

FUNCTION: 0x000a5ee0 ?PollTermsPrompt@COnlineScreen3AC0C0@@
(esc151: MATCH once BuildText (frontend/textpanel.h) calls SetupTextBox through the member m_30 instead of a
sprite local: the sprite web then takes ESI and text/texture EDI/EBX as in the game)
The accept / decline answer: report it to the lobby, then replace the entry widget by the text box
and its panel again.

`CONV_STACK_THIS();`
esc692: this on the stack, ret 4 (EAX and caller-pop in the whole-program link)

## 0x000A60C0 COnlineScreen3AC0C0::PollDone

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
