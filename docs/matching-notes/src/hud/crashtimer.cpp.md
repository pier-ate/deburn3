# Matching notes: src/hud/crashtimer.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0004F9E0 CB3HUDCrashTimer::Update

esc602: IntToWStr through an inline candidate. Refresh (a CVec4 local: a 16-class caller) calling it directly
took IntToWStr 0x1B2EF0's dst out of EAX for the whole program (keep-ddmin round 4 named this object, stubbing
named Refresh). esc600's rule.

esc683: the countdown tick through an inline candidate. Refresh (aligned for its CVec4) calling Play directly
took FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 2 named this object). esc568's rule.

## 0x0004FA10 CB3HUDCrashTimer::Refresh

FUNCTION: 0x0004fa10
Matching (esc297): the harness SetupFontText 0x1C1B20 must keep to XMM0-3 as the game's body does
(HUD_FONTTEXT_GAMEBODY in crashtimer.standins.cpp); the caller then keeps 1.0 in XMM4 across the call.
Earlier: block-scoped pivot/anchor (50 -> 24), size stored after colour (-> 20).
Shows the soonest finishing timer's last five seconds as a big digit: the string is rebuilt
every frame, and a tick plays when the second changes.
